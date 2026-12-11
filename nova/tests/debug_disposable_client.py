"""Observe only the named disposable 32-bit Nova client. Capture its exit and unhandled exception."""
import argparse
import ctypes as C
from ctypes import wintypes as W
import hashlib
import json
import msvcrt
import os
from pathlib import Path
import struct
import sys
import time

K = C.WinDLL('kernel32', use_last_error=True)
D = C.WinDLL('dbghelp', use_last_error=True)
PTR = C.c_void_p
U32 = C.c_uint32

def bind(lib,name,result,*args):
    fn=getattr(lib,name); fn.restype=result; fn.argtypes=args; return fn

open_process=bind(K,'OpenProcess',PTR,U32,W.BOOL,U32)
open_thread=bind(K,'OpenThread',PTR,U32,W.BOOL,U32)
close=bind(K,'CloseHandle',W.BOOL,PTR)
query_path=bind(K,'QueryFullProcessImageNameW',W.BOOL,PTR,U32,W.LPWSTR,C.POINTER(U32))
attach=bind(K,'DebugActiveProcess',W.BOOL,U32)
detach=bind(K,'DebugActiveProcessStop',W.BOOL,U32)
kill_on_exit=bind(K,'DebugSetProcessKillOnExit',W.BOOL,W.BOOL)
wait_event=bind(K,'WaitForDebugEvent',W.BOOL,PTR,U32)
resume=bind(K,'ContinueDebugEvent',W.BOOL,U32,U32,U32)
context32=bind(K,'Wow64GetThreadContext',W.BOOL,PTR,PTR)
read_mem=bind(K,'ReadProcessMemory',W.BOOL,PTR,PTR,PTR,C.c_size_t,C.POINTER(C.c_size_t))
minidump=bind(D,'MiniDumpWriteDump',W.BOOL,PTR,U32,PTR,U32,PTR,PTR,PTR)
final_path=bind(K,'GetFinalPathNameByHandleW',U32,PTR,W.LPWSTR,U32,U32)

def check(ok):
    if not ok: raise C.WinError(C.get_last_error())
    return ok

def handle_path(handle):
    if not handle:return ''
    s=C.create_unicode_buffer(32768)
    return s.value if final_path(handle,s,len(s),0) else ''

def module_at(addr,modules):
    for base,(size,path) in modules.items():
        if base<=addr<base+size:return f'{Path(path).name}+0x{addr-base:x}'
    return hex(addr)

def mem(process,address,size):
    b=C.create_string_buffer(size);actual=C.c_size_t();read_mem(process,address,b,size,C.byref(actual));return b.raw[:actual.value]

def image_size(process,base):
    # SizeOfImage is at offset 56 within either IMAGE_OPTIONAL_HEADER version.
    header=mem(process,base,4096)
    if len(header)<64:return 0
    offset=struct.unpack_from('<I',header,60)[0]+24+56
    return struct.unpack_from('<I',header,offset)[0] if len(header)>=offset+4 else 0

def thread_frame(process,tid,modules):
    thread=check(open_thread(0x0008|0x0040,False,tid))
    try:
        ctx=C.create_string_buffer(716);struct.pack_into('<I',ctx,0,0x10007)
        check(context32(thread,ctx));ebp,eip,_,_,esp=struct.unpack_from('<5I',ctx,180)
        frames=[module_at(eip,modules)]; cursor=ebp
        for _ in range(64):
            if cursor<esp or cursor>esp+0x200000:break
            raw=mem(process,cursor,8)
            if len(raw)!=8:break
            nxt,ret=struct.unpack('<II',raw)
            if nxt<=cursor:break
            frames.append(module_at(ret,modules));cursor=nxt
        # /O2 can omit EBP. Retain a separately labeled candidate list and dump for symbolized unwinding.
        stack=mem(process,esp,2048); hits=[]
        for offset in range(0,len(stack)-3,4):
            candidate=struct.unpack_from('<I',stack,offset)[0]
            name=module_at(candidate,modules)
            if '+' in name and len(hits)<100:hits.append([hex(offset),name])
        return {'eip':hex(eip),'esp':hex(esp),'ebp':hex(ebp),'frame_pointer_chain':frames,'stack_candidates':hits}
    finally:close(thread)

def capture(pid,exe,out):
    if C.sizeof(PTR)!=8:raise RuntimeError('Run with x64 Python for a WOW64 target')
    if not (exe.parent/'.disposable').is_file() or exe.name!='NovaCube.exe':raise ValueError('Expected disposable NovaCube.exe')
    proc=check(open_process(0x0400|0x0010|0x0040,False,pid));path=C.create_unicode_buffer(32768);n=U32(len(path));attached=False
    modules={}
    try:
        check(query_path(proc,0,path,C.byref(n)))
        if Path(path.value).resolve()!=exe.resolve():raise ValueError('Supplied PID does not belong to the requested disposable executable')
        out.mkdir(exist_ok=True,parents=True)
        def write(name,data): (out/name).write_text(json.dumps(data,indent=2)+'\n',encoding='utf8')
        metadata={'pid':pid,'image':str(exe),'sha256':hashlib.sha256(exe.read_bytes()).hexdigest(),'utc':time.time()}
        check(attach(pid));attached=True;check(kill_on_exit(False));write('debug-attached.json',metadata)
        data=C.create_string_buffer(176)
        while True:
            if not wait_event(data,1000):
                if C.get_last_error()==121:continue
                check(False)
            event,epid,tid=struct.unpack_from('<3I',data);answer=0x00010002;ended=False
            try:
                if event in (3,6):
                    handle=struct.unpack_from('<Q',data,16)[0]
                    base=struct.unpack_from('<Q',data,40 if event==3 else 24)[0]
                    modules[base]=(image_size(proc,base),str(exe) if event==3 else handle_path(handle))
                    if handle:close(handle)
                    # Windows closes the reported process and thread handles at their exit events.
                elif event==7:modules.pop(struct.unpack_from('<Q',data,16)[0],None)
                elif event==1:
                    code,flags=struct.unpack_from('<2I',data,16);address=struct.unpack_from('<Q',data,32)[0];first=struct.unpack_from('<I',data,168)[0]
                    if code not in (0x80000003,0x4000001f):answer=0x80010001
                    if not first:
                        count=min(15,struct.unpack_from('<I',data,40)[0]);args=struct.unpack_from('<'+'Q'*count,data,48)
                        finding={**metadata,'thread':tid,'exception':hex(code),'flags':flags,'pc':module_at(address,modules),'arguments':[hex(v) for v in args], 'modules':{hex(k):[v[0],v[1]] for k,v in modules.items()}}
                        try:finding['context']=thread_frame(proc,tid,modules)
                        except OSError as e:finding['context_error']=str(e)
                        write('debug-exception.json',finding)
                        with (out/'unhandled.dmp').open('wb') as f:
                            ok=minidump(proc,pid,msvcrt.get_osfhandle(f.fileno()),0x1000|0x0100|0x0020|0x0040,None,None,None)
                            if not ok:write('dump-error.json',{'win32':C.get_last_error()})
                elif event==5:
                    status=struct.unpack_from('<I',data,16)[0];write('debug-exit.json',{**metadata,'exit_code':hex(status),'utc_exit':time.time()});ended=True
            finally:check(resume(epid,tid,answer))
            if ended:attached=False;break
    finally:
        if attached:detach(pid)
        close(proc)

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--pid',type=int,required=True);ap.add_argument('--exe',type=Path,required=True);ap.add_argument('--out',type=Path,required=True);args=ap.parse_args();capture(args.pid,args.exe,args.out)
