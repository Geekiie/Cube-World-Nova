"""Use the preserved 2.1.1 comparison executable and physical input to furnish an old cottage."""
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
import time
import zlib

from compare import BASE, HERE, PUBLIC
from occupy_cottage import control, finish, housed, move, rows, wait, write
from stage_expeditions import EQUIP, ITEM, Reader, land_hash


ORIGINAL_OBSERVER='ab6054945766469e25233448947568a88ebac5a5256de7d57006f8400e47e894'


def blob(db,key):
    with sqlite3.connect(db.resolve().as_uri()+'?mode=ro',uri=True) as connection:
        result=connection.execute('select value from blobs where key=?',(key,)).fetchone()
        return result[0] if result else None


def estate(old_save):
    if blob(old_save/'world_ash.db','nova/living-world/layout')!=bytes([3]):
        raise ValueError('This seed-2015 original fixture needs the stopped compact world ash')
    # World::setup, generateRegionRecord, generateRegion, townPlan and homeX/homeY,
    # from the original 2.1.1 pack. The physical road scan determines the actual elevation.
    origin=8396928
    region=origin//16384
    center=(origin//2048)*2048+1024+128
    generation_seed=((2015*214013+2531011)>>16)&32767
    region_seed=region*1024+region+generation_seed
    key=land_hash(region_seed,center//256,center//256)
    extent=118+key%12
    u,v=47,-extent+62
    x=center+(v if key&1 else u)
    y=center+(u if key&1 else v)
    return dict(seed=2015,world='ash',generation_seed=generation_seed,region_seed=region_seed,center=center,
                radius=180,extent=extent,key=key,turn=bool(key&1),x=x,y=y)


def waypoint(root,name,plan,x,y,z,reason):
    folder=BASE/'records'/name
    folder.mkdir(exist_ok=False)
    # This separately labelled QA staging row is never passed off as native road telemetry.
    write(folder/'located-deed.json',dict(plan=plan,position=[x,y,z],source=reason))
    write(folder/'session.json',dict(road_survey=False,kind='archived-cottage-position',reason=reason,source=str(root)))
    with (folder/'roads.tsv').open('x',newline='',encoding='utf8') as f:
        out=csv.writer(f,delimiter='\t');out.writerow(['seed','world','x','y','z']);out.writerow([2015,'ash',x,y,z])


def run(tag,original,staged,scanning):
    args=[sys.executable,'-B',str(HERE/'compare.py'),'run',tag,'--resume',original,'--auto-resume',
          '--cottage-study','--roads',staged,'--row','1']
    if scanning:args.append('--scan')
    folder=BASE/'records'/tag
    if folder.exists() or (BASE/'runs'/tag).exists():raise FileExistsError(tag)
    child=subprocess.Popen(args,creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS|subprocess.CREATE_NO_WINDOW)
    return child,folder


def native_grade(folder,plan):
    x,y=plan['x'],plan['y']
    readings=[]
    for road in rows(folder/'roads.tsv'):
        if road['world']!='ash' or road['seed']!='2015' or road['dy']!='0':continue
        left,right=sorted((float(road['x']),float(road['end_x'])))
        line=float(road['y'])
        if left<=x+.5<=right and y-13<=line<y-7 and road['start_road_z']==road['end_road_z']:
            readings.append(road)
    if readings:
        r=min(readings,key=lambda q:abs(float(q['y'])-(y-10.5)))
        return int(r['start_road_z']),r
    log=rows(folder/'walk.tsv')
    for r in reversed(log):
        if (r['world']=='ash' and r['feet_type']=='11' and r['grounded']=='1' and
                abs(float(r['x'])-(x+.5))<2 and y-13<=float(r['y'])<y-8):
            return int(r['feet_z']),r
    return None


def game_window(role):
    user,kernel=ctypes.windll.user32,ctypes.windll.kernel32
    path=(BASE/'runs'/role/'NovaCube.exe').resolve()
    kernel.OpenProcess.argtypes=(wintypes.DWORD,wintypes.BOOL,wintypes.DWORD)
    kernel.OpenProcess.restype=wintypes.HANDLE
    kernel.QueryFullProcessImageNameW.argtypes=(wintypes.HANDLE,wintypes.DWORD,wintypes.LPWSTR,ctypes.POINTER(wintypes.DWORD))
    kernel.CloseHandle.argtypes=(wintypes.HANDLE,)
    windows=[]
    @ctypes.WINFUNCTYPE(wintypes.BOOL,wintypes.HWND,wintypes.LPARAM)
    def collect(hwnd,arg):
        if not user.IsWindowVisible(hwnd):return True
        pid=wintypes.DWORD()
        user.GetWindowThreadProcessId(hwnd,ctypes.byref(pid))
        handle=kernel.OpenProcess(0x1000,False,pid)
        if handle:
            try:
                cap=wintypes.DWORD(32768)
                exe=ctypes.create_unicode_buffer(cap.value)
                if kernel.QueryFullProcessImageNameW(handle,0,exe,ctypes.byref(cap)) and Path(exe.value).resolve()==path:
                    windows.append(hwnd)
            finally:kernel.CloseHandle(handle)
        return True
    user.EnumWindows(collect,0)
    if len(windows)!=1:raise RuntimeError('Expected one identified window from the old private installation')
    return windows[0]


def key(handle,code):
    api=ctypes.windll.user32
    scan=api.MapVirtualKeyW(code,0)
    api.PostMessageW(handle,0x100,code,1|(scan<<16))
    time.sleep(.14)
    api.PostMessageW(handle,0x101,code,1|(scan<<16)|0xc0000000)


def click(run,handle,x,y):
    control(run,ms=90,dx=int(x),dy=int(y))
    api=ctypes.windll.user32
    api.PostMessageW(handle,0x201,1,0)
    time.sleep(.14)
    api.PostMessageW(handle,0x202,0,0)
    time.sleep(.23)


def turn(run,target,pitch):
    state=rows(run/'walk.tsv')[-1]
    yaw=math.degrees(math.atan2(target[0]-float(state['x']),float(state['y'])-target[1]))
    delta=(yaw-float(state['yaw'])+180)%360-180
    control(run,dx=round(-4*delta),dy=round(4*(pitch-float(state['pitch']))))
    time.sleep(.3)


def use_until(run,target,accepted):
    for dx,dy in ((0,-2.35),(0,2.35),(-2.2,-1),(2.2,-1)):
        move(run,(target[0]+dx,target[1]+dy))
        for pitch in (90,101,80,115,68,128):
            turn(run,target,pitch)
            control(run,'interact',155)
            if accepted():return
    raise RuntimeError('The original handler did not accept the attempted use at '+str(target))


def original_weapons(save):
    raw=zlib.decompress(blob(save/'characters.db','0'))
    bag=Reader(raw,EQUIP+13*ITEM)
    name=bag.string()
    bag.take(20)
    found=[]
    for tab in range(bag.count(64)):
        for slot in range(bag.count(65536)):
            quantity=bag.integer();item=bag.take(ITEM)
            if tab==0 and quantity>0 and item[0]==3:found.append((slot,quantity,item))
    return name,found


def open_bag(run,win,on):
    current=rows(run/'walk.tsv')[-1]
    if bool(int(current['cursor']))!=on:
        key(win,ord('B'))
        wait(lambda:bool(int(rows(run/'walk.tsv')[-1]['cursor']))==on,8)


def furnish(run,save,plan,floor,owner):
    x,y=plan['x'],plan['y']
    win=game_window(owner)
    deed=(x+.5,y-9.5)
    if housed(save):raise ValueError('The original source already has an occupied lot')
    use_until(run,deed,lambda:housed(save).get('tier')==1)
    post=(x-3.5,y+.5)
    display=rows(run/'display.tsv')[0]
    width,height=int(display['width']),int(display['height'])
    marks=[]
    for target_count in (1,2):
        name,available=original_weapons(save)
        if not available:raise ValueError('No original spare weapon left to store')
        slot=available[0][0]
        # Use a different original slot if autosave has yet to rewrite the first.
        if marks and slot==marks[-1]['slot'] and len(available)>1:slot=available[1][0]
        chosen=next(a for a in available if a[0]==slot)
        move(run,(post[0],post[1]-2.3))
        turn(run,post,90)
        open_bag(run,win,True)
        # Original 400 x 285 centered bag, 40-pixel cells, 5-pixel spacing; equipment is the first tab.
        cell_x=width//2-200+30+(slot%8)*45
        cell_y=height//2-285+60+(slot//8)*45
        click(run,win,cell_x,cell_y)
        control(run,ms=100,dx=width-28,dy=height-40)
        control(run,'attack',175)
        open_bag(run,win,False)
        use_until(run,post,lambda:housed(save).get('count')==target_count)
        current=housed(save)
        marks.append(dict(slot=slot,quantity=chosen[1],source_name=name,item=chosen[2].hex(),historic_home=current))
    objects=[dict(role=str(i+1),x=x+ox+.5,y=y+oy+.5,z=floor+1) for i,(ox,oy) in enumerate(
            ((0,-10),(-4,0),(4,1),(12,2),(16,-2)))]
    write(run/'original-occupied-cottage.json',dict(house=housed(save),objects=objects,actual_deposits=marks,
          source='Original 2.1.1 installHome offsets; both original native deposit revisions are required'))


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('tag')
    ap.add_argument('--source',default='old-natural')
    args=ap.parse_args()
    if not args.tag.isalnum() or not args.source.replace('-','').isalnum():ap.error('Use a plain unique run and known old source')
    receipt=json.loads((PUBLIC/'receipt.json').read_text())
    if receipt['instrumented_client_sha256']!=ORIGINAL_OBSERVER or hashlib.sha256((PUBLIC/'NovaCube.exe').read_bytes()).hexdigest()!=ORIGINAL_OBSERVER:
        raise ValueError('The original prebuilt observer is required. Its receipt and file must both match.')
    original=BASE/'runs'/args.source/'Save'
    plan=estate(original)
    name=str(args.tag)
    loc=name+'-loc';grade=name+'-grade';survey=name+'-survey';owner=name+'-owner'
    x,y=plan['x']+.5,plan['y']-11.5
    waypoint(original,loc,plan,x,y,85,'Parcel from original 2.1.1 compact generation. Disposable survey stance; height provisional.')
    p,r=run(survey,args.source,loc,True)
    try:
        floor,sample=wait(lambda:native_grade(r,plan),360)
        write(r/'the-surveyed-estate-grade.json',dict(plan=plan,floor=floor,native=sample))
    finally:finish(p,survey)
    waypoint(original,grade,plan,x,y,floor+2.08,dict(physical_grade_file=str(r/'the-surveyed-estate-grade.json'),floor=floor))
    p,r=run(owner,args.source,grade,False)
    save=BASE/'runs'/owner/'Save'
    try:
        wait(lambda:rows(r/'walk.tsv') and float(rows(r/'walk.tsv')[-1]['mesh_radius'])>45,320)
        furnish(r,save,plan,floor,owner)
    finally:finish(p,owner)
    write(r/'closed-cottage.json',dict(original=owner,source=str(save),house=housed(save),archive_executable=ORIGINAL_OBSERVER,
          saved_files={f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in save.glob('*.db')}))


if __name__=='__main__':
    main()
