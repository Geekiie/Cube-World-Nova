"""Record only the named Nova client process tree through Windows WASAPI process loopback."""
import argparse
import ctypes as ct
from ctypes import wintypes as wt
import json
from pathlib import Path
import threading
import time
import uuid
import wave


PTR=ct.c_void_p
UINT=ct.c_uint32
HR=ct.c_int32
GUID=ct.c_ubyte*16
CALL=ct.WINFUNCTYPE


def guid(value):
    return GUID.from_buffer_copy(uuid.UUID(value).bytes_le)


def check(result,label):
    if result<0:raise OSError(f"{label}: HRESULT 0x{result & 0xffffffff:08x}")


def invoke(interface,method,signature,*args):
    table=ct.cast(interface,ct.POINTER(ct.POINTER(PTR)))[0]
    return CALL(HR,PTR,*signature)(table[method])(interface,*args)


class Blob(ct.Structure):
    _fields_=[("size",UINT),("data",PTR)]


class Variant(ct.Structure):
    _fields_=[("vt",ct.c_uint16),("reserved",ct.c_uint16*3),("blob",Blob)]


class WaveFormat(ct.Structure):
    _pack_=1
    _fields_=[("format",ct.c_uint16),("channels",ct.c_uint16),("samples",UINT),("bytes",UINT),
              ("align",ct.c_uint16),("bits",ct.c_uint16),("extra",ct.c_uint16)]


def capture(pid,path,seconds):
    if path.exists():raise ValueError("Use a new WAV filename")
    process=ct.windll.kernel32
    process.OpenProcess.restype=PTR
    handle=process.OpenProcess(0x1000,False,pid)
    if not handle:raise OSError("The specified Nova process was unavailable")
    try:
        name=ct.create_unicode_buffer(32768);length=UINT(len(name))
        if not process.QueryFullProcessImageNameW(PTR(handle),0,name,ct.byref(length)) or Path(name.value).name.lower()!="novacube.exe":
            raise ValueError("Select the specific NovaCube.exe PID")
        source=name.value
    finally:process.CloseHandle(PTR(handle))
    ole=ct.windll.ole32
    check(ole.CoInitializeEx(None,0),"CoInitializeEx")
    activate=ct.windll.mmdevapi.ActivateAudioInterfaceAsync
    activate.argtypes=[ct.c_wchar_p,ct.POINTER(GUID),ct.POINTER(Variant),PTR,ct.POINTER(PTR)]
    activate.restype=HR
    audio_id=guid("1CB9AD4C-DBFA-4C32-B178-C2F568A703B2")
    capture_id=guid("C8ADBD64-E71E-48A0-A4DE-185C395CD317")
    supported={bytes(guid(s)) for s in ("00000000-0000-0000-C000-000000000046","41D949AB-9862-444A-80F6-C261334DA5EB",
                                      "94EA2B94-E9CC-49E0-C0FF-EE64CA8F5B90")}
    completed=threading.Event();result=HR(-1);client=PTR();operation=PTR();stream=PTR()
    @CALL(HR,PTR,ct.POINTER(GUID),ct.POINTER(PTR))
    def query(this,iid,out):
        out[0]=this if bytes(iid[0]) in supported else None
        return 0 if out[0] else -2147467262
    @CALL(UINT,PTR)
    def reference(this):return 2
    @CALL(HR,PTR,PTR)
    def finish(this,async_op):
        hr=invoke(async_op,3,[ct.POINTER(HR),ct.POINTER(PTR)],ct.byref(result),ct.byref(client))
        if hr<0:result.value=hr
        completed.set()
        return 0
    vtable=(PTR*4)(*[ct.cast(x,PTR) for x in (query,reference,reference,finish)])
    handler=(PTR*1)(ct.cast(vtable,PTR))
    params=(UINT*3)(1,pid,0)
    variant=Variant();variant.vt=65;variant.blob=Blob(ct.sizeof(params),ct.cast(params,PTR))
    started=False
    try:
        check(activate("VAD\\Process_Loopback",ct.byref(audio_id),ct.byref(variant),ct.cast(handler,PTR),ct.byref(operation)),"ActivateAudioInterfaceAsync")
        if not completed.wait(12):raise TimeoutError("The Nova process audio endpoint did not activate")
        check(result.value,"Nova process loopback")
        fmt=WaveFormat(1,2,48000,192000,4,16,0)
        check(invoke(client,3,[UINT,UINT,ct.c_int64,ct.c_int64,PTR,PTR],0,0x20000,1_000_000,0,ct.byref(fmt),None),"IAudioClient.Initialize")
        check(invoke(client,14,[ct.POINTER(GUID),ct.POINTER(PTR)],ct.byref(capture_id),ct.byref(stream)),"GetService")
        check(invoke(client,10,[]),"Start")
        started=True;begin=process.GetTickCount64();end=time.monotonic()+seconds
        samples=0;audible=0;peak=0
        import array
        with wave.open(str(path),"wb") as sink:
            sink.setparams((2,2,48000,0,"NONE","not compressed"))
            while time.monotonic()<end:
                count=UINT()
                check(invoke(stream,5,[ct.POINTER(UINT)],ct.byref(count)),"GetNextPacketSize")
                if not count.value:time.sleep(.005);continue
                data=PTR();frames=UINT();flags=UINT()
                check(invoke(stream,3,[ct.POINTER(PTR),ct.POINTER(UINT),ct.POINTER(UINT),PTR,PTR],
                             ct.byref(data),ct.byref(frames),ct.byref(flags),None,None),"GetBuffer")
                packet=bytes(frames.value*4) if flags.value&2 else ct.string_at(data,frames.value*4)
                check(invoke(stream,4,[UINT],frames.value),"ReleaseBuffer")
                sink.writeframesraw(packet);samples+=frames.value
                if any(packet):
                    audible+=frames.value
                    peak=max(peak,max(abs(v) for v in array.array("h",packet)))
        receipt={"process":source,"pid":pid,"began_tick_ms":begin,"ended_tick_ms":process.GetTickCount64(),"frames":samples,
                 "non_silent_packet_frames":audible,"peak_pcm":peak,"format":"48 kHz stereo PCM16","mode":"include target process tree"}
        path.with_suffix(".audio.json").write_text(json.dumps(receipt,indent=2)+"\n",encoding="utf8")
        print(json.dumps(receipt))
    finally:
        if started:invoke(client,11,[])
        for interface in (stream,client,operation):
            if interface:invoke(interface,2,[])
        ole.CoUninitialize()


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pid",type=int);parser.add_argument("wav",type=Path)
    parser.add_argument("--seconds",type=float,default=15.)
    args=parser.parse_args()
    if not .1<=args.seconds<=600:parser.error("Choose a capture length from 0.1 to 600 seconds")
    capture(args.pid,args.wav,args.seconds)
