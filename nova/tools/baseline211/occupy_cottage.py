"""Create an occupied cottage with the observed 2.1.1 client and its original item handlers."""
import argparse
import csv
import ctypes
from ctypes import wintypes
import hashlib
import json
import math
import os
from pathlib import Path
import sqlite3
import struct
import subprocess
import sys
import tempfile
import time
from compare import BASE, PUBLIC, HERE

def wait(fn,seconds):
    end=time.monotonic()+seconds
    while time.monotonic()<end:
        found=fn()
        if found:return found
        time.sleep(.15)
    raise TimeoutError(getattr(fn,'__name__','historic condition'))
def rows(path):
    if not path.is_file():return []
    try:
        with path.open(encoding='utf8',newline='') as f:return [r for r in csv.DictReader(f,delimiter='\t') if r and None not in r.values()]
    except (OSError,csv.Error):return []
def latest(folder,role):
    return next((r for r in reversed(rows(folder/'cottage.tsv')) if int(r['role'])==role),None)
def xyz(row):return [float(row[k]) for k in 'xyz']
def store(path,line):
    with tempfile.NamedTemporaryFile(mode='w',encoding='ascii',dir=path.parent,delete=False) as f:f.write(line+'\n');tmp=Path(f.name)
    os.replace(tmp,path)
def control(run,intent='',ms=100,dx=0,dy=0):
    store(run/'input.txt',f'{time.time_ns()} {ms} {dx} {dy} {intent}');time.sleep(ms/1000+.15)
def pointer(run,action):
    store(run/'pointer.txt',f'{time.time_ns()} {action}');time.sleep(.22)
def move(run,dest):
    stop=time.monotonic()+50
    while time.monotonic()<stop:
        r=wait(lambda:rows(run/'walk.tsv'),12)[-1]
        x,y,z=xyz(r);dist=math.hypot(dest[0]-x,dest[1]-y)
        if dist<.8:return
        yaw=math.degrees(math.atan2(dest[0]-x,y-dest[1]))
        delta=(yaw-float(r['yaw'])+180)%360-180
        if abs(delta)>2:control(run,dx=round(-4*delta))
        else:control(run,'forward',max(60,min(500,round((dist-.45)*68))))
    raise RuntimeError('Historical traveler did not reach '+str(dest))
def focus(run,role):
    target=xyz(wait(lambda:latest(run,role),90))
    for dy in (-2,2,-1.4):
        move(run,[target[0],target[1]+dy])
        for pitch in (95,82,110,126):
            fr=rows(run/'walk.tsv')[-1];x,y,z=xyz(fr)
            yaw=math.degrees(math.atan2(target[0]-x,y-target[1]))
            delta=(yaw-float(fr['yaw'])+180)%360-180
            control(run,dx=round(-4*delta),dy=round(4*(pitch-float(fr['pitch']))));time.sleep(.35)
            if int(latest(run,0)['focus'])==role:return
    raise RuntimeError('Historic wardrobe or deed was not physically focused')
def housed(directory):
    world=next(directory.glob('world_*.db'))
    with sqlite3.connect(world.resolve().as_uri()+'?mode=ro',uri=True,timeout=3) as db:
        result=db.execute("select value from blobs where key='nova/wollay-home/v1'").fetchone()
    if not result:return {}
    b=result[0];rev,tier,count=struct.unpack_from('<iii',b,20)
    return dict(revision=rev,tier=tier,count=count,bytes=len(b),owner_sha256=hashlib.sha256(b[4:20]).hexdigest(),
                contents_sha256=hashlib.sha256(b[32:]).hexdigest(),row_sha256=hashlib.sha256(b).hexdigest())
def close_game(tag):
    # Normal window close, confined to the exact executable in this old private copy.
    path=(BASE/'runs'/tag/'NovaCube.exe').resolve()
    user=ctypes.windll.user32; kernel=ctypes.windll.kernel32
    kernel.OpenProcess.argtypes=(wintypes.DWORD,wintypes.BOOL,wintypes.DWORD)
    kernel.OpenProcess.restype=wintypes.HANDLE
    kernel.QueryFullProcessImageNameW.argtypes=(wintypes.HANDLE,wintypes.DWORD,wintypes.LPWSTR,ctypes.POINTER(wintypes.DWORD))
    kernel.CloseHandle.argtypes=(wintypes.HANDLE,)
    matched=[]
    @ctypes.WINFUNCTYPE(wintypes.BOOL,wintypes.HWND,wintypes.LPARAM)
    def visit(hwnd,arg):
        if not user.IsWindowVisible(hwnd):return True
        pid=wintypes.DWORD();user.GetWindowThreadProcessId(hwnd,ctypes.byref(pid))
        handle=kernel.OpenProcess(0x1000,False,pid)
        if not handle:return True
        try:
            size=wintypes.DWORD(32768);exe=ctypes.create_unicode_buffer(size.value)
            if kernel.QueryFullProcessImageNameW(handle,0,exe,ctypes.byref(size)) and Path(exe.value).resolve()==path:
                matched.append((pid.value,hwnd))
        finally:kernel.CloseHandle(handle)
        return True
    user.EnumWindows(visit,0)
    if len({pid for pid,hwnd in matched})>1:raise RuntimeError('Multiple archival clients share one private installation')
    for _,hwnd in matched:user.PostMessageW(hwnd,0x10,0,0)
def start(tag,*args):
    dest=BASE/'records'/tag
    if dest.exists() or (BASE/'runs'/tag).exists():raise FileExistsError(dest)
    p=subprocess.Popen([sys.executable,'-B',str(HERE/'compare.py'),'run',tag,'--auto-resume','--cottage-study',*args],
        creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS|subprocess.CREATE_NO_WINDOW)
    return p,dest
def finish(process,tag):
    if process.poll() is None:close_game(tag)
    status=process.wait(timeout=200)
    if status:raise RuntimeError(f'{tag} exited {status}')
def write(path,data):path.write_text(json.dumps(data,indent=2)+'\n',encoding='utf8')
def main():
    arg=argparse.ArgumentParser(description=__doc__);arg.add_argument('tag');arg.add_argument('--source',default='old-natural');a=arg.parse_args()
    if not a.tag.isalnum():arg.error('Use an unused alphanumeric run label')
    receipt=json.loads((PUBLIC/'receipt.json').read_text())
    if 'include/cube/CottageStudy.h' not in receipt['source']['instrumented']:
        raise RuntimeError('Prepare and serially build the archival comparison with CottageStudy.h first')
    survey=a.tag+'-find';owner=a.tag+'-owner'
    p,r=start(survey,'--resume',a.source)
    try:
        loc=wait(lambda:latest(r,-1),260);last=wait(lambda:rows(r/'walk.tsv'),60)[-1]
        x,y,z=xyz(loc)
        # The baseline tools accept a surveyed standing coordinate in this file.
        # Only the original per-world position is staged. session.json records both origins.
        with (r/'roads.tsv').open('x',encoding='utf8',newline='') as f:
            q=csv.writer(f,delimiter='\t');q.writerow(('seed','world','x','y','z'));q.writerow((last['seed'],last['world'],x,y-2,z+.08))
        write(r/'located-deed.json',dict(deed=loc,original=last))
    finally:finish(p,survey)
    p,r=start(owner,'--resume',survey,'--roads',survey,'--row','1')
    saved=BASE/'runs'/owner/'Save'
    try:
        wait(lambda:latest(r,1),300)
        if housed(saved):raise RuntimeError('The source already owns another cottage')
        focus(r,1);control(r,'interact',160);wait(lambda:housed(saved).get('tier')==1,30)
        for target_count in (1,2):
            focus(r,2)
            pointer(r,'bag');wait(lambda:latest(r,0)['bag']=='1',12)
            for tab in range(8):
                if int(latest(r,0)['quantity']):break
                pointer(r,'tab '+str(tab));pointer(r,'press');pointer(r,'release')
            if int(latest(r,0)['quantity'])<1:raise RuntimeError('No naturally owned stack in a visible backpack tab')
            pointer(r,'stack');pointer(r,'press');pointer(r,'release')
            qty=int(wait(lambda:int(latest(r,0)['cursor_quantity']) or None,12))
            pointer(r,'outside');control(r,'attack',160)
            wait(lambda:int(latest(r,0)['cursor_quantity'])<qty,15)
            if int(latest(r,0)['cursor_quantity']):
                pointer(r,'stack');pointer(r,'press');pointer(r,'release')
            pointer(r,'bag');wait(lambda:latest(r,0)['bag']=='0',20)
            focus(r,2);control(r,'interact',160);wait(lambda:housed(saved).get('count',0)==target_count,25)
        write(r/'original-occupied-cottage.json',dict(house=housed(saved),client=receipt,objects=rows(r/'cottage.tsv')[-6:]))
    finally:finish(p,owner)
    write(r/'closed-cottage.json',dict(original=owner,source=str(saved),house=housed(saved),
          saved_files={f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in saved.glob('*.db')}))
    print(saved)
if __name__=='__main__':main()
