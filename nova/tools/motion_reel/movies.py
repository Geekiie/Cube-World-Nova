"""Render the exported animation tracks with illustrative contact effects."""
from studio import *
import av, time, random, argparse
from math import sin,cos,pi,exp
from collections import deque

def clip(x):return max(0.,min(1.,x))
def ease(x):
    v=clip(x);return v*v*(3.-2.*v)
def mix(a,b,v):return a+(b-a)*v
def axis(r):
    return r[:,2]
def align(v):
    z=v/np.linalg.norm(v)
    x=np.cross([0.,0.,1.],z)
    if np.linalg.norm(x)<.001:x=vec(1.,0.,0.)
    else:x/=np.linalg.norm(x)
    return np.column_stack((x,np.cross(z,x),z))

class Movie:
    def __init__(self,c):
        self.c=c
        self.gs=c.id<=2
        self.hop=bool(c.flags&1024)
        self.hits=(c.strokes[:,2].tolist() if self.gs else
            [c.hit+j*c.period for j in range(c.beats)] if c.beats>1 else
            [max(c.hit,c.delay)+j*c.every for j in range(c.count)])
        # Charged ranged arts need flight time after the release pose.
        if c.id in (4001,4002,4011,4021,4022):self.hits=[c.hit+185]
        if c.gear=='Bow' and c.act!='Volley' and not c.prep:self.hits=[t+100 for t in self.hits]
        if c.id==3097:self.hits=[90+330*j for j in range(5)]
        if c.id==3202:self.hits=[c.hit+400]
        if c.id==3224:self.hits=[c.hit+740]
        self.span=max(c.length,self.hits[-1]+500)
        self.replay=self.span<=2250
        self.second=max(1950,self.span+660)
        self.speed=2. if self.span<=1270 or self.gs else 1.5
        self.trim=0
        self.frames=round(max(4500,self.second+(self.span-self.trim)*self.speed+340 if self.replay else self.span+900)*.06)
        self.total=self.frames/60.
        self.sparks=[]
        rng=random.Random(c.id)
        for i in range(36):
            a=rng.random()*pi*2;v=rng.uniform(.4,1)
            self.sparks.append((v*cos(a),v*sin(a),rng.uniform(.3,1),rng.uniform(.48,1.15)))
        self.tracks=[deque(),deque()]
        self.prev=-1000

    def frame(self,stage,idx):
        c=self.c
        now=idx*1000/60
        repeat=self.replay and now>=self.second
        ms=(now-self.second)/self.speed+self.trim if repeat else now-330.
        if ms<self.prev or ms-self.prev>40:
            for trail in self.tracks:trail.clear()
        self.prev=ms
        hits=self.hits
        hit=min(hits,key=lambda x:abs(x-ms))
        dt=ms-hit
        pulse=max(0.,(1.-abs(dt)/160.))
        on=0<=ms<=self.span
        local=ms
        if c.id==3097 and 0<=ms<1650:local=ms%330
        if self.hop:
            local=ms-min(c.count-1,max(0,int(ms//c.every)))*c.every
        d=c.data[min(len(c.data)-1,max(0,round(local*.12)))]
        w=d[12] if local>=0 and local<c.length else 0.
        if self.gs:w=1.
        if self.gs and ms>=0:
            beat=int(d[26])
            move=['Opening cut','Rising lift','Overhead drop','Low reap','Turning sweep','Backhand','Shoulder cut'][c.strokes[beat,0]-224]
            label=('Held' if c.id==2 else 'Taps')+f'   ·   Hit {beat+1:02d}   /   {move}'
        elif ms<0:label='Ready   ·   '+c.gear
        elif ms<c.prep:label='Charge   ·   '+c.name
        elif ms<c.hit-80:label='Windup   ·   '+c.verb
        else:label=c.verb if len(hits)==1 else c.verb+'   ·   Beat %d / %d'%(hits.index(hit)+1,len(hits))
        if ms>hits[-1]+210 and ms<self.span:label='Recovery   ·   '+('Greatsword' if self.gs else c.verb)
        if ms>=self.span:label='Ready   ·   '+c.gear
        if repeat:label=('Replay  1/2x' if self.speed==2 else 'Replay  2/3x')+'   ·   '+label
        elif not self.gs:label='1x   ·   '+label
        objs=[];particles=[]
        def obj(n,pos,r=I,scale=1.,color=(1,1,1),flash=0.,glow=0.):
            objs.append((n,pos,r*scale,color,flash,glow))
        def cube(pos,size,color,glow=.8):
            if size>.045:particles.append((*pos,size,*color,glow))
        def bar(start,end,width,color,glow=.5):
            v=end-start
            if np.linalg.norm(v)>.02:obj('white',(start+end)*.5,align(v),[width,width,np.linalg.norm(v)],color,0,glow)
        hue=c.color
        pale=.4*hue+.6
        hot=vec(1.,.81,.46)
        if self.gs:
            hue=hot if c.strokes[int(d[26]),0] in (226,228) else vec(1.,.54,.16)
            pale=.4*hue+.6
        # Distances on the compact demonstration plinth are scaled to keep both actors visible.
        near=self.gs or c.act in ['Chop','Stab','Bash','LowCut','Cross','Sweep','Spin','Flurry','Rush','Leap']
        radius=13. if self.gs or c.gear in ['Greatsword','Greatmace'] else 9.8 if near else 15.5
        travel=0.;jump=0.;strafe=0.
        if c.id==3005:
            radius=12.
            travel=30.*ease((ms-210.)/380.)-18.
        elif c.act=='Leap':
            jump=10.*sin(pi*clip(local/max(c.hit,1)))
            travel=5.*ease(local/c.hit)*(1.-ease((local-c.hit)/330.))
        elif c.act in ['Stab','Cross','Bash','Flurry','Rush','Spin'] and c.gear!='Greatsword':
            travel=(8. if c.act in ['Rush','Bash','Stab'] else 5.)*w*(.67+.33*pulse)
        elif c.act=='Recoil':travel=-5*w;jump=4.*w
        if c.id==3097:strafe=4.*sin(pi*ms/330.)*w
        if c.id==3108:jump=6.*sin(pi*clip(ms/1270))
        base=vec(strafe,-radius+travel,jump)+d[23:26]*w*7.
        root=rot(0,d[19]*w,d[14] if c.act=='Spin' else d[14]*w)
        body=root@rot(d[15]*w,0,d[13]*w)
        head=root@rot(.38*d[15]*w,0,.28*d[13]*w)
        chest=base+vec(0,0,9.25+w*d[16]+.16*sin(ms*.006))
        obj('floor',vec(0,0,0),I,[6.,6.,4.4])
        obj('body'+str(c.role),chest,body,.82 if c.role in (2,4) else .95)
        obj('head'+str(c.role),chest+body@vec(0,0,5)+head@vec(0,0,4.15),head,1.02)
        for side in [-1,1]:
            foot=root@vec(2.6*side,side*d[17]*w*2.5,0.)
            foot[2]=1.53+max(0,d[18]*w*(side if self.gs else (1 if side>0 else .6)))
            obj('foot',base+foot,root@rot(z=-side*9),.77)
        # Real pose rotation, model offset and separate left and right weapon frames.
        palms=[];ends=[]
        weapon=c.gear
        for j,side in enumerate([1,-1]):
            rest=vec(5.65*side,2.35,-2.)
            wrist=vec(-24,side*14,-side*12)
            if weapon in ['Greatsword','Greatmace']:
                rest=vec(3.8,5.,.6) if j==0 else vec(3.35,4.1,-.95)
                wrist=vec(-31,14,0)
            if self.gs:
                rest=c.data[0,3*j:3*j+3]
                wrist=c.data[0,6+3*j:9+3*j]
            if weapon=='Bow' and j==0:wrist=vec(-8,5,3)
            ang=d[6+j*3:9+j*3]
            turn=body@rot(*(wrist+((ang-wrist+180.)%360.-180.)*w))
            hand=chest+body@mix(rest,d[3*j:3*j+3],w)
            palms.append(hand)
            obj('hand',hand,turn,.71)
            held=weapon if j==0 or weapon=='Daggers' else 'shield' if weapon=='Shield' else ''
            if held=='Shield':held='Sword'
            if held=='Spear' and c.hit<=ms<c.length-30:held=''
            if held in ('Sword','Greatsword','Greatmace','Daggers','Staff','Bow','shield','Spear'):
                sc,tip={'Greatsword':(.79,32),'Greatmace':(.79,27),'Sword':(.77,21),'Daggers':(.8,13.5),
                   'Staff':(.7,30),'Bow':(.75,16.5),'shield':(.92,5.5),'Spear':(.85,23)}[held]
                if held=='shield':turn=turn@rot(z=-90)
                if held=='Bow':turn=turn@rot(y=9)
                obj(held,hand,turn,sc,(1.13,1.15,1.21))
                end=hand+axis(turn)*(sc*tip)
                if held=='Staff':cube(end,1.7,hue,1.)
                if held=='Bow' and d[21] and w>.3:obj('arrow',hand+vec(0,-1.,.45),rot(31 if c.act=='Volley' else 0,0,0),.8)
            else:
                end=hand
                if weapon in ['Rune focus','Bracelets','Gauntlets']:
                    obj('white',hand-turn[:,1]*1.3,turn,[4.,1.1,3.4],(.25,.28,.36))
                    cube(hand+turn[:,2]*1.5,1.3,hue,.7)
            ends.append(end)
            track=self.tracks[j]
            if d[20] and w>.4 and (held or c.act in ['Spin','Cross','Flurry']):
                track.append((ms,end.copy()))
            while track and ms-track[0][0]>138:track.popleft()
            for (ta,a),(tb,b) in zip(track,list(track)[1:]):
                k=clip(1.-(ms-ta)/155.)
                count=min(14,1+int(np.linalg.norm(a-b)/.8))
                if np.linalg.norm(a-b)>20.:continue
                for l in range(count):
                    cube(mix(a,b,l/count),.33+.92*k,(.35+.73*k)*mix(hue,pale,k),k)
        # Damped recoil about the dummy's planted base, independent from the character track.
        recoil=sum(sin((ms-h)*.022)*exp(-(ms-h)*.009) for h in hits if ms>h)
        target=vec(0,radius,0)
        if c.id==3005:target[1]+=10*ease(dt/230.)
        if c.id==3038:target[2]+=4*sin(pi*clip(dt/350.))
        if c.id==3051:target[1]+=6*ease((ms-c.hit)/270)
        if c.id==3046:
            a=max(0,ms-c.hit)*.006
            target[:2]+=vec(6*cos(a),4*sin(a))*ease((ms-c.hit+300)/300)*clip(1-a/18)
        dummy=rot(-24*recoil,8*recoil,180)
        obj('dummy',target,dummy,.89,(1.,1.,1.),.36*clip(1.-abs(dt-12.)/80.))
        aim=target+vec(0,0,10)
        if c.id in (3038,3046,3051):aim=vec(0,radius,10)
        if c.id==3040:aim=base+vec(0,0,10)
        if on or -180<=dt<=540:
            effects(c,ms,hits,dt,hit,base,aim,palms,ends,hue,particles,cube,bar,obj,self.sparks)
        lamp=(*aim,float(.93*pulse))
        return stage.render(objs,particles,base,target,lamp,hue,label,now*.001,self.total,1.18 if c.id==3005 else 1.03 if weapon in ['Staff','Greatsword','Greatmace','Spear'] or c.act=='Leap' else 1.)

def effects(c,ms,hits,dt,hit,base,aim,hands,ends,hue,particles,cube,bar,obj,sparks):
    look=c.look
    light=.48*hue+.52
    floor=aim-vec(0,0,9.5)
    source=hands[0]
    if c.act=='LowCut':aim=aim-vec(0,0,5)
    if c.id==3023:aim=aim+vec(0,0,6)
    def ring(center,r,k,phase=0.,n=42):
        for j in range(n):
            a=phase+2*pi*j/n
            cube(center+vec(r*cos(a),r*sin(a),0),k*(1.32 if j%6==0 else .78),light if j%6==0 else hue,.75)
    def streak(a,b,k):
        for j in range(21):
            u=j/20
            cube(mix(a,b,u),k*(.25+.75*u),mix(hue,light,u),.8)
    # Windup motes, then a moving trail or sustained field for this family of moves.
    if 0<=ms<hits[0] and (c.prep or c.role in (2,4) or c.kind=='Ultimate'):
        t=ms/hits[0]
        for j,(x,y,z,s) in enumerate(sparks[:21]):
            r=(1.-(t*1.6+s*4)%1)*11
            cube(hands[j%2]+vec(x*r,y*r,(z-.6)*r*2),s*(.3+.65*t),hue)
    if ms<0:return
    active=clip((ms-hits[0]+160)/140)*clip((hits[-1]+450-ms)/330)
    if c.id==3005 and 210<ms<680:
        for j,(x,y,z,s) in enumerate(sparks):
            v=(ms*.003+s*3)%1
            cube(base+vec(x*4,y*2-v*12,1+z*v*6),1.05*(1-v)*clip((680-ms)/90),vec(.72,.55,.39),.14)
    if c.id==3202:
        for j in range(5):
            age=ms-c.hit-100*j
            if not 0<=age<=480:continue
            root=mix(base,floor,.22+.195*j)
            scale=ease(age/98)*(1-ease((age-220)/260))
            for l in range(6):
                cube(root+vec(0,.33*l,l*2*scale),scale*(4.2-.61*l),hue*(.4+.12*l),l*.1)
        look='Burst'
    if c.id==3224 and c.hit<=ms<hit:
        v=clip((ms-c.hit)/740)
        pos=mix(hands[0],aim,v)
        obj('white',pos,rot(ms*.15,30,ms*.06),3.2,light,0,.6)
        for j in range(14):
            a=ms*.016+j*.45
            cube(pos+vec(3.4*cos(a),sin(2*a),3.4*sin(a)),.83,hue)
        if v>.58:
            for j in range(11):
                cube(mix(pos,aim,j/10)+vec(1.1*sin(ms*.038+j*3),0,.7*cos(ms*.048+j*4)),.88,hue)
        return
    if c.act=='Volley' and 0<=ms-c.hit<200:
        u=(ms-c.hit)/200
        for j in [-1,0,1]:
            p=source+vec(5*j*u,16*u,34*u)
            obj('arrow',p,rot(64,0,-10*j),.84)
            streak(p-vec(0,6,11),p,.88)
    if -330<dt<0:
        span=185 if c.prep else 100 if c.gear=="Bow" and c.act!="Volley" else 190 if c.act=="Volley" else min(330,hit if hit==hits[0] else hit-hits[hits.index(hit)-1])
        u=clip(1+dt/max(span,1))
        if u and (look in ('Meteor','Rain','Motes') or c.act=='Falcon'):
            for j in ([-1,0,1] if look=='Rain' else [0]):
                at=aim+vec(6*j+9*(1-u),-10*(1-u),38*(1-u*u))
                streak(at+vec(4,-4,15),at,1.65 if look!='Rain' else .82)
                if look=='Rain':obj('arrow',at,rot(-70,0,12),.74)
                elif c.act=='Falcon':
                    for side in [-1,1]:
                        bar(at,at+vec(side*7,-1,4*sin(u*10)),1.5,hue)
                else:obj('white',at,rot(u*120,35,u*160),4.7 if look=='Meteor' else 2.2,light,0,.8)
        elif u and (c.act in ('Pitch','Draw','Strafe','Recoil','Scatter','Bolt','Orb') or c.id==4002):
            for side in ([-1,0,1] if c.act=='Scatter' or c.id==3028 else [0]):
                at=mix(source,aim+vec(side*8,0,0),u)
                if c.act=='Pitch':at[2]+=7*sin(pi*u)
                streak(mix(source,at,.33),at,1.35)
                if c.gear=='Bow':obj('arrow',at,rot(0,0,side*-14),.82)
                elif c.id==4002:obj('Spear',at-vec(0,12*u,0),rot(-90-20*cos(u*pi),0,0),.73)
                elif c.act=='Scatter' or c.role==3:obj('Daggers',at,rot(-90,0,side*-18),.39)
                else:obj('white',at,rot(u*170,23,u*210),4.2 if c.act in ['Pitch','Orb'] else 2.2,hue,0,.7)
    if look in ('Bolt','Pillar') and c.accent!=1 and -70<=dt<160 and (c.accent==6 or look=='Bolt'):
        start=aim+vec(4,0,32) if c.act in ('Drop','Sky') else source if c.act!='Orbit' else aim+vec(11*sin(ms*.01),11*cos(ms*.01),6)
        last=start
        for j in range(1,10):
            p=mix(start,aim,j/9.)
            if j<9:p+=vec(2.9*sin(j*5+int(ms/42)),0,2.7*cos(j*2+int(ms/42)))
            bar(last,p,.75*clip(1-dt/165),light,.95)
            last=p
    if look in ('Wave','Splash','Breath') or (look=='Flames' and c.act=='Push'):
        if -180<dt<210:
            u=clip((dt+min(hit,180))/(min(hit,180)+210))
            for j in range(56):
                x,y,z,s=sparks[j%36]
                v=clip(1.45*u-.4*s)
                p=mix(base+vec(0,4,9),aim,1-v if c.act=='Pull' else v*1.21)
                p+=vec(x*(4+11*v),y*3,(z-.54)*(14 if c.id not in (4001,4011) else 3))
                cube(p,2.1*s*sin(pi*u),mix(hue,light,z*.8))
    if not active:return
    if look in ('Wall','Ward'):
        for j in range(-3,4):
            h=active*(11.+4.*cos(j*.6)+sin(ms*.008+j))
            p=floor+vec(j*3.1,-7.+j*j*.56,0)
            obj('white',p+vec(0,0,h*.5),rot(z=j*15),[2.7,2.1,h],hue*.48,0,.15)
            cube(p+vec(0,0,h),2.25*active,hue)
    if look in ('Spikes','Pillar') and (look=='Spikes' or c.accent!=6):
        for j in range(7):
            a=2*pi*j/7
            p=floor+vec(6*cos(a),6*sin(a),0)
            h=active*(9+7*abs(cos(a*3+ms*.004)))
            if c.accent==4:
                for l in range(6):
                    v=(ms*.003+l*.167+j*.3)%1
                    cube(p+vec(0,0,v*h*1.7),3.6*(1-v)*active,mix(light,hue,v))
            else:
                for l in range(6):
                    cube(p+vec(cos(a)*l*.42,sin(a)*l*.42,l*h/6),active*(3.8-.44*l),hue*(.42+.11*l),l*.085)
    if look in ('Spiral','Vines','Runes','Flames','Smoke','Motes','Blades') or c.act=='Orbit':
        for j,(x,y,z,s) in enumerate(sparks):
            v=(ms*.0017+j*.072)%1
            a=ms*.005+j*2.4
            r=9+2*sin(a*3+ms*.005)
            h=v*15
            size=1.3*s
            if look=='Vines':a=j*.46+ms*.002;r=5;h=.52*j*active
            if look=='Runes':h=1.+(j%6==0)*v*6;r=11
            if c.id==3040:r=26+sin(a*6+ms*.002)*2
            if look=='Flames':size=2.9*(1.-v);h*=.8
            if look=='Smoke':size=3.6*(1-v);r*=s
            if look=='Blades' and c.act!='Spin':h=1.3;r*=s
            p=floor+vec(r*cos(a),r*sin(a),h)
            cube(p,size*active,mix(hue,light,v)*(.55 if look=='Smoke' else 1.),.12 if look=='Smoke' else .65)
        if look=='Runes':ring(floor,7,active,ms*.002,24)
    if 0<=dt<=490:
        t=dt/490
        if look in ('Quake','Shock','Splash','Burst','Rocks','LowCut') or (c.id<=2 and c.strokes[hits.index(hit),0]==226):
            ring(floor,3+24*(1-(1-t)**2),1.4*(1-t),t)
        for j,(x,y,z,s) in enumerate(sparks):
            v=t/s
            if v>=1:continue
            p=aim+vec(26*x*v,26*y*v,42*z*v-52*v*v)
            p[2]=max(.52,p[2])
            size=(1.-v)*s*(3.1 if look in ('Quake','Rocks') else 1.85)
            cube(p,size,light if j%3==0 else hue)
            if j%4==0 and v<.48:cube(mix(aim,p,.79),size*.62,hue)

def still(stage,num,frame):
    m=Movie(sequence[num-1]);stage.prepare(m.c)
    for i in range(max(0,frame-9),frame+1):data=m.frame(stage,i)
    Image.frombytes('RGBA',(1280,720),data).convert('RGB').save(DATA/f'{num}-{frame}.png')
