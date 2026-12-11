"""Drive one opted-in game client by native widgets, ordinary controls and its own rendered backbuffer."""
import argparse
import csv
import io
import json
import os
from pathlib import Path
import tempfile
import time

from navigate_field import clock_ms


def latest(path):
    try:
        data=path.read_bytes()
    except (FileNotFoundError,PermissionError):
        return {}
    if not data.endswith(b"\n"):return {}
    rows=list(csv.DictReader(io.StringIO(data.decode("utf8","replace")),delimiter="\t"))
    return rows[-1] if rows and None not in rows[-1].values() else {}


class Client:
    def __init__(self,path,timeout):
        self.path=path
        self.timeout=timeout
        self.status_path=Path(str(path)+".status.tsv")
        self.ack_path=Path(str(path)+".ack.tsv")
        self.token=None

    def status(self,expected=None,online=False):
        deadline=time.monotonic()+self.timeout
        while time.monotonic()<deadline:
            row=latest(self.status_path)
            if row and 0<=clock_ms()-int(row["tick_ms"])<4000:
                if self.token and row["token"]!=self.token:raise RuntimeError("The game session restarted")
                self.token=row["token"]
                arrived=(not online or (row["connected"]=="1" and row["world"].startswith("online_")))
                if arrived and (expected is None or row["screen"]==expected):return row
            time.sleep(.055)
        raise RuntimeError(f"Timed out waiting for live {expected or 'status'} in {self.status_path}")

    def command(self,verb,*parts):
        self.status()
        seq=time.time_ns()
        request=" ".join([self.token,str(seq),verb,*map(str,parts)])+"\n"
        if "\n" in request[:-1] or "\r" in request or len(request)>1800:raise ValueError("Invalid command line")
        payload=request.encode("ascii")
        with tempfile.NamedTemporaryFile(dir=self.path.parent,delete=False) as f:
            f.write(payload);tmp=Path(f.name)
        try:
            deadline=time.monotonic()+self.timeout
            while True:
                try:os.replace(tmp,self.path);break
                except PermissionError:
                    if time.monotonic()>=deadline:raise
                    time.sleep(.025)
        finally:tmp.unlink(missing_ok=True)
        while time.monotonic()<deadline:
            ack=latest(self.ack_path)
            if ack.get("token")==self.token and int(ack["id"])==seq:
                if ack["result"]!="ok":raise RuntimeError(f"{verb}: {ack['detail']} on {ack['screen']}")
                return ack
            if ack.get("token")==self.token and int(ack["id"])>seq:raise RuntimeError("A different writer superseded this command")
            time.sleep(.05)
        raise RuntimeError(f"No native acknowledgement for {verb}, sequence {seq}")

    def wait_screen(self,screen):
        return self.status(screen)

    def field(self,name,value):
        self.command("widget",name)
        self.command("erase",96)
        self.command("text",value)

    def open_row(self,widget,*index):
        kind=widget.split("-")[0]
        # A long list (the test Save keeps every run's character) puts the wanted row below the
        # list's view; scroll toward it with the wheel and try again.
        for attempt in range(40):
            try:
                return self.command("open-row",kind,index[0] if index else "new")
            except RuntimeError as err:
                if "unknown-command" in str(err):break
                if "row-unavailable" not in str(err) or attempt==39:raise
                # The list centres the row it selects: select the lowest row still in view.
                for row in range(int(index[0]) if index else 60,-1,-1):
                    try:self.command("widget",kind+"-row",row);break
                    except RuntimeError as miss:
                        if "widget-unavailable" not in str(miss):raise
                time.sleep(.8)
        # The original replay protocol exposes the live moving Select widget
        # and current index. Wait for the row to settle, then activate it.
        deadline=time.monotonic()+self.timeout
        while time.monotonic()<deadline:
            self.command("widget",widget,*index)
            picked=self.status()
            expected=str(index[0]) if index else picked[kind+"_index"]
            began=time.monotonic()
            while time.monotonic()-began<.4:
                row=self.status()
                if row[kind+"_index"]!=expected:break
                time.sleep(.05)
            else:
                return self.command("widget",kind+"-select")
        raise RuntimeError("The requested "+kind+" row did not remain selected")

    def journey(self,args):
        page=self.status()["screen"]
        if page=="title":
            # The title menu appears a moment after the title screen (its intro); wait for it.
            deadline=time.monotonic()+self.timeout
            while True:
                try:self.command("widget","start");break
                except RuntimeError as err:
                    if "widget-unavailable" not in str(err) or time.monotonic()>deadline:raise
                    time.sleep(.5)
            self.wait_screen("characters")
        else:self.wait_screen("characters")
        if args.action=="new-game" and args.character>=0:
            self.open_row("character-row",args.character)   # a new world for a saved character
        elif args.action=="new-game":
            self.open_row("character-new");self.wait_screen("create-character")
            # The create button hides while the name is already a saved character's (the test
            # Save keeps earlier runs' characters), so try the name, then numbered variants.
            base=args.name[:13]
            for attempt in range(100):
                name=args.name if attempt==0 else f"{base}{attempt}"[:15]
                self.field("character-name",name)
                try:
                    self.command("widget","character-create");break
                except RuntimeError as err:
                    if not any(k in str(err) for k in ("character-name-taken","widget-unavailable")):raise
                    time.sleep(.1)
            else:raise RuntimeError("No free character name for "+args.name)
        else:
            self.open_row("character-row",args.character)
        self.wait_screen("worlds")
        if args.action=="new-game":
            self.open_row("world-new")
            self.wait_screen("create-world")
            self.field("world-seed",str(args.seed))
            for attempt in range(100):
                world=args.world if attempt==0 else f"{args.world[:13]}{attempt}"
                self.field("world-name",world)
                try:
                    self.command("widget","world-create");break
                except RuntimeError as err:
                    if not any(k in str(err) for k in ("world-name-taken","widget-unavailable")):raise
                    time.sleep(.1)
            else:raise RuntimeError("No free world name for "+args.world)
        elif args.action=="resume":
            self.open_row("world-row",args.world_index)
        else:
            self.command("widget","server-menu");self.wait_screen("connect")
            self.field("server-address",args.host);self.command("widget","connect")
        return self.status("game",online=args.action=="join")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder",type=Path)
    parser.add_argument("--file",default="ui.txt")
    parser.add_argument("--timeout",type=float,default=120)
    sub=parser.add_subparsers(dest="action",required=True)
    for name in ("status","wait","widget","open-row","key","text","erase","move","click","wheel","shot","hud-audit",
                 "goto","look","clock","where","foe"):
        part=sub.add_parser(name);part.add_argument("parts",nargs="*")
    fresh=sub.add_parser("new-game");fresh.add_argument("--name",required=True);fresh.add_argument("--world",required=True)
    fresh.add_argument("--seed",type=int,default=2015)
    fresh.add_argument("--character",type=int,default=-1,help="use this saved character instead of creating one")
    for name in ("join","resume"):
        part=sub.add_parser(name);part.add_argument("--character",type=int,default=0)
        if name=="join":part.add_argument("--host",choices=("localhost","127.0.0.1"),default="127.0.0.1")
        else:part.add_argument("--world-index",type=int,default=0)
    args=parser.parse_args()
    if not args.folder.is_dir() or Path(args.file).name!=args.file:parser.error("Use the capture folder and a plain per-run file name")
    client=Client(args.folder/args.file,args.timeout)
    if args.action=="status":result=client.status()
    elif args.action=="wait":
        if len(args.parts)!=1:parser.error("wait requires a screen name")
        result=client.wait_screen(args.parts[0])
    else:
        import msvcrt
        with (args.folder/(args.file+".driver-lock")).open("a+b") as lock:
            lock.seek(0)
            try:msvcrt.locking(lock.fileno(),msvcrt.LK_NBLCK,1)
            except OSError:raise RuntimeError("A driver is already controlling this client")
            result=(client.journey(args) if args.action in ("new-game","resume","join")
                    else client.command(args.action,*args.parts))
    print(json.dumps(result,indent=2))
    if args.action=="shot" and args.parts:print(args.folder/("capture-"+args.parts[0]+".bmp"))


if __name__=="__main__":
    try:main()
    except (OSError,RuntimeError,ValueError) as error:raise SystemExit(str(error))
