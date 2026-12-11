"""Play the native civic route on disposable copies of an installed release and stopped saves."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack, contextmanager
import ctypes
from ctypes import wintypes
import hashlib
import json
import math
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import time
from types import SimpleNamespace
import zlib

from navigate_field import Controls, Telemetry, actual_focus, clock_ms, shortest, vector
from playtest_ui import Client
from stage_expeditions import EQUIP, ITEM, Reader, character_layout, database, lookup, opened, store
from stage_landmarks import place_char

TOOLS = Path(__file__).resolve().parent
WORK = TOOLS.parents[2] / '.nova-work'
HOMES = WORK / 'playing'
RECORDS = WORK / 'play-records'
WEST = (8388174.5, 8388608.5, 55.08)
HALL_TABLE = (8340587.5, 8389722.5)
WRIT = 'nova/living-world/pilgrim-road/v1'
COTTAGE = 'nova/wollay-home/v1'


def wait(callback, seconds=35):
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        value = callback()
        if value:
            return value
        time.sleep(.18)
    raise TimeoutError(f'Waiting for {callback!r}')


def write(path, value):
    path.write_text(json.dumps(value, indent=2, ensure_ascii=False) + '\n', encoding='utf8')


def identifier(value):
    if len(value) > 58 or not value.replace('-', '').isalnum():
        raise ValueError('Expected a plain private role or run name')
    return value


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def role_folder(name):
    folder = HOMES / identifier(name)
    folder.mkdir(exist_ok=False)
    (folder / '.disposable').touch()
    return folder


def backup(source, target):
    with opened(source) as old, database(target) as new:
        old.backup(new)


def copy_save(source, role):
    target = role / 'Save'
    target.mkdir()
    if not source.is_dir():
        raise FileNotFoundError(source)
    for db in source.glob('*.db'):
        backup(db, target / db.name)
    return target


def position(role, where, rank=None, expected_world=None, index=0):
    with database(role / 'Save/characters.db') as db:
        key = str(index)
        before = zlib.decompress(lookup(db, key))
        _, _, _, last, _, _ = character_layout(before)
        if last[0] != 2015 or (expected_world and last[1] != expected_world):
            raise ValueError(f'Wrong source world for {role.name}: {last}')
        arrival, receipt = place_char(before, *last, where)
        after = bytearray(arrival)
        if rank is not None:
            struct.pack_into('<i', after, 48, rank)
        if after != before:
            store(db, key, zlib.compress(after))
    receipt.update(source_rank=struct.unpack_from('<i', before, 48)[0], selected_rank=rank,
                   world=last, source_character_sha256=hashlib.sha256(before).hexdigest(),
                   copied_character_sha256=hashlib.sha256(after).hexdigest())
    write(role / 'private-arrival.json', receipt)
    return last[1]


def blob(path, key):
    with opened(path) as db:
        return lookup(db, key)


def private_window(role, ui):
    token=ui.token or ui.status()['token']
    pid = int(token.split('-')[0])
    user = ctypes.windll.user32
    kernel = ctypes.windll.kernel32
    kernel.OpenProcess.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.DWORD]
    kernel.OpenProcess.restype = wintypes.HANDLE
    kernel.QueryFullProcessImageNameW.argtypes = [wintypes.HANDLE, wintypes.DWORD, wintypes.LPWSTR,
                                                ctypes.POINTER(wintypes.DWORD)]
    kernel.CloseHandle.argtypes = [wintypes.HANDLE]
    handle = kernel.OpenProcess(0x1000, False, pid)
    if not handle:
        raise OSError('Private field process ended')
    try:
        size = wintypes.DWORD(32768)
        exe = ctypes.create_unicode_buffer(size.value)
        if not kernel.QueryFullProcessImageNameW(handle, 0, exe, ctypes.byref(size)):
            raise OSError('Private field process could not be identified')
        if Path(exe.value).resolve() != (role / 'NovaCube.exe').resolve():
            raise ValueError('Refusing input to a different executable')
    finally:
        kernel.CloseHandle(handle)
    matches = []
    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def found(hwnd, unused):
        owner = wintypes.DWORD()
        user.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid and user.IsWindowVisible(hwnd):
            matches.append(hwnd)
        return True
    user.EnumWindows(found, 0)
    if len(matches) != 1:
        raise RuntimeError('Expected one visible native window for this private traveler')
    return matches[0]


class Traveler:
    def __init__(self, role, run):
        self.role, self.run = role, run
        self.ui = Client(run / 'ui.txt', 210)
        self.control, self.field = Controls(run), Telemetry(run)
        self.steps = 0

    def look(self):
        obs = self.field.latest()
        if not obs or not 0 <= clock_ms() - int(obs[0]['tick_ms']) <= 4000:
            return None
        return obs

    def camera(self, yaw, pitch=94):
        frame, _, foot = wait(self.look)
        current = float(foot.get('yaw', frame['yaw']))
        self.control.command([], 1, round(-4 * shortest(yaw - current)), round(4 * (pitch - float(frame['pitch']))))
        time.sleep(.42)

    def press(self, *inputs, duration=160):
        self.control.command(inputs, duration)
        time.sleep(duration / 1000 + .25)
        self.control.command()

    def capture(self, label):
        frame, travel, foot = wait(self.look)
        subjects, when = self.field.subjects()
        write(self.run / (label + '.json'), dict(frame=frame, travel=travel, foot=foot, focus=actual_focus(frame),
                                                subject_tick=when, nearby=subjects))
        self.ui.command('shot', label)

    def move(self, *args, duration=90):
        self.steps += 1
        report = self.run / f'civic-step-{self.steps:03}.json'
        proc = subprocess.run([sys.executable, '-B', str(TOOLS/'navigate_field.py'), str(self.run), '--go',
                               '--tolerance', '2.1', '--fresh-timeout', '14', '--timeout', str(duration),
                               '--stall', '9', '--report', str(report), *map(str, args)], stdout=subprocess.DEVNULL)
        if proc.returncode:
            raise RuntimeError(f'Ordinary approach failed; see {report}')

    def road(self, *points):
        args = []
        for pt in points[:-1]:
            args.extend(('--via', *pt))
        self.move(*args, '--point', *points[-1], duration=max(120, 30*len(points)))

    def near_object(self, xy, kind=None):
        def candidate():
            rows = [r for r in self.field.subjects()[0] if r['kind'] == 'object' and
                    (kind is None or r['name_or_type'] == str(kind)) and math.dist(xy, r['pos'][:2]) < 1.3]
            return rows[0] if len(rows) == 1 else None
        return wait(candidate, 16)

    def physical(self, xy, kind=None, use=True):
        obj = self.near_object(xy, kind)
        self.move('--object', obj['id'], '--object-height', 1.05)
        if actual_focus(wait(self.look)[0])['object_id'] != obj['id']:
            raise RuntimeError('Physical object focus changed before use')
        if use:
            self.press('interact')
        return obj

    def hwnd_key(self, code):
        # Certain keys are intercepted in the real window procedure, above the native menu replay.
        hwnd = private_window(self.role, self.ui)
        user = ctypes.windll.user32
        scan = user.MapVirtualKeyW(code, 0)
        user.PostMessageW(hwnd, 0x100, code, 1 | (scan << 16))
        time.sleep(.10)
        user.PostMessageW(hwnd, 0x101, code, 1 | (scan << 16) | 0xc0000000)
        time.sleep(.10)


def launch(build, role, run, args):
    sidecar = RECORDS / identifier(run)
    if sidecar.exists():
        raise FileExistsError(sidecar)
    env=os.environ.copy()
    if '--server' not in args:env['NOVA_COMPARE_FRAMES']=str(sidecar/'actual-rendered-intervals')
    return subprocess.Popen([sys.executable, '-B', str(WORK/'play_session.py'), build, role.name, run, *args],env=env,
                            creationflags=subprocess.CREATE_NO_WINDOW | subprocess.BELOW_NORMAL_PRIORITY_CLASS)


@contextmanager
def guest(build, role, run, mode='resume', slot=0):
    rec = RECORDS / run
    process = launch(build, role, run, ['--join', '127.0.0.1'] if mode == 'join' else [])
    traveler = Traveler(role, rec)
    try:
        wait(lambda: (rec/'ui.txt.status.tsv').is_file() or process.poll() is not None, 220)
        if process.poll() is not None:
            raise RuntimeError(f'Private launcher exited before menu: {rec}')
        if mode == 'new-game':
            traveler.ui.journey(SimpleNamespace(action=mode, name='Aster', world='Oatfield', seed=2015))
        else:
            traveler.ui.journey(SimpleNamespace(action=mode, character=slot, world_index=0, host='127.0.0.1'))
        wait(lambda: traveler.look() and float(traveler.look()[0]['loaded_mesh_radius']) > 40, 385)
        yield traveler
    finally:
        if process.poll() is None and traveler.ui.token:
            ctypes.windll.user32.PostMessageW(private_window(role, traveler.ui), 0x10, 0, 0)
        code = process.wait(timeout=260)
        if code or not (rec/'exit.txt').is_file() or not (rec/'exit.txt').read_text().startswith('0 '):
            raise RuntimeError(f'Private client did not end normally: {rec}')


@contextmanager
def host(build, role, run):
    rec = RECORDS / run
    process = launch(build, role, run, ['--server', '--seed', '2015'])
    try:
        def listening():
            log = rec / 'launcher.log'
            if process.poll() is not None:
                raise RuntimeError('Private dedicated host ended before the party')
            return log.exists() and any(s in log.read_text(errors='replace').lower() for s in ('listening', 'server started'))
        wait(listening, 210)
        yield
    finally:
        if rec.exists():
            (rec / 'stop-server').touch()
        status = process.wait(timeout=260)
        if status or not (rec/'exit.txt').read_text().startswith('0 '):
            raise RuntimeError(f'Private server did not end normally: {rec}')


def register(traveler, point=HALL_TABLE):
    # Guild table (-6,0), tag 0x474b2300. Old recorded indices are intentionally ignored.
    traveler.physical(point, 12, False)
    traveler.capture('register-under-the-reticle')
    try:traveler.ui.command('hud-audit',45)
    except RuntimeError as exc:
        if 'audit-already-open' not in str(exc):raise
    traveler.press('interact')
    traveler.capture('regional-register-first-page')
    titles=wait(lambda:chat_words(traveler,['Company register']) or chat_words(traveler,['Inside the cover']),20)
    traveler.press('shift', 'interact')
    traveler.capture('regional-register-newer-page')
    traveler.ui.command('key', 'ENTER')
    traveler.capture('regional-register-after-copy-request')
    values=chat_words(traveler,[]) or []
    write(traveler.run/'regional-register-actual-reading.json',dict(
        first_titles=titles,blank=any('still blank' in s for s in values),
        named_leaf_offered=any('Enter copy' in s for s in values),
        copied=any('Copied to Chronicle' in s for s in values),rendered=values))
    traveler.ui.command('key', 'ESC')


def remap(traveler):
    # Temporary change on the fresh role. Follow the actual menu and save action both times.
    ui = traveler.ui
    size = ui.status()
    width, height = int(size['width']), int(size['height'])
    cfg = traveler.role / 'nova/controls.cfg'
    original = dict(line.split() for line in cfg.read_text().splitlines()) if cfg.exists() else {}
    old = int(original.get('attack', 1))
    if old != 1:
        raise RuntimeError('This comparison expects the fresh default mouse binding')
    def click_label(text):
        # Use the coordinates the active native font actually drew; GUI scale is user configurable.
        def location():
            files = sorted(traveler.run.glob('ui.txt.hud-*.tsv'), key=lambda p:p.stat().st_mtime_ns, reverse=True)
            if not files:return None
            ids, active = set(), {}
            for line in files[0].read_text(encoding='utf8', errors='replace').splitlines():
                row=line.split('\t')
                if len(row)>=3 and row[0]=='text' and row[2]==text: ids.add(row[1])
                if len(row)==9 and row[0]=='draw' and row[1] in ids:
                    active[(int(row[2]),int(row[3]))]=int(row[-1])
            return next(((x,y) for (x,y),count in reversed(active.items()) if count and 0<=x<width and 0<=y<height),None)
        try:
            x,y = wait(location, 6)
            ui.command('click','left',x+1,y-2)
        except TimeoutError:
            # Some restored HUD assets render a menu label as a baked graphic.
            # Both buttons have fixed native layouts relative to their centered panels.
            if text=='Options':x,y=width//2,height//2-35
            elif text=='Controls':x,y=width//2-171,height//2+126
            elif text=='Cancel':x,y=width//2+150,height//2+190
            else:raise
            ui.command('click','left',x,y)
    ui.command('hud-audit', 125)
    traveler.hwnd_key(0x70)
    traveler.capture('default-f1-controls')
    traveler.hwnd_key(0x70)
    for restore in (False, True):
        ui.command('key','ESC')
        # The Esc bar contains six square tools. The rightmost gear opens the system menu.
        ui.command('click','left',width//2+150,height-140)
        click_label('Options')
        click_label('Controls')
        if not restore:
            traveler.hwnd_key(0x0d)
            traveler.hwnd_key(ord('U'))
            for _ in range(2):traveler.hwnd_key(0x26)
        else:
            for _ in range(3):traveler.hwnd_key(0x26)
            traveler.hwnd_key(0x0d)
            traveler.hwnd_key(0x28)
        traveler.hwnd_key(0x0d)
        expect=str(old if restore else ord('U'))
        wait(lambda:cfg.is_file() and dict(line.split() for line in cfg.read_text().splitlines()).get('attack')==expect,12)
        click_label('Cancel')
        if ui.status()['cursor']=='1':ui.command('key','ESC')
        traveler.hwnd_key(0x70)
        traveler.capture('f1-after-restoration' if restore else 'f1-with-the-changed-attack')
        traveler.hwnd_key(0x70)


def fresh(args):
    role=role_folder(args.batch+'-new')
    with guest(args.build, role, role.name, 'new-game') as t:
        t.capture('new-traveler-at-the-open-road')
        remap(t)
        from capture_field_sequence import record
        with ThreadPoolExecutor(max_workers=1) as camera:
            moving=camera.submit(record,t.run,'through-the-open-gate',20,4)
            wait(lambda:(t.run/'through-the-open-gate/frame-0000.png').exists(),45)
            t.road((8340608.5,8389683.5),(8340608.5,8389743.5))
            moving.result(timeout=125)
        t.capture('passing-the-gate-and-approaching-the-hall')
        t.road((8340598,8389744.5),(8340588,8389744.5),(8340589,8389733),(8340587.5,8389725))
        register(t)
        t.road((8340589,8389733),(8340588,8389744.5),(8340609,8389742),(8340619,8389743),
               (8340636,8389752),(8340636,8389778))
        t.move('--actor','Helvi','--interact')
        t.capture('helvi-at-the-market')
        t.road((8340636,8389803),(8340647.5,8389804.5),(8340649,8389808),(8340655,8389798))
        t.move('--actor','Merrit','--interact')
        t.capture('the-innkeepers-actual-reply')
        if int(wait(t.look)[0]['cursor']):t.ui.command('key','ESC')
        t.road((8340649,8389808),(8340647.5,8389804.5),(8340636,8389803),(8340636,8389835),(8340641,8389837))
        t.move('--actor','Lio','--interact')
        t.capture('the-lampwrights-response')
        if int(wait(t.look)[0]['cursor']):t.ui.command('key','ESC')
        t.road((8340636,8389835),(8340636,8389803),(8340647.5,8389804.5),(8340649,8389808))
        t.capture('the-inn-table-before-delivery')
        deadline=time.monotonic()+args.minutes*60
        route=[]
        db=next((role/'Save').glob('world_*.db'))
        def saved_lamp():
            raw=blob(db,'zone32580_32772') or b''
            try:raw=zlib.decompress(raw)
            except zlib.error:pass
            cells=[]
            for z in range(95,175):
                amber=struct.pack('<iii4Bi',8340649,8389803,z,252,195,92,6,-1)
                iron=struct.pack('<iii4Bi',8340649,8389803,z+1,79,73,67,6,-1)
                if amber in raw and iron in raw:cells.append((8340649,8389803,z,z+1))
            return cells
        found_worker=False
        while time.monotonic()<deadline:
            frame,town,foot=wait(t.look)
            nearby=[r for r in t.field.subjects()[0] if r['kind']=='actor' and r['name_or_type'] in ('Lio','Merrit')]
            route.append(dict(tick=frame['tick_ms'],day=town['day'],clock=town['clock_ms'],actors=nearby))
            if not found_worker and any(r['name_or_type']=='Lio' and math.dist(r['pos'][:2],(8340649,8389803))<6 for r in nearby):
                t.capture('the-lampwright-by-the-inn-table')
                found_worker=True
            if found_worker and saved_lamp():
                t.capture('the-table-after-the-visit')
                break
            time.sleep(2)
        write(t.run/'inn-delivery-watch.json',route)
        write(t.run/'inn-lamp-authority.json',{'installed_cells':saved_lamp(),'worker_at_table':found_worker})
        t.capture('the-occupied-roster-before-saving')
    with guest(args.build,role,role.name+'-return') as t:
        t.capture('the-same-inn-on-return')
        cold_lamp=saved_lamp()
        write(t.run/'the-actual-cold-inn-blocks.json',cold_lamp)
        if not cold_lamp or not found_worker:raise RuntimeError('The attended repair and its cold saved blocks are still open')


def forward_wave(people, seconds, follow=0):
    # These are real, independent human-held movement keys. No coordinates are written during play.
    for t in people:t.camera(90)
    start=time.monotonic()
    history=[]
    while time.monotonic()-start<seconds:
        elapsed=time.monotonic()-start
        for i,t in enumerate(people):
            if i==0 or elapsed>=follow:
                t.control.command(['forward'],450)
        history.append([dict(traveler=t.role.name, position=vector(wait(t.look)[2]), native_tick=t.look()[0]['tick_ms'])
                        for t in people])
        time.sleep(.36)
    for t in people:t.control.command()
    return history


def chat(t, message):
    t.ui.command('key','ENTER')
    t.ui.command('text',message)
    t.ui.command('key','ENTER')


def chat_words(t, wanted):
    logged=sorted(t.run.glob('ui.txt.hud-*.tsv'))
    if not logged:return None
    values=[row.split('\t',2)[-1] for row in logged[-1].read_text(encoding='utf8',errors='replace').splitlines()
            if row.startswith('text\t')]
    return values if all(any(s in v for v in values) for s in wanted) else None


def pair(args):
    server=role_folder(args.batch+'-warden')
    (server/'Save').mkdir()
    backup(HOMES/'accordhost31/Save/world_server_2015.db',server/'Save/world_server_2015.db')
    high=role_folder(args.batch+'-senior')
    low=role_folder(args.batch+'-novice')
    for target,source,rank,along in ((high,'lamplightash',80,-1.5),(low,'boat-join21',79,.5)):
        copy_save(HOMES/source/'Save',target)
        position(target,(WEST[0],WEST[1]+along,WEST[2]),rank,'online_2015')
    checkpoint={}
    with host(args.build,server,server.name), ExitStack() as roster:
        ash=roster.enter_context(guest(args.build,high,high.name,'join'))
        jun=roster.enter_context(guest(args.build,low,low.name,'join'))
        both=(ash,jun)
        for t in both:
            t.capture('the-mixed-company-at-the-west-gate')
            t.ui.command('hud-audit',70)
        messages=['The west wicket is open.','I see the warden at the cartway.']
        chat(ash,messages[0])
        chat(jun,messages[1])
        for t in both:
            received=wait(lambda:chat_words(t,messages),28)
            write(t.run/'the-two-messages-as-drawn.json',[v for v in received if any(s in v for s in messages)])
            t.capture('the-two-voices-on-the-road')

        # Both enter the same wide lane, on opposite sides of its centerline.
        traces=forward_wave(both,7)
        write(ash.run/'same-cartway-shoulder-to-shoulder.json',traces)
        for t in both:t.capture('at-the-inner-grille-together')
        inside=8388188.5
        if max(p['position'][0] for frame in traces for p in frame)>=inside:
            raise RuntimeError('Mixed company crossed the rear shutter of the same lane')
        if min(max(f[i]['position'][0] for f in traces) for i in (0,1))<8388182.7:
            raise RuntimeError('The travelers did not both physically enter the chamber')
        for t,y in ((jun,WEST[1]+.5),(ash,WEST[1]-1.5)):
            t.road((WEST[0],y))
        traces=forward_wave(both,7,follow=.72)
        write(ash.run/'one-traveler-following-the-other.json',traces)
        if max(frame[1]['position'][0] for frame in traces)>=inside:
            raise RuntimeError('The novice followed the veteran past the rear shutter')
        for t in both:t.capture('after-the-novice-followed')
        # No person occupies the outer sill here. The senior changes to the pedestrian wicket.
        for t,y in ((jun,WEST[1]),(ash,WEST[1]-1.5)):t.road((WEST[0]-2,y))
        ash.road((WEST[0]-2,WEST[1]+6))
        traces=forward_wave((ash,),8)
        write(ash.run/'veteran-pedestrian-wicket.json',traces)
        if max(f[0]['position'][0] for f in traces)<inside+2:
            raise RuntimeError('The veteran never passed the inner wicket')
        jun.camera(90)
        traces=forward_wave((jun,),5)
        write(jun.run/'novice-and-the-warden.json',traces)
        if max(f[0]['position'][0] for f in traces)>=inside:
            raise RuntimeError('The novice passed the guarded threshold alone')
        for t in both:
            t.capture('company-before-the-cold-return')
            f,_,p=wait(t.look)
            checkpoint[t.role.name]={'position':vector(p),'hp':float(f['hp'])}
    write(server/'the-gate-party-before-close.json',checkpoint)
    with host(args.build,server,server.name+'-return'),ExitStack() as roster:
        for role in (high,low):
            t=roster.enter_context(guest(args.build,role,role.name+'-return','join'))
            t.capture('same-traveler-on-the-same-side-after-restart')
            f,_,p=wait(t.look)
            write(t.run/'return-comparison.json',dict(before=checkpoint[role.name],after={'position':vector(p),'hp':f['hp']}))
            if (vector(p)[0]>=inside)!=(role==high):
                raise RuntimeError('The cold return changed which side of the gate this traveler occupied')


def goods(role):
    raw=zlib.decompress(blob(role/'Save/characters.db','0'))
    bag=Reader(raw,EQUIP+13*ITEM)
    bag.string()
    bag.take(20)
    rows=[]
    for tab in range(bag.count(64)):
        for slot in range(bag.count(65536)):
            count=bag.integer()
            item=bag.take(ITEM)
            if count:
                rows.append(dict(tab=tab,slot=slot,amount=count,category=item[0],item=item[1],
                                 stamp=struct.unpack_from('<I',item,4)[0],
                                 identity=hashlib.sha256(bytes(b for j,b in enumerate(item)
                                     if j not in (2,3,15,18,19))).hexdigest()))
    return rows


def saved_item(role,kind):
    for item in goods(role):
        if item['category']!=11:continue
        if kind=='cargo' and item['stamp']>>24==0x49 and item['stamp']&15==2:return item
        if kind=='mushroom' and item['item']==15 and not item['stamp']:return item
    return None


def set_down(t, item):
    if item['tab']!=2:raise RuntimeError('Expected a material in the material bag')
    w,h=[int(t.ui.status()[key]) for key in ('width','height')]
    if h<650:
        wnd=private_window(t.role,t.ui)
        ctypes.windll.user32.SetWindowPos(wnd,0,0,0,max(1000,w+32),820,0x0002|0x0004|0x0010)
        wait(lambda:int(t.ui.status()['height'])>=650,15)
        w,h=[int(t.ui.status()[key]) for key in ('width','height')]
    def click(x,y):t.ui.command('click','left',w//2+x-960,h//2+y-504)
    t.ui.command('key','B')
    wait(lambda:t.ui.status()['inventory']=='1')
    click(864,198)
    x=790+(item['slot']%8)*45
    y=280+(item['slot']//8)*45
    click(x,y)
    t.control.command(['attack'],180,1400,610)
    time.sleep(.42)
    t.control.command()
    click(x,y)
    t.ui.command('key','B')
    wait(lambda:t.ui.status()['inventory']=='0')


def road_state(db):
    raw=blob(db,WRIT)
    if not raw:return dict(rescued=0,safe=0)
    rescued,safe=struct.unpack_from('<ii',raw,4)
    # Current 339 appends a dated trip, stock and historic-owner marker to the end of V4.
    res=dict(rescued=rescued,safe=safe,bytes=len(raw),sha256=hashlib.sha256(raw).hexdigest())
    if len(raw)>=472:
        unload,stock,older=struct.unpack_from('<qii',raw,len(raw)-16)
        res.update(unloaded=unload,bottles=stock,historical=older)
    return res


def convoy(args):
    role=role_folder(args.batch+'-carter')
    copy_save(HOMES/identifier(args.carter)/'Save',role)
    world=position(role,(8340242.5,8388617.5,42.08))
    db=role/'Save'/('world_'+world+'.db')
    prior=road_state(db)
    if prior['rescued'] or prior['safe']:
        raise ValueError('Use a still-unresolved campaign; already returned drivers keep their original outcome')
    write(role/'old-road-before-the-wreck.json',prior)
    with guest(args.build,role,role.name) as t:
        t.capture('the-broken-wagon')
        t.move('--actor','Bram Vale','--interact')
        deadline=time.monotonic()+165
        losses=[]
        while time.monotonic()<deadline:
            f,_,foot=wait(t.look)
            if float(f['hp'])<=0:raise RuntimeError('The carter fell while fighting Red Axle')
            foe=next((v for v in t.field.subjects()[0] if v['kind']=='actor' and v['name_or_type']=='Red Axle'),None)
            if not foe:
                if losses:break
                time.sleep(.5)
                continue
            losses.append([f['tick_ms'],f['hp'],foe['hp'],foe['pos']])
            x,y,z=vector(foot)
            dx,dy=foe['pos'][0]-x,foe['pos'][1]-y
            t.camera(math.degrees(math.atan2(dx,-dy)),96)
            t.press(*(['forward','attack'] if math.hypot(dx,dy)>7 else ['attack','ability1']),duration=420)
        write(t.run/'the-ordinary-bandit-fight.json',losses)
        t.move('--actor','Bram Vale','--interact')
        wait(lambda:road_state(db)['rescued'],25)
        t.capture('the-actual-driver-after-the-rescue')
        t.road((8340271.5,8388619.5))
        t.physical((8340273.5,8388622.5),26)
        t.road((8340275.5,8388622.5))
        t.press('pickup')
        t.capture('the-recovered-freight')
        t.road((8340274.5,8388607),(8339990.5,8388607),(8339744,8388606),(8339744.5,8388641.5))
        council=(8339744.5,8388644.5)
        t.physical(council,use=False)
        cargo=wait(lambda:saved_item(role,'cargo'),100)
        set_down(t,cargo)
        t.physical(council)
        wait(lambda:road_state(db)['safe'],25)
        t.capture('the-council-receives-the-load')
        t.road((8339744.5,8388640),(8339748.5,8388640.5))
        seen=[]
        deadline=time.monotonic()+args.minutes*60
        while time.monotonic()<deadline:
            f,_,_=wait(t.look)
            pair=[r for r in t.field.subjects()[0] if r['kind']=='actor' and r['name_or_type'] in ('Bram Vale','Sorrel')]
            evidence=dict(tick=f['tick_ms'],travelers=pair,road=road_state(db))
            seen.append(evidence)
            if len(pair)==2 and not (t.run/'capture-the-driver-and-horse-arrive.bmp').is_file():
                t.capture('the-driver-and-horse-arrive')
            if evidence['road'].get('unloaded',-1)>=0 and evidence['road'].get('bottles')==3 and len(pair)==2:break
            time.sleep(2)
        write(t.run/'the-cart-horse-and-three-bottles.json',seen)
        state=road_state(db)
        if not seen or state.get('unloaded',-1)<0 or state.get('bottles')!=3 or len(seen[-1]['travelers'])!=2:
            raise RuntimeError('The actual two travelers and three unloaded bottles have not yet been observed')
        t.capture('the-saddlebags-and-the-freight-bay')
        mushroom=saved_item(role,'mushroom')
        if mushroom:
            t.move('--actor','Bram Vale')
            set_down(t,mushroom)
            t.move('--actor','Bram Vale','--interact')
            wait(lambda:road_state(db).get('bottles')==2)
            t.press('pickup')
            t.capture('the-bottle-bought-with-a-mushroom')
        write(t.run/'returning-medicine.json',dict(trade_supplied=bool(mushroom),before=prior,after=road_state(db)))
    with guest(args.build,role,role.name+'-return') as t:
        t.capture('the-returned-wagon-after-a-cold-load')
        write(t.run/'saved-wagon-and-stock.json',road_state(db))
    if not mushroom:
        # Jun had two ordinarily collected caps in his old alder save. Reopen the carter's
        # stopped world with his separate existing inventory and traveler credential.
        buyer=role_folder(args.batch+'-medicine-buyer')
        copy_save(HOMES/'juns-fire-beyond-the-old-road42/Save',buyer)
        target=buyer/'Save/world_alder.db'
        if target.exists():
            target.rename(buyer/'juns-original-world-before-visiting.db')
        backup(db,target)
        position(buyer,(8339748.5,8388641.5,71.08),expected_world='alder')
        ingredient=saved_item(buyer,'mushroom')
        if not ingredient:raise RuntimeError('Jun no longer carries his previously collected mushrooms')
        with guest(args.build,buyer,buyer.name) as t:
            t.capture('a-second-traveler-at-brams-cart')
            t.move('--actor','Bram Vale')
            set_down(t,ingredient)
            t.move('--actor','Bram Vale','--interact')
            wait(lambda:road_state(target).get('bottles')==2)
            t.press('pickup')
            t.capture('jun-trades-his-real-mushroom-for-medicine')
        with guest(args.build,buyer,buyer.name+'-return') as t:
            t.capture('the-two-bottles-on-return')
            after=road_state(target)
            if after.get('bottles')!=2:raise RuntimeError('Bram lost the mushroom sale after reopening')
            write(t.run/'the-second-travelers-saved-sale.json',dict(ingredient=ingredient,after=after,
                                                                   inventory=goods(buyer)))


def household(db):
    raw=blob(db,COTTAGE)
    if not raw or len(raw)!=32+26*ITEM or struct.unpack_from('<I',raw)[0]!=0x4e480001:
        raise ValueError(f'Expected a complete historical cottage: {db}')
    revision,tier,count=struct.unpack_from('<iii',raw,20)
    return dict(revision=revision,tier=tier,count=count,owner=hashlib.sha256(raw[4:20]).hexdigest(),
                saved=[hashlib.sha256(raw[32+i*ITEM:32+(i+1)*ITEM]).hexdigest() for i in range(count)],
                house_sha256=hashlib.sha256(raw).hexdigest())


def original_loose_sword(args):
    evidence=TOOLS.parent/'verification/2.2.0-pass-52/finn-and-the-original-cupboard'
    receipt=json.loads((evidence/'the-old-deed-and-its-floor-item.json').read_text(encoding='utf8'))
    source=WORK/'baseline-211/stopped-household-for-the-combined-pass'
    for name,expected in receipt['all_copy_hashes'].items():
        if digest(source/name)!=expected:raise ValueError('Changed original source database '+name)
    home=role_folder(args.batch+'-original-finn')
    copy_save(source,home)
    db=home/'Save/world_ash.db'
    before=household(db)
    if before['house_sha256']!=receipt['old_house_sha256']:raise RuntimeError('Wrong historical deed')
    original=goods(home)
    twin=next(row['identity'] for row in original if row['category']==3 and row['item']==0)
    def quantity(rows):
        return sum(item['amount'] for item in rows if item['identity']==twin)
    floor=tuple(receipt['floor']['world_x_y_z'])
    with guest(args.build,home,home.name) as t:
        t.capture('first-return-to-the-original-occupied-cottage')
        t.road(floor[:2])
        t.capture('where-finn-left-the-first-sword')
        t.press('pickup')
        t.capture('finn-picks-up-his-own-loose-sword')
    after=household(db);inventory=goods(home)
    if before!=after or quantity(inventory)!=quantity(original)+1:
        raise RuntimeError('Inspect Finn’s original loose item and saved bag before continuing')
    with guest(args.build,home,home.name+'-return') as t:
        t.capture('the-cold-original-deed-and-returned-sword')
    if after!=household(db) or quantity(goods(home))!=quantity(inventory):
        raise RuntimeError('The original owner lost the historical sword or deed on cold return')
    write(t.run/'original-deed-and-floor-item.json',dict(original=before,after=after,
          floor=floor,bag_before=original,bag_after=inventory,cold=goods(home)))


def cottage(args):
    origin=WORK/'baseline-211/records'/identifier(args.baseline)
    old=json.loads((origin/'closed-cottage.json').read_text())
    source=Path(old['source'])
    if source.resolve()!=(WORK/'baseline-211/runs'/args.baseline/'Save').resolve():
        raise ValueError('Expected an archival private run')
    for name,sha in old['saved_files'].items():
        if digest(source/name)!=sha:raise ValueError('Historic source has changed: '+name)
    world=next(source.glob('world_*.db'))
    original=household(world)
    if original['count']<1 or original['tier']<1 or original['owner']!=old['house']['owner_sha256']:
        raise ValueError('The old native visit must have actually built and furnished the cottage')
    furniture=json.loads((origin/'original-occupied-cottage.json').read_text())['objects']
    cupboard=next((float(r['x']),float(r['y']),float(r['z'])) for r in furniture if int(r['role'])==3)
    home=role_folder(args.batch+'-owner')
    copy_save(source,home)
    db=home/'Save'/world.name
    native_owner=blob(home/'Save/characters.db','nova/wollay-home/owner/0')
    if not native_owner or hashlib.sha256(native_owner).hexdigest()!=original['owner']:
        raise ValueError('Original character does not possess the historic deed')
    with guest(args.build,home,home.name) as t:
        t.capture('the-old-furnished-house-in-the-new-release')
        t.physical(cupboard[:2],use=False)
        t.capture('old-cupboard-under-the-reticle')
        if household(db)!=original:raise RuntimeError('Opening the old property changed its ownership or possessions')
    # The owner and stranger now visit an independent copy of that same old household online.
    server=role_folder(args.batch+'-cottage-host')
    (server/'Save').mkdir()
    hostdb=server/'Save/world_server_2015.db'
    backup(world,hostdb)
    stranger=role_folder(args.batch+'-visitor')
    copy_save(HOMES/'boat-join21/Save',stranger)
    if blob(stranger/'Save/characters.db','nova/wollay-home/owner/0')==native_owner:
        raise RuntimeError('Visitor has the owner credential')
    position(stranger,(cupboard[0]+.7,cupboard[1]-2.6,cupboard[2]+.08),None,'online_2015')
    # Joining once allocates a real online arrival in the owner's untouched character format.
    with host(args.build,server,server.name):
        with guest(args.build,home,home.name+'-joins','join') as t:
            t.capture('the-legacy-owner-first-joins-the-shared-world')
        position(home,(cupboard[0]-.7,cupboard[1]-2.6,cupboard[2]+.08),None,'online_2015')
        with guest(args.build,home,home.name+'-at-cottage','join') as owner:
            owner.capture('the-owner-on-the-old-cottage-steps')
            with guest(args.build,stranger,stranger.name,'join') as visitor:
                visitor.physical(cupboard[:2],use=False)
                visitor.capture('the-second-traveler-at-the-occupied-cupboard')
                visitor.press('interact')
                time.sleep(2.2)
                if household(hostdb)!=original:raise RuntimeError('Another guest changed the old household')
                owner.physical(cupboard[:2])
                wait(lambda:household(hostdb)['count']==original['count']-1)
                after=household(hostdb)
                if after['owner']!=original['owner'] or after['saved']!=original['saved'][:-1]:
                    raise RuntimeError('Wrong owner or wrong remaining possessions after withdrawal')
                owner.road((cupboard[0],cupboard[1]-2))
                owner.press('pickup')
                owner.capture('the-old-item-returned-to-its-owner')
                visitor.capture('the-guest-sees-the-same-cupboard')
                write(server/'actual-withdrawal.json',dict(original=original,after=after))
    with host(args.build,server,server.name+'-return'),ExitStack() as party:
        for role in (stranger,home):
            t=party.enter_context(guest(args.build,role,role.name+'-cold','join'))
            t.capture('the-original-house-after-a-second-cold-launch')
        if household(hostdb)!=after:raise RuntimeError('Household changed across host restart and reversed join order')
        write(server/'returned-household.json',household(hostdb))


def install_source(path,batch):
    source=path.resolve()
    receipt=Path('nova/engine-pack/build-sha256.json')
    if not (source/receipt).is_file() or not (source/'Cube World Mod Launcher.exe').is_file():
        raise ValueError('Supply the installed release with its matching SDK receipt')
    # Never seed a fresh traveler from saves or persistent mod state bundled with a prior play location.
    # play_session copies this snapshot into every role before starting its ordinary launcher.
    snapshot=WORK/(batch+'-public-input')
    manifest={'source':str(source),'native_sha256':digest(source/'NovaCube.exe'),'receipt_sha256':digest(source/receipt)}
    if snapshot.exists():
        if not (snapshot/'.civic-distribution.json').is_file() or json.loads((snapshot/'.civic-distribution.json').read_text())!=manifest:
            raise ValueError('This batch name has a different input distribution')
    else:
        def omit(folder,names):
            p=Path(folder)
            if p==source:
                return [n for n in names if n in {'Save','verification','.disposable'} or n.endswith('.log')]
            if p==source/'nova':
                return [n for n in names if n in {'state','logs','controls.cfg','controls.tmp'}]
            return []
        shutil.copytree(source,snapshot,ignore=omit)
        write(snapshot/'.civic-distribution.json',manifest)
    return snapshot.name


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--install',required=True,type=Path,help='Installed release directory containing the actual launcher')
    parser.add_argument('--batch',required=True,type=identifier,help='New label for disposable roles and native receipts')
    parser.add_argument('--minutes',type=float,default=15,help='Maximum ordinary in-game attendance per timed civic event')
    parser.add_argument('--carter',default='sundial-courtyard',type=identifier,help='Stopped seed-2015 traveler with unresolved freight')
    parser.add_argument('--baseline',default='cottage52-owner',type=identifier,help='Normally closed occupied 2.1.1 role')
    sub=parser.add_subparsers(dest='phase',required=True)
    for phase in ('fresh','pair','convoy','original-loose-sword','cottage','all'):sub.add_parser(phase)
    attach=sub.add_parser('register',help='Read the register on an already running expedition, e.g. after a real shared guild payout')
    attach.add_argument('role',type=identifier)
    attach.add_argument('run',type=identifier)
    attach.add_argument('--point',nargs=2,type=float,default=HALL_TABLE)
    args=parser.parse_args()
    if args.minutes<=0:parser.error('--minutes must be positive')
    args.build=install_source(args.install,args.batch)
    if args.phase=='register':
        t=Traveler(HOMES/args.role,RECORDS/args.run)
        if digest(t.role/'NovaCube.exe')!=digest(WORK/args.build/'NovaCube.exe'):
            raise RuntimeError('The live traveler belongs to a different release')
        register(t,tuple(args.point))
        return
    phases={'fresh':fresh,'pair':pair,'convoy':convoy,'original-loose-sword':original_loose_sword,'cottage':cottage}
    errors={}
    for phase,action in phases.items():
        if args.phase not in ('all',phase):continue
        try:action(args)
        except (OSError,ValueError,RuntimeError,TimeoutError,StopIteration,subprocess.SubprocessError) as exc:
            errors[phase]=str(exc)
            if args.phase!='all':raise
    if errors:
        write(WORK/(args.batch+'-unresolved-civic-visits.json'),errors)
        raise SystemExit('The recorded civic route has unresolved visits. See the batch receipt.')


if __name__=='__main__':
    main()
