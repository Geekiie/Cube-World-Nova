"""Map pose IDs to names from the current Nova build. All times in milliseconds."""
from pathlib import Path
import numpy as np
import re
from types import SimpleNamespace

ROOT=Path(__file__).resolve().parents[3]
DATA=ROOT/'build-nova/reel'
INCLUDE=ROOT/'alpha/include/cube'
skills=(INCLUDE/'SkillTree.h').read_text(encoding='utf8')
tech=re.findall(r'\bTk\w+',skills.split('enum TechniqueIndex {')[1].split('TechniqueTotal')[0])
labels={k:n for k,n in re.findall(r'KindActive,[^\n]*?tid\((\w+)\), L"([^"]+)"',skills)}
arts={int(k):n for k,n in re.findall(r'KindActive,[^\n]*?, (32\d\d), L"([^"]+)"',skills)}
arts.update({112:'Assassinate',113:'Heroic Shout',114:'Rock Fist',115:'Entangle',116:'Arcane Bind',117:'Shadow Bind',
 1:'Greatsword  /  Repeated taps',2:'Greatsword  /  Hold to turn',4001:'Sword Beam',4002:'Thrown Spear',
 4003:'Earth Pillar',4005:'Holy Hammer',4011:'Awakened Wave',4021:'Comet Shot',4022:'Great Orb',4023:'Spirit Art',
 4024:'Concord Circle',4025:'Concord Skyfall',4026:'Concord Cross',4027:'Concord Riposte'})
roles='Warrior Ranger Mage Rogue Runekeeper'.split()
extra={112:3,113:0,114:0,115:1,116:2,117:3}
journey={4001:0,4002:1,4003:2,4005:0,4011:0,4021:1,4022:2,4023:4,4024:2,4025:0,4026:3,4027:3}
action='None Chop LowCut Sweep Rush Stab Bash Guard Stamp Leap Spin Cross Scatter Pitch Draw Volley Strafe Recoil Falcon Bolt Orb Open Clap Lift Drop Pull Push Breath Orbit Seal Sky Flurry Shout'.split()
verbs=['','Overhead strike','Low sweep','Wide sweep','Forward drive','Thrust','Shield strike','Brace','Ground strike','Leaping strike','Spinning cut','Cross cut','Fan release','Overhand throw','Draw and loose','High volley','Sweeping shot','Retreating shot','Falcon call','Rapid release','Orb release','Outward burst','Clap','Rising cast','Sky strike','Inward pull','Wave release','Sustained cast','Circle cast','Seal','Sky call','Alternating strikes','Battle cry']
accents='Steel Stone Shield Arrow Ember Water Spark Rune Shadow Thorn Arcane'.split()
looks='Burst Shock Spikes Pillar Bolt Rain Spiral Wall Breath Meteor Motes Smoke Vines Runes Splash Flames Rocks Ward Blades Stars Slash Trail Wave Quake Bubbles LowCut'.split()
colors=['9fdbff','ffc780','ffda80','8deedc','ff742d','49caff','858aff','4dffd0','b085ff','abed60','d59eff']
def rgb(s):return np.array(list(bytes.fromhex(s)),np.float32)/255
def pretty(k):return re.sub(r'(?<=[a-z])(?=[A-Z])',' ',k.replace('TkUlt','').replace('Tk',''))
def caster(k):
 i=tech.index(k)
 if k.startswith('TkUlt'):
  return sum(i>=tech.index('TkUlt'+s) for s in ['WildHunt','Singularity','Lotus','Sigil'])
 return sum(i>=tech.index('Tk'+s) for s in ['EagleEye','ArcaneSurge','Shadowstep','RuneWard'])
def gear(c):
 if c.id in [1,2,4001,4011,4023,4025]:return 'Greatsword'
 if c.id==4002:return 'Spear'
 if c.id==4005:return 'Greatmace'
 if c.role==0:
  if c.act in ('Bash','Guard') or 'Bulwark' in c.name:return 'Shield'
  if c.id in [113,114]:return 'Gauntlets'
  return 'Greatsword'
 if c.role==1:return 'Bow' if c.act in ('Draw','Volley','Strafe','Recoil') else 'Gloves'
 if c.role==3:return 'Daggers' if c.act in ('Cross','Flurry','Stab','Spin','Leap','Sweep','Bolt','Scatter') else 'Gloves'
 if c.role==4:return 'Sword' if c.act=='Sweep' else 'Rune focus'
 return 'Staff' if c.act in ('Sky','Drop','Bolt','Lift','Chop','Stamp') else 'Bracelets'

clips={}
for row in np.loadtxt(DATA/'catalog.txt',ndmin=2):
 i,L,a,b,hit,period,beats,look,delay,n,r,g,bl,every,then,wait,shape,flags,leap,prep=map(int,row)
 k=tech[i-3000] if 3000<=i<3200 else ''
 if not k and i not in arts:continue
 name=labels.get(k,pretty(k)) if k else arts[i]
 role=caster(k) if k else extra.get(i,journey.get(i,2 if i>=3200 else 0))
 family='Greatsword' if i<=2 else ('Co-op' if i>=4024 else 'Weapon arts') if i>=4000 else roles[role]
 kind='Attack string' if i<=2 else 'Concord' if i>=4024 else 'Weapon art' if i>=4000 else 'Elemental art' if i>=3200 else 'Class art' if i<3000 else 'Ultimate' if k.startswith('TkUlt') else 'Technique'
 c=SimpleNamespace(id=i,key=k,name=name,role=role,family=family,kind=kind,length=L,act=action[a],verb=verbs[a],look=looks[look] if k else '',hit=hit,period=period,beats=beats,delay=delay,count=n,every=every,then=then,wait=wait,shape=shape,flags=flags,leap=leap,prep=prep if i>=4000 else 0,accent=b,color=rgb(colors[b]))
 if k and b in [0,1,2,3,7,8,10]:c.color=.52*c.color+.48*row[10:13]
 if i>=4000:
  c.accent={4001:0,4002:3,4003:1,4005:2,4011:8,4021:3,4022:10,4023:7,4024:10,4025:1,4026:8,4027:0}[i]
  c.color=rgb(colors[c.accent])
 if not c.look:
  c.look={112:'Slash',113:'Shock',114:'Rocks',115:'Vines',116:'Runes',117:'Smoke',3200:'Rocks',3201:'Quake',3202:'Spikes',3204:'Meteor',3205:'Spikes',3220:'Bolt',3221:'Shock',3222:'Pillar',3224:'Spiral',3225:'Bolt',4001:'Wave',4002:'Trail',4003:'Pillar',4005:'Quake',4011:'Wave',4021:'Trail',4022:'Spiral',4023:'Runes',4024:'Runes',4025:'Quake',4026:'Slash',4027:'Slash'}.get(i,'Slash')
 c.gear=gear(c)
 two=int(c.gear in ['Greatsword','Greatmace','Staff','Bow'] and i>2)
 c.data=np.fromfile(DATA/f'{i}-{two}.bin',np.float32).reshape(-1,27)
 if i<=2:
  c.strokes=np.loadtxt(DATA/f'great-{i}.txt',dtype=int,ndmin=2)
  c.hit=int(c.strokes[0,2])
 assert len(c.data) and np.isfinite(c.data).all()
 clips[i]=c
for c in clips.values():
 if c.then:
  d=clips[c.then]
  d.kind='Follow-up';d.parent=getattr(c,'parent',c.name)
  if d.role==0:d.gear=c.gear
  d.name=d.parent+' / '+d.name
  if d.role==0:d.data=np.fromfile(DATA/f'{d.id}-{int(d.gear=="Greatsword")}.bin',np.float32).reshape(-1,27)
order=['Greatsword']+roles+['Weapon arts','Co-op']
def playable(c):
 # Legacy techniques remain reserved in the engine. Show only learned attacks and linked phases.
 if c.kind=='Elemental art':return c.id in arts and (', '+str(c.id)+', L"') in skills
 return not c.key or c.key in labels or c.kind=='Follow-up'
sequence=sorted(filter(playable,clips.values()),key=lambda c:(order.index(c.family),c.id))
for idx,c in enumerate(sequence,1):
 c.num=idx
 short=c.name.split('  /  ')[-1] if c.id<=2 else c.name
 c.file=f'{idx:03} - {c.family} - '+re.sub(r'[<>:"/\\|?*]+','-',short)+(' (elemental)' if c.kind=='Elemental art' else '')+'.mp4'
assert len(sequence)>0 and len(set(c.file for c in sequence))==len(sequence)
if __name__=='__main__':
 for c in sequence:print(c.num,c.id,c.name,c.gear,c.look,c.length)
