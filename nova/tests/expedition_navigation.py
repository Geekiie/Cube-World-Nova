"""Exercise navigator telemetry freshness, remapped movement and exact-focus gating without starting the game."""
import math
from pathlib import Path
import sys
from types import SimpleNamespace

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
import navigate_field as nav


class Station:
    def __init__(self,kind,blocked):
        self.now=5_000;self.kind=kind;self.blocked=blocked;self.x=10.;self.y=10.;self.yaw=180.;self.pitch=90.
        self.buttons=[];self.tapped=0;self.sent=False;self.old=False;self.menu=0;self.frame_tick=0
        self.key="991" if kind=="actor" else "10,11,1"

    def command(self,actions=(),duration=0,dx=0,dy=0):
        self.sent=True;self.yaw-=dx*.25;self.pitch+=dy*.25
        self.buttons=list(actions)
        if "interact" in self.buttons:self.tapped+=1;self.menu=1

    def latest(self):
        self.now+=181;self.frame_tick=self.now
        heading=math.radians(self.yaw)
        if not self.blocked:
            f=int("forward" in self.buttons)-int("back" in self.buttons)
            r=int("right" in self.buttons)-int("left" in self.buttons)
            self.x+=(f*math.sin(heading)-r*math.cos(heading))*.5
            self.y+=(-f*math.cos(heading)-r*math.sin(heading))*.5
        d=math.hypot(22-self.x,10-self.y)
        wanted=math.degrees(math.atan2(max(d,.001),-1.6+(1. if self.kind=="object" else 0)))
        matched=d<3.3 and abs(nav.shortest(90-self.yaw))<3 and abs(wanted-self.pitch)<5
        row=dict(tick_ms=str(self.now),seed="2015",world="synthetic",x=str(self.x),y=str(self.y),z="100",
                 pitch=str(self.pitch),yaw=str(self.yaw),map="0",cursor=str(self.menu),hp="100",feet="11",grounded="1",
                 selected_npc=self.key if matched and self.kind=="actor" else "772",
                 object_zone_x="10" if matched and self.kind=="object" else "-1",object_zone_y="11",object_index="1")
        return row,row,row

    def subjects(self):
        return [{"kind":self.kind,"id":self.key,"name_or_type":"Nell Reed" if self.kind=="actor" else "74","pos":(22.,10.,100.)}],self.now


def simulate(kind,blocked):
    station=Station(kind,blocked)
    saved_clock=nav.clock_ms
    nav.clock_ms=lambda:station.now
    settings=dict(folder=Path(__file__).parent/"unused-navigation-capture",timeout=20,
                  fresh_timeout=3,tolerance=None,point=None,road_end=False,lane=None,
                  interact=True,jump=False,climb=False,stall=1.4,focus_height=1.6,object_height=1.,camera_speed=50,invert_y=False)
    args=SimpleNamespace(**settings,actor="Nell Reed" if kind=="actor" else None,object="74" if kind=="object" else None)
    report={"aim":[],"checkpoints":[]}
    try:
        if blocked:
            try:nav.drive(args,station,station,report)
            except RuntimeError as error:assert "stalled" in str(error)
            else:raise AssertionError("Expected a blocked route")
            assert station.tapped==0
        else:
            nav.drive(args,station,station,report)
            assert station.tapped==1 and report["after_interact"]["cursor"]==1
            assert report["confirmed_focus"]["focus"]["actor_id" if kind=="actor" else "object_id"]==station.key
    finally:nav.clock_ms=saved_clock


if __name__=="__main__":
    for kind in ("actor","object"):simulate(kind,False)
    simulate("actor",True)
    assert nav.movement(1,0,0)==["left"] and nav.movement(1,0,180)==["right"]
    print("PASS actor and prop approach, observed reticle identity, post-interaction cursor, blocked walk and yaw axes")
