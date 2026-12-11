#pragma once
// 2.2.16 (the player: "I just realized you didn't put doors anywhere. Houses need doors. The guild probably
// doesn't and neither do shop stands, but if it's a building as a shop, then it probably needs a
// door."): every revision-7 doorway of a home, a shop building, the inn and the smithies holds
// Alpha's own door object (StaticObjectDoor, door.cub), which opens and closes with the interact
// key as in Alpha's houses. Not the guild hall's open front, not the market stalls, not the open
// timber shed.
//
// A doorway is found in the building's own voxels (pure functions of the plan, so every zone and
// the client agree), measured along its wall: one leaf up to three wide, two leaves (a pair hinged
// at the jambs) for a wider opening. Each leaf turns into the room about its hinge.
//
// The leaves are appended as the zone's very last fixed objects (finish(), after the customization
// bench), so every object before them keeps its saved slot: a zone saved before doors still reads
// its other objects' states (Serializer.cpp skips the door tail).
//
// Tag (unused38): Tag | flags. The host (tend(), WorldUpdate.cpp) opens a closed door for a
// townsperson coming through it and closes a door it opened once nobody is near; a door the
// traveller opened or closed with the interact key keeps that state (PlayerSet) until they use it
// again. A pair's leaves move together.
#include "cube/Zone.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <unordered_map>
#include <vector>

namespace cube::house_doors {
constexpr int Tag=0x48440000;          // 'HD'
constexpr int Mask=0xFFFF0000;
constexpr int RightLeaf=1;             // hinged at its far end (model x = sizeX), turning the other way
constexpr int Paired=2;                // the other leaf is the next object (RightLeaf: the previous)
constexpr int Interior=4;              // a room door inside the building
constexpr int PlayerSet=8;             // the traveller set its state; the townsfolk leave it so
constexpr int CompactPair=32;          // two short internal leaves share one interaction and one saved slot
constexpr int Folding=64,OuterPanel=128;  // transient render flags on a folding door's two panels
constexpr int ResidentOpened=16;       // opened by a townsperson; closes behind them
// Patch 737 (the player, 2026-12-10: "make it so you can't go into the rooms unless you buy one. Currently all the
// doors stay unlocked"): an inn's guest room door. It opens from the hall only for the guest who holds the room
// tonight (InnRegister.h lockedTo, WorldUpdate.cpp; anyone inside the room may let themselves out), no townsperson,
// pet or wandering creature opens it (tend below, WorldAI.cpp), and it always closes again once nobody is by it,
// whoever opened it. The tag is laid with the door (WollayWard.cpp), never saved, so every inn has it.
constexpr int GuestRoom=256;

inline bool is(int tag) { return (tag&Mask)==Tag; }
inline bool is(const Zone::ObjectState &o) { return o.type==StaticObjectDoor && is(o.unused38); }
inline bool rightLeaf(const Zone::ObjectState &o) { return is(o) && (o.unused38&RightLeaf); }

// A folding door has the original hinge and saved slot. Its outer panel folds back
// against its inner panel so that neither crosses the far half of a crowded room.
template<class Object> inline Object compactLeaf(const Object &door,bool outer) {
    Object leaf=door;
    leaf.unused38=(door.unused38&~CompactPair)|Paired|Folding|(outer?OuterPanel:0);
    const int r=door.rotation&3;
    const int ax=r==0?1:r==2?-1:0,ay=r==1?1:r==3?-1:0;
    const float offset=((outer!=rightLeaf(door))?.25f:-.25f)*door.size[0];
    leaf.position[0]=door.position[0]+ax*offset;
    leaf.position[1]=door.position[1]+ay*offset;
    leaf.size[0]=door.size[0]*.5f;
    return leaf;
}

// Per-axis scale of door.cub (6 x 3 x 9) for a leaf: width and height fill the opening (Alpha's own
// doors keep their uniform scale), one block thick.
inline std::array<float,3> scales(const Zone::ObjectState &o,int modelX,int modelY,int modelZ) {
    const float s=o.size[0]/float(modelX);
    if(!is(o)) return {s,s,s};
    return {s,o.size[1]>0.f?o.size[1]/float(modelY):s,o.size[2]>0.f?o.size[2]/float(modelZ):s};
}

// ---- Drawing (GameControllerRender.cpp renderStaticEntity; the buildings probe) ---------------
// 2.2.17 (the player: "the hinge point glitches into the wall when they open"): door.cub is 6 x 3 x 9,
// its frame and panel one voxel deep in the middle of its three rows (y 1), a latch on both faces at
// x 4. Alpha turns its own doors about the model's x 0 edge at the middle of the depth (y 1.5), the
// panel's centre line, so half the panel's thickness swings into the jamb beside it. A town leaf
// (drawn size[0] wide, size[2] tall, size[1] deep: its panel size[1]/3 thick, on the wall's centre
// line) turns about the panel's corner at its jamb end on the room face instead: the jamb's inner
// face. Every point of the leaf then stays on the doorway's side of that face through the whole
// quarter turn, and open, the leaf lies flat against the jamb's face, standing in the room.
// A leaf hinged at its far end (RightLeaf: a pair's second leaf, a single leaf hung from the other
// jamb) is drawn turned half round about its centre (door.cub is the same on both faces), so its
// latch is at the meeting edge, away from its hinge, as on the first leaf.
constexpr int ModelDepth=3;
constexpr float OpenTurn=90.f;         // Alpha's doors open a quarter turn
inline float panel(const Zone::ObjectState &o) { return (o.size[1]>0.f?o.size[1]:1.f)/float(ModelDepth); }
struct Swing { float hx,hy,turn; bool flip; };
// In the leaf's own frame (x along it from its centre toward its model +x end, y through it toward
// the room): the hinge, the signed full turn (degrees), and whether the model is drawn half round.
inline Swing swing(const Zone::ObjectState &o) {
    const bool right=rightLeaf(o);
    if(o.unused38&OuterPanel)return {0.f,0.f,right?OpenTurn:-OpenTurn,!right};
    return {(right?.5f:-.5f)*o.size[0],panel(o)*.5f,right?-OpenTurn:OpenTurn,right};
}
// A point of the drawn model (mx along its width from its centre, my through its depth, blocks, as
// scaled) when the leaf is open by `open` (0 shut .. 1 open): its offset from o.position in world
// axes. The renderer composes the same steps as matrices.
// 2.2.18 (the player: "Doors still aren't fixed. There's a clear gap between the 2 doors."): measured
// again from what is drawn (door.cub 6 x 3 x 9: frame columns x 0 and x 5 solid on every course, the
// panel's middle row; the leaf scaled size[0]/6 x size[1]/3 x size[2]/9 about its centre; the hinge
// and the half-round flip above) and rendered offline from the street (notes2218/npcs-doors-loot.md):
// a closed pair's leaves meet exactly at the opening's centre in every rotation, no gap in the
// model. Two leaves drawn as two meshes with two matrices still only touch along that line, so a
// lit room can show through as a hairline where their edges round apart, and a pair whose leaves
// stood in different states (Alpha's path follow opened a bumped leaf alone; tend() now keeps a pair
// together) showed a whole leaf's gap. The first leaf of a pair now carries an astragal: drawn
// Astragal wider at its meeting edge, under the second leaf (a hair thinner, so the second leaf's
// faces lie in front and nothing fights for the same depth); its hinge end is unchanged.
constexpr float Astragal=.08f;
struct Overlap { float grow=1.f,shift=0.f,thin=1.f; };
inline Overlap overlap(const Zone::ObjectState &o) {
    Overlap v;
    if(!is(o) || !(o.unused38&Paired) || (o.unused38&RightLeaf) || o.size[0]<=.1f) return v;
    if(o.unused38&Folding)return v;
    v.grow=(o.size[0]+Astragal)/o.size[0];
    v.shift=Astragal*.5f;
    v.thin=.97f;
    return v;
}
// Outer panel centre relative to its closed centre. Its far-face hinge travels with
// the inner panel, while the outer panel turns the opposite way about that hinge.
inline std::array<float,2> foldedCenter(const Zone::ObjectState &o,float open) {
    if(!(o.unused38&OuterPanel))return {};
    const float side=rightLeaf(o)?-1.f:1.f;
    const float a=side*open*OpenTurn*.017453292f,c=std::cos(a),n=std::sin(a);
    const float w=o.size[0],h=panel(o)*.5f;
    // As the joint unfolds beside a jamb, its knuckle retracts into the panel. Keep
    // the free edge inside the clear opening even at a shallow angle.
    const float center=1.5f*w*(c-1.f)+3.f*h*std::abs(n);
    const float atJamb=.5f*w*(1.f-c)-h*std::abs(n);
    return {side*(std::min)(center,atJamb),h*(1.f-c)+side*.5f*w*n};
}
// Compose onto the renderer's camera-relative translation. The offline measurement uses this
// same matrix on the shipped models' occupied voxel corners.
template<class Matrix> inline void transform(Matrix &model,const Zone::ObjectState &o,int w,int d,int h,float open) {
    const auto fit=scales(o,w,d,h);
    const auto pivot=swing(o);
    const auto meeting=overlap(o);
    model.rotateZ(float(o.rotation*90));
    const auto center=foldedCenter(o,open);
    model.translate(center[0]+pivot.hx,center[1]+pivot.hy,0.f);
    model.rotateZ(pivot.turn*open);
    model.translate(-pivot.hx,-pivot.hy,0.f);
    model.translate(meeting.shift,0.f,0.f);
    model.scale(meeting.grow,meeting.thin,1.f);
    if(pivot.flip)model.rotateZ(180.f);
    model.scale(fit[0],fit[1],fit[2]);
    model.translate(-w*.5f,-d*.5f,0.f);
}
inline void drawnPoint(const Zone::ObjectState &o,float open,float mx,float my,float &wx,float &wy) {
    const Swing s=swing(o);
    if(s.flip) { mx=-mx;my=-my; }
    const Overlap v=overlap(o);
    mx=mx*v.grow+v.shift;my*=v.thin;
    const float a=s.turn*open*0.017453292f,c=std::cos(a),n=std::sin(a);
    const float rx=mx-s.hx,ry=my-s.hy;
    const auto center=foldedCenter(o,open);
    const float lx=center[0]+s.hx+c*rx-n*ry,ly=center[1]+s.hy+n*rx+c*ry;
    switch(o.rotation&3) {
    case 0: wx=lx;wy=ly;break;
    case 1: wx=-ly;wy=lx;break;
    case 2: wx=-lx;wy=-ly;break;
    default: wx=ly;wy=-lx;break;
    }
}

// A measured doorway along a wall, in world cells: the first opening cell, the unit step along the
// wall, the unit direction into the room, the course under the opening (its floor), its width
// (cells) and clear height (courses).
// farEnd: a single leaf hinged at the run's far end (it turns the other way, still into the room);
// pairFrom: the narrowest opening hung with a pair of leaves.
struct Doorway { int x=0,y=0,stepX=1,stepY=0,inX=0,inY=1,floor=0,width=0,height=0; bool interior=false,farEnd=false,compactPair=false; int pairFrom=4; bool guestRoom=false; };

// Alpha furniture rotation whose model +y (the side a door turns toward) points along (dx,dy).
inline int rotationToward(int dx,int dy) { return dy>0 ? 0 : dx<0 ? 1 : dy<0 ? 2 : 3; }

// The leaves of a doorway (one up to three wide, else a pair), appended to out.
inline void leaves(const Doorway &d,std::vector<Zone::Object> &out) {
    if(d.width<1 || d.height<2) return;
    const int r=rotationToward(d.inX,d.inY);
    // The leaf's width axis (model +x) at that rotation.
    const int ax=r==0?1:r==1?0:r==2?-1:0, ay=r==0?0:r==1?1:r==2?0:-1;
    // Centre of the opening (world), on the wall's centre line.
    // Keep the world column exact. At the Alpha starting latitude (2^23), a float rounds away an entire half block.
    const Fixed cx=Fixed(d.x)+(.5f+d.stepX*(d.width-1)*.5f);
    const Fixed cy=Fixed(d.y)+(.5f+d.stepY*(d.width-1)*.5f);
    const bool pair=d.width>=d.pairFrom;
    const float leaf=pair ? float(d.width)*.5f : float(d.width);
    for(int i=0;i<(pair?2:1);++i) {
        Zone::Object o;
        o.type=StaticObjectDoor;
        o.rotation=r;
        const float off=pair ? (i==0 ? -leaf*.5f : leaf*.5f) : 0.f;
        o.position={cx+ax*off,cy+ay*off,Fixed(d.floor+1)};
        o.size={leaf,1.f,float(d.height)};
        o.active=StaticObjectActive;          // closed
        o.unused38=Tag|(pair?Paired:0)|((pair ? i==1 : d.farEnd)?RightLeaf:0)|(d.interior?Interior:0)|(d.compactPair?CompactPair:0)|
                       (d.guestRoom?GuestRoom:0);
        out.push_back(o);
    }
}

// Measures the opening through wall cell (x,y) at course z (the first course above the floor):
// it runs along the wall while the cell and the two courses above it are open; its height is the
// lowest open column, at most seven. solid(x,y,z) is the building's own voxel test. The cells
// either side of the run must be solid at z (jambs), and the floor under it solid.
template<class Solid>
inline bool measure(Solid &&solid,int x,int y,int z,int stepX,int stepY,int inX,int inY,int maxWidth,bool interior,Doorway &out) {
    auto open=[&](int cx,int cy){ return !solid(cx,cy,z) && !solid(cx,cy,z+1) && !solid(cx,cy,z+2); };
    if(!open(x,y) || !solid(x,y,z-1)) return false;
    int lo=0,hi=0;
    while(lo>-maxWidth && open(x+stepX*(lo-1),y+stepY*(lo-1))) --lo;
    while(hi<maxWidth && open(x+stepX*(hi+1),y+stepY*(hi+1))) ++hi;
    const int width=hi-lo+1;
    if(width>maxWidth) return false;
    if(!solid(x+stepX*(lo-1),y+stepY*(lo-1),z) || !solid(x+stepX*(hi+1),y+stepY*(hi+1),z)) return false;
    int height=7;
    for(int k=lo;k<=hi;++k) {
        const int cx=x+stepX*k,cy=y+stepY*k;
        if(!solid(cx,cy,z-1)) return false;
        int h=0;
        while(h<7 && !solid(cx,cy,z+h)) ++h;
        height=(std::min)(height,h);
    }
    // The room side and the street side are open (a doorway, not a niche).
    if(solid(x+inX,y+inY,z) || solid(x-inX,y-inY,z)) return false;
    out.x=x+stepX*lo;out.y=y+stepY*lo;out.stepX=stepX;out.stepY=stepY;out.inX=inX;out.inY=inY;
    out.floor=z-1;out.width=width;out.height=height;out.interior=interior;
    return true;
}

// ---- Generation: doors wait until the zone's last fixed object -------------------------------
struct Pending { const void *zone=nullptr; int zx=0,zy=0; std::vector<Zone::Object> doors; };
inline Pending &pending() { thread_local Pending store; return store; }
// A leaf for this zone (its centre must lie in it). Duplicates (the same leaf offered twice) are dropped.
inline void add(Zone &zone,const Zone::Object &o) {
    if(int(o.position[0])/256!=zone.m_position[0] || int(o.position[1])/256!=zone.m_position[1]) return;
    auto &p=pending();
    if(p.zone!=&zone || p.zx!=zone.m_position[0] || p.zy!=zone.m_position[1]) { p.zone=&zone;p.zx=zone.m_position[0];p.zy=zone.m_position[1];p.doors.clear(); }
    for(const auto &d:p.doors)
        if(d.position[0].raw==o.position[0].raw && d.position[1].raw==o.position[1].raw && d.position[2].raw==o.position[2].raw) return;
    p.doors.push_back(o);
}
inline void add(Zone &zone,const std::vector<Zone::Object> &leavesOf) {
    // A pair is offered whole or not at all, so the partner of a leaf is always its neighbour.
    if(leavesOf.size()==2) {
        const Zone::Object &a=leavesOf[0],&b=leavesOf[1];
        auto mine=[&](const Zone::Object &o){
            return int(o.position[0])/256==zone.m_position[0] && int(o.position[1])/256==zone.m_position[1];
        };
        if(!mine(a) || !mine(b)) {
            // A pair split by a zone seam: one leaf of the full width in the zone that holds the centre.
            Zone::Object one=a;
            one.position[0]=a.position[0]+(b.position[0]-a.position[0])/2;
            one.position[1]=a.position[1]+(b.position[1]-a.position[1])/2;
            one.size[0]=a.size[0]+b.size[0];
            one.unused38=(a.unused38&~(Paired|RightLeaf));
            add(zone,one);
            return;
        }
    }
    for(const auto &o:leavesOf) add(zone,o);
}
// World::generateZone, after the customization bench and before the zone's saved changes load.
inline void finish(Zone &zone) {
    auto &p=pending();
    if(p.zone==&zone && p.zx==zone.m_position[0] && p.zy==zone.m_position[1])
        for(const auto &d:p.doors) zone.m_objects.push_back(d);
    p.zone=nullptr;p.doors.clear();
}
// Serializer: how many house doors end the zone's fixed objects (a zone saved before them has
// that many fewer object states).
template<class Objects> inline int tail(const Objects &objects,int fixedCount) {
    int n=0;
    while(n<fixedCount && is(objects[size_t(fixedCount-1-n)].unused38) && objects[size_t(fixedCount-1-n)].type==StaticObjectDoor) ++n;
    return n;
}

// ---- Host: townsfolk open doors in their way; a door they opened closes behind them ----------
// The partner leaf of a pair (index of the other leaf in the zone's objects, or -1).
template<class Objects> inline int partner(const Objects &objects,int index) {
    const auto &o=objects[size_t(index)];
    if(!is(o) || !(o.unused38&Paired)) return -1;
    const int other=(o.unused38&RightLeaf) ? index-1 : index+1;
    if(other<0 || other>=int(objects.size()) || !is(objects[size_t(other)]) || !(objects[size_t(other)].unused38&Paired)) return -1;
    return other;
}
// Distance (blocks, in the ground plane) from a point to the closed leaf's box, and whether the
// point's height overlaps the doorway.
inline float reach(const Zone::ObjectState &o,const plasma::Vector<3,Fixed> &p) {
    float hx=o.size[0]*.5f,hy=o.size[1]*.5f;
    if(o.rotation%2) std::swap(hx,hy);
    const float dx=(std::max)(0.f,std::fabs(float(p[0]-o.position[0]))-hx),dy=(std::max)(0.f,std::fabs(float(p[1]-o.position[1]))-hy);
    const float dz=float(p[2]-o.position[2]);
    if(dz< -1.5f || dz>o.size[2]+1.f) return 99.f;
    return std::sqrt(dx*dx+dy*dy);
}
constexpr float OpenReach=1.6f;       // a townsperson this near (centre to the leaf) has it opened
constexpr float CloseClear=2.4f;      // nobody within this of a door it opened: it closes
constexpr int CloseAfter=3500;        // ms after it opened at the soonest
// 2.2.18 (the player: one NPC "stuck infront of a house doing animations and wont stop opening and closing
// a door which is getting annoying because of the sound effect"): a townsperson whose way through a
// door failed (or who stood at its edge, swaying in and out of reach) had it opened the moment they
// came within 1.6 and closed 3.5 s after it opened whenever they had stepped past 2.4 at that
// quarter second, then opened again: a lever sound every few seconds, for as long as they stayed.
// Now, on the host:
// - the door closes only once nobody has been within CloseClear for ClearFor ms on end (anyone in
//   or by the doorway holds it open), and never sooner than CloseAfter after it opened;
// - a townsperson cannot open it again within ReopenGap of its closing (they wait or go round);
// - a door that a townsperson has worked Churn times in a minute stays open HoldOpen ms;
// - a pair makes one sound, a leaf at most one sound per SoundGap, and the world at most
//   SoundsPerSecond door sounds a second (the rest move silently);
// - a pair whose leaves disagree (Alpha's path follow opens a leaf it bumps, alone and unsent:
//   WorldAI.cpp, now only for creatures that are not townsfolk) is brought back together.
constexpr int ClearFor=3500;
constexpr int ReopenGap=3000;
constexpr int Churn=5;
constexpr int HoldOpen=45000;
constexpr int SoundGap=2500;
constexpr int SoundsPerSecond=3;
struct Memory { unsigned lastNear=0,lastClose=0,lastSound=0,holdUntil=0,churnSince=0; int churn=0; bool known=false; };
inline Memory &memory(int zx,int zy,int index) {
    static std::unordered_map<long long,Memory> book;
    if(book.size()>40000) book.clear();
    const long long key=((long long)(zx&0xFFFFF)<<40)|((long long)(zy&0xFFFFF)<<20)|(long long)(index&0xFFFFF);
    return book[key];
}
inline bool soundFree(unsigned now) {
    static unsigned second=0;static int made=0;
    if(now/1000u!=second) { second=now/1000u;made=0; }
    if(made>=SoundsPerSecond) return false;
    ++made;return true;
}
// One door of a zone (index), every 250 ms of the clock: World::update's object loop on the host.
// W is World (kept generic so the probe compiles without it). Returns true when it changed.
template<class W,class Out> inline bool tend(W &world,Zone &zone,int index,Out &out) {
    auto &objects=zone.m_objects;
    auto &o=objects[size_t(index)];
    if(!is(o)) return false;
    const unsigned now=unsigned(world.getClock());
    const int other=partner(objects,index);
    // A pair is tended from its first leaf (the second follows).
    if(other>=0 && (o.unused38&RightLeaf)) return false;
    Memory &m=memory(zone.m_position[0],zone.m_position[1],index);
    if(!m.known) { m=Memory();m.known=true;m.lastNear=now;m.lastClose=now-ReopenGap; }
    bool resident=false,anyone=false;
    const bool guestRoom=(o.unused38&GuestRoom)!=0;      // patch 737: nobody's to open, always closes itself
    for(auto it=world.m_creatures.begin();it!=world.m_creatures.end();++it) {
        auto *c=it->second;
        if(!c || c->m_entityData.hp<=0) continue;
        const auto &p=c->m_entityData.position;
        if(std::fabs(float(p[0]-o.position[0]))>8.f || std::fabs(float(p[1]-o.position[1]))>8.f) continue;
        float r=reach(o,p);
        if(other>=0) r=(std::min)(r,reach(objects[size_t(other)],p));
        if(r<CloseClear) anyone=true;
        if(r<OpenReach && !guestRoom && c->m_entityData.hostilityType==HostilityFriendlyNpc) resident=true;
        if(resident && anyone) break;
    }
    if(anyone) m.lastNear=now;
    const bool partnerOpen=other>=0 && !objects[size_t(other)].active;
    const bool isOpen=!o.active || partnerOpen;
    bool open=false,close=false;
    if(isOpen) {
        const bool residentOpened=guestRoom || ((o.unused38|(other>=0?objects[size_t(other)].unused38:0))&ResidentOpened)!=0;
        const bool playerHeld=!guestRoom && (((o.unused38&PlayerSet) && !o.active) || (other>=0 && (objects[size_t(other)].unused38&PlayerSet) && partnerOpen));
        // Opened by a townsperson (or by nobody's say: a stray leaf of a pair), nobody by it for a
        // while, not held open after a stuck walker's churn.
        if(!playerHeld && (residentOpened || (other>=0 && o.active!=objects[size_t(other)].active)) &&
           int(now-m.lastNear)>=ClearFor && int(now-m.holdUntil)>=0 &&
           (o.active || o.transitionTime>=CloseAfter))
            close=true;
    } else if(resident && int(now-m.lastClose)>=ReopenGap) {
        open=true;
    }
    if(!open && !close) {
        // A pair split while someone stands by it: the closed leaf joins the open one, silently.
        if(other>=0 && o.active!=objects[size_t(other)].active && anyone) {
            auto &d=o.active ? o : objects[size_t(other)];
            const int i=o.active ? index : other;
            world.setObjectActive(&d,&out,false);
            if(!out.sounds.empty()) out.sounds.pop_back();
            d.unused38=(d.unused38|ResidentOpened)&~PlayerSet;
            out.objects.emplace_back(plasma::Vector<3,int>(zone.m_position[0],zone.m_position[1],i),d);
            return true;
        }
        return false;
    }
    if(open) {
        if(m.churn==0 || now-m.churnSince>60000u) { m.churn=0;m.churnSince=now; }
        if(++m.churn>=Churn) { m.holdUntil=now+unsigned(HoldOpen);m.churn=0;m.churnSince=now; }
    } else m.lastClose=now;
    const bool sound=int(now-m.lastSound)>=SoundGap && soundFree(now);
    if(sound) m.lastSound=now;
    bool sounded=false;
    auto set=[&](int i) {
        auto &d=objects[size_t(i)];
        if(bool(d.active)!=close) {          // (a leaf already in that state only has its flags set)
            const size_t before=out.sounds.size();
            world.setObjectActive(&d,&out,close);
            if(out.sounds.size()>before && (!sound || sounded)) out.sounds.pop_back();
            else if(out.sounds.size()>before) sounded=true;
        }
        // A townsperson may open a door the traveller shut; it then closes again behind them.
        if(open) d.unused38=(d.unused38|ResidentOpened)&~PlayerSet; else d.unused38&=~ResidentOpened;
        out.objects.emplace_back(plasma::Vector<3,int>(zone.m_position[0],zone.m_position[1],i),d);
    };
    set(index);
    if(other>=0) set(other);
    return true;
}
// The traveller's interact key on a door (WorldUpdate.cpp InteractionUseObject, after the toggle):
// the door now keeps the state they gave it, and a pair's other leaf follows it.
template<class W,class Out> inline void used(W &world,Zone &zone,int index,Out &out) {
    auto &objects=zone.m_objects;
    auto &o=objects[size_t(index)];
    if(!is(o)) return;
    o.unused38=(o.unused38|PlayerSet)&~ResidentOpened;
    const int other=partner(objects,index);
    if(other<0) return;
    auto &d=objects[size_t(other)];
    if(d.active!=o.active) world.setObjectActive(&d,&out,o.active!=0);
    d.unused38=(d.unused38|PlayerSet)&~ResidentOpened;
    out.objects.emplace_back(plasma::Vector<3,int>(zone.m_position[0],zone.m_position[1],other),d);
}

// ---- Probe -----------------------------------------------------------------------------------
// A leaf stands in an open doorway: its cells are air from its floor up to its height, the cells
// at its ends' outsides (the jambs, or the other leaf) hold it, and the floor is under it.
template<class W> inline bool probeCheck(W &world,const Zone::Object &o,std::string &why) {
    const float hx=(o.rotation%2) ? .5f : o.size[0]*.5f,hy=(o.rotation%2) ? o.size[0]*.5f : .5f;
    const int z0=int(std::floor(float(o.position[2])+.01f));
    const double px=toBlocks(o.position[0]),py=toBlocks(o.position[1]);
    for(double qx=px-hx+.25;qx<px+hx;qx+=.5) for(double qy=py-hy+.25;qy<py+hy;qy+=.5) {
        const int x=int(std::floor(qx)),y=int(std::floor(qy));
        if(!world.solid(x,y,z0-1)) { why="no floor under it"; return false; }
        for(int z=z0;z<z0+int(o.size[2]+.01f);++z) if(world.solid(x,y,z)) { why="a solid voxel inside the leaf"; return false; }
    }
    if(o.unused38&Paired) return true;
    // Jambs at both ends of a single leaf.
    const float ex=(o.rotation%2) ? 0.f : hx+.5f,ey=(o.rotation%2) ? hy+.5f : 0.f;
    if(!world.solid(int(std::floor(px+ex)),int(std::floor(py+ey)),z0) || !world.solid(int(std::floor(px-ex)),int(std::floor(py-ey)),z0)) {
        why="no jamb at an end";return false;
    }
    return true;
}
}
