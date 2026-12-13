"""Offscreen 3-D voxel turntable, with two views of a shared animation."""
from catalog import *
import sys, math, sqlite3, json, os
sys.path[:0]=[str(DATA.parent/'video-libs'),str(ROOT/'nova/tools')]
from restore_vanilla_models import unscramble
from PIL import Image, ImageFont, ImageDraw
import moderngl as gl
from functools import lru_cache

def model_database():
    # Use the player's own copy. Never create an empty DB when the path is wrong.
    play = os.environ.get("NOVA_PLAY")
    folders = [Path(play)] if play else [p / "Play Nova" for p in (ROOT, *ROOT.parents)]
    for folder in folders:
        source = folder / "data1.db"
        if source.is_file():
            return sqlite3.connect(source.resolve().as_uri() + "?mode=ro", uri=True)
    raise FileNotFoundError("Set NOVA_PLAY to the installed Play Nova folder containing data1.db")

db=model_database()
scramble=json.loads((ROOT/'nova/vanilla-models/index.json').read_text())['scramble']
def model(key):
    d=unscramble(db.execute("select value from blobs where key=?",(key+".cub",)).fetchone()[0],scramble)
    return np.frombuffer(d[12:],np.uint8).reshape(*np.frombuffer(d[:12],'<i4')[::-1],3).transpose(2,1,0,3).copy()

I=np.eye(3,dtype='f')
def vec(*args):return np.array(args,'f')
def rot(x=0,y=0,z=0):
    a,b,c=map(math.radians,(x,y,z))
    u,v=math.cos(a),math.sin(a);s,t=math.cos(b),math.sin(b);m,n=math.cos(c),math.sin(c)
    return np.array(((m*s,m*t*v-n*u,m*t*u+n*v),(n*s,n*t*v+m*u,n*t*u-m*v),(-t,s*v,s*u)),'f')
def replace(v,src,dst):v[(v==src).all(3)]=dst
def mesh(v,origin=None):
    if origin is None:origin=np.array(v.shape[:3])*.5
    solid=v.any(3)
    faces=[]
    for ax in range(3):
        for sign in (-1,1):
            neigh=np.roll(solid,-sign,axis=ax)
            sl=[slice(None)]*3;sl[ax]=-1 if sign>0 else 0
            neigh[tuple(sl)]=False
            pts=np.argwhere(solid&~neigh)
            n=I[ax]*sign
            a,b=I[(ax+1)%3],I[(ax+2)%3]*sign
            corners=np.array([-a-b,a-b,a+b,-a-b,a+b,-a+b])*.5
            pos=pts[:,None,:]+.5+n*.5+corners-origin
            co=v[tuple(pts.T)]/255.
            co*=1.+.029*np.sin(pts@np.array([32,79,5]))[:,None]
            faces.append(np.column_stack((pos.reshape(-1,3),np.tile(n,(len(pts)*6,1)),np.repeat(co,6,axis=0))))
    return np.vstack(faces).astype('f')

VERT="""#version 330
in vec3 pt, norm, col;
uniform mat3 camera;
uniform vec3 centre;
uniform vec2 scale;
uniform vec3 offset;
uniform mat3 orient;
uniform float flash;
uniform vec3 tint;
uniform float glow;
#ifdef FX
in vec4 particle;
in vec4 color;
#endif
out vec3 vColor,world;
out float light;
void main(){
#ifdef FX
    world=pt*particle.w+particle.xyz;
    vColor=color.rgb*(.81+.23*norm.z+.12*norm.x);
    light=color.w;
#else
    world=orient*pt+offset;
    vec3 n=normalize(orient*norm);
    float key=max(dot(n,normalize(vec3(-.42,.63,.82))),0.);
    float rim=max(dot(n,normalize(vec3(.83,-.44,.46))),0.);
    vColor=col*tint*(.765+.34*key+.17*rim+.11*n.z)+vec3(.026,.032,.056)*rim;
    vColor=mix(vColor,vec3(1.,.94,.72),flash);
    light=max(glow,flash);
#endif
    vec3 cam=camera*(world-centre);
    gl_Position=vec4(cam.xy*scale,-cam.z*.009,1.);
}"""
FRAG="""#version 330
in vec3 vColor,world;
in float light;
out vec4 frag;
uniform bool floorTile;
uniform vec3 hero,target;
uniform vec4 lamp;
uniform vec3 hue;
void main(){
    vec3 c=vColor;
    vec3 diff=world-lamp.xyz;
    float local=lamp.w/(1.+.011*dot(diff,diff));
    if(floorTile) {
        vec2 a=world.xy-hero.xy,b=world.xy-target.xy;
        c*=1.-.56*exp(-.022*dot(a,a))-.63*exp(-.027*dot(b,b));
        c*=.69+.31*exp(-.0006*dot(world.xy,world.xy));
        c+=hue*.27*local;
    } else c+=hue*.17*local;
    frag=vec4(c,light);
}"""
QUAD="""#version 330
out vec2 uv;
void main(){uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(uv*2.-1.,0.,1.);}"""
COMPOSE="""#version 330
in vec2 uv;
out vec4 frag;
uniform sampler2D ui,stage,label,clockSheet;
uniform float progress;
uniform int digits[6];
float rounded(vec2 p,vec2 centre,vec2 radius,float r) {
    vec2 a=abs(p-centre)-radius+r;
    return clamp(.5-length(max(a,0.))-min(max(a.x,a.y),0.)+r,0.,1.);
}
void main(){
    vec2 p=uv*vec2(1280,720);
    vec3 c=texture(ui,uv).rgb;
    int i=int(p.x>=640.);
    vec2 rel=p-vec2(34.+616.*float(i),134.);
    vec2 v=rel/vec2(596,514);
    if(all(greaterThanEqual(v,vec2(0)))&&all(lessThanEqual(v,vec2(1)))) {
        vec2 t=vec2((v.x+float(i))*.5,v.y);
        vec4 m=textureLod(stage,t,1.);
        vec3 color=m.rgb;
        float bloom=0.;
        for(int j=2;j<7;++j)bloom+=textureLod(stage,t,float(j)).a*.35;
        color+=bloom*mix(vec3(.85,.78,.67),max(m.rgb,vec3(.1)),.48);
        color*=1.-.48*dot(v-.5,v-.5);
        c=mix(c,color,rounded(rel,vec2(298,257),vec2(296.5,255.5),13.));
    }
    if(p.y>=658.&&p.y<706.&&p.x<786.)c=texture(label,vec2(p.x/786.,(p.y-658.)/48.)).rgb;
    if(p.y>=665.&&p.y<697.&&p.x>=790.&&p.x<938.) {
        float x=p.x-790.;
        int k=int(x/11.);
        int id=k==0?digits[0]:k==1||k==9?10:k==2?digits[1]:k==3?digits[2]:
            k==4||k==12?11:k==6?12:k==8?digits[3]:k==10?digits[4]:k==11?digits[5]:13;
        c=texture(clockSheet,vec2((float(id)*11.+mod(x,11.))/154.,(p.y-665.)/32.)).rgb;
    }
    float l=294.*progress;
    c=mix(c,vec3(1.,.56+.21*progress,.17),rounded(p,vec2(951.+l*.5,681),vec2(max(l*.5,6.),6.),6.));
    frag=vec4(c,1.);
}"""

BG='#101017';AMBER='#ffc36a';WHITE='#f3f3f8'
@lru_cache(None)
def font(size,face='consolab'):return ImageFont.truetype('C:/Windows/Fonts/'+face+'.ttf',size)
def line(d,xy,s,size,color=WHITE,f='consolab',limit=1230):
    while size>12 and font(size,f).getlength(s)>limit:size-=1
    d.text(xy,s,font=font(size,f),fill=color,anchor='lm')
def layout(c):
    im=Image.new('RGB',(1280,720),BG);d=ImageDraw.Draw(im)
    line(d,(34,28),f'NOVA  /  {c.num:03} OF {getattr(c,"series",len(sequence))}     ·     {c.family.upper()}    /    {c.kind.upper()}     ·     60 FPS',17,'#ffcc74')
    title=c.name.replace('  /  ','   —   ').replace(' / ','   —   ')
    if c.id<3:title+=f'   ·   {len(c.strokes)} strikes at normal speed'
    elif c.kind!='Follow-up':title+='   —   '+c.verb
    line(d,(33,65),title,31,WHITE,'bahnschrift',1204)
    line(d,(37,120),'Hero 3/4   ·   Practice arena',18,AMBER,'bahnschrift')
    line(d,(653,120),c.gear+'   ·   Reverse angle',18,AMBER,'bahnschrift')
    for x in (34,650):d.rounded_rectangle((x,134,x+595,647),14,fill='#30303b')
    d.rounded_rectangle((951,675,1245,687),6,fill='#252532')
    return im
def footer(s):
    im=Image.new('RGB',(786,48),BG);d=ImageDraw.Draw(im)
    line(d,(34,24),s.upper(),17,AMBER if 'REPLAY' in s or 'CHARGE' in s else WHITE,limit=741)
    return im
def digits():
    im=Image.new('RGB',(154,32),BG);d=ImageDraw.Draw(im)
    for i,c in enumerate('0123456789.s/ '):line(d,(i*11,16),c,16,'#a1a1b0','consola')
    return im

class Studio:
    def __init__(self):
        ctx=self.ctx=gl.create_standalone_context()
        self.meshes={}; self.cached={}
        self.main=ctx.program(vertex_shader=VERT,fragment_shader=FRAG)
        self.fx=ctx.program(vertex_shader=VERT.replace('#version 330','#version 330\n#define FX'),fragment_shader=FRAG)
        self.post=ctx.program(vertex_shader=QUAD,fragment_shader=COMPOSE)
        self.quad=ctx.vertex_array(self.post,[])
        self.stage=ctx.texture((2384,1028),4)
        self.scene=ctx.framebuffer([self.stage],ctx.depth_renderbuffer(self.stage.size))
        self.out=ctx.framebuffer([ctx.texture((1280,720),4)])
        self.digits=self.texture(digits())
        self.labels={}
        for i,n in enumerate(['ui','stage','label','clockSheet']):self.post[n]=i
        cube=mesh(np.full((1,1,1,3),255,np.uint8))
        self.vbo=ctx.buffer(cube.tobytes())
        self.instances=ctx.buffer(reserve=4096*32,dynamic=True)
        self.particles=ctx.vertex_array(self.fx,[(self.vbo,'3f 3f 12x','pt','norm'),(self.instances,'4f 4f /i','particle','color')])
        self.load()
    def texture(self,im):
        t=self.ctx.texture(im.size,3,im.tobytes(),alignment=1)
        t.filter=(gl.NEAREST,gl.NEAREST)
        return t
    def add(self,name,v,o=None):
        buf=self.ctx.buffer(mesh(v,o).tobytes())
        self.meshes[name]=self.ctx.vertex_array(self.main,[(buf,'3f 3f 3f','pt','norm','col')])
    def load(self):
        tile=np.zeros((14,14,1,3),np.uint8)
        for x,y in np.ndindex(14,14):tile[x,y,0]=np.array([39,39,51])+6*((x+y)%2)
        self.add('floor',tile,[7,7,1])
        for j in range(5):
            head=model(['human-hair-m01','human-hair-m04','human-hair-m03','human-hair-m05','human-hair-m02'][j])
            replace(head,[255,0,0],[255,195,147])
            replace(head,[255,255,255],[(105,67,47),(145,78,44),(194,198,227),(62,51,83),(119,76,42)][j])
            replace(head,[0,0,255],[43,67,104]);replace(head,[0,255,0],[77,204,212])
            self.add('head'+str(j),head,[9,8,7.5])
            body=model(['iron-chest2','linen-chest2','silk-chest3','body4','satin-chest3'][j])
            replace(body,[76,124,130],[63,56,78]);replace(body,[133,242,0],[173,107,46])
            self.add('body'+str(j),body)
        self.add('hand',model('hand2'))
        self.add('foot',model('boot'))
        for n,k,h in [('Greatsword','iron-greatsword',5),('Greatmace','iron-greatmace3',6),('Sword','iron-sword1',4),
                     ('Daggers','iron-dagger1',3.5),('Bow','wood-bow3',16.5),('Staff','wood-staff-new2',10),
                     ('shield','iron-shield02',5.5),('arrow','arrow',1.5)]:
            v=model(k)
            replace(v,[255,0,0],[99,201,255])
            self.add(n,v,[v.shape[0]*.5,v.shape[1]*.5,h])
        spear=np.zeros((3,5,34,3),np.uint8);spear[1,2,:]=[150,94,53];spear[:,1:4,23:25]=[247,172,73]
        spear[1,1:4,25:31]=[166,202,232];spear[1,2,26:]=[225,244,255]
        self.add('Spear',spear,[1.5,2.5,11])
        dummy=np.zeros((14,8,22,3),np.uint8)
        dummy[6:8,3:5,:16]=[126,81,44]
        dummy[2:12,3:5,11:13]=[165,106,56]
        dummy[3:11,1:7,6:15]=[190,140,69]
        dummy[4:10,1:7,16:22]=[225,179,93]
        dummy[3:11,1:7,10:12]=[164,56,38]
        dummy[4:10,1:7,19]=[68,53,56]
        dummy[5,6,18]=dummy[8,6,18]=[54,40,33]
        dummy[5:9,6,16]=[137,83,32]
        for x,y,z in np.ndindex(dummy.shape[:3]):
            if dummy[x,y,z,0]>175:
                if x in (3,10) and y in (1,6):dummy[x,y,z]=0
                else:dummy[x,y,z]=(dummy[x,y,z].astype(int)+int(16*math.sin(x*61+y*7+z*.73))).clip(0,255)
        for x in [4,9]:dummy[x,:,6:15]=(dummy[x,:,6:15]*.78).astype('uint8')
        self.add('dummy',dummy,[7,4,0])
        self.add('white',np.full((1,1,1,3),255,np.uint8))
    def prepare(self,c):
        self.great=c.id in (1,2)
        if hasattr(self,'ui'):self.ui.release()
        self.ui=self.texture(layout(c))
        for label in self.labels.values():label.release()
        self.labels.clear()
    def render(self,objs,particles,hero,target,lamp,hue,label,time,total,wide):
        ctx=self.ctx;pr=self.main
        self.scene.use();ctx.enable(gl.DEPTH_TEST)
        self.scene.clear(.115,.115,.15,0.,depth=1.)
        if particles:self.instances.write(np.asarray(particles,'f').tobytes())
        for pan in range(2):
            ctx.viewport=(1192*pan,0,1192,1028)
            az,elev,span=(-.50,.291,90.) if pan==0 else (.79,.32,68.)
            # Leave clearance for the point behind the body during the wheel.
            shift=5. if self.great and pan else 0.
            if shift:span=74.
            span*=wide
            a=math.sin(az);b=math.cos(az);s=math.sin(elev);t=math.cos(elev)
            # The framebuffer's first row is the top of the movie.
            mat=vec([a,-b,0],[-b*s,-a*s,-t],[-b*t,-a*t,s])
            for program in (pr,self.fx):
                program['camera'].write(mat.T.copy().tobytes())
                program['centre']=(a*shift,-3.5*pan-b*shift,13.7+1.1*pan)
                program['scale']=(2./span,2.*596/(514*span))
                program['lamp']=lamp
                program['hero']=tuple(hero);program['target']=tuple(target);program['hue']=tuple(hue)
                program['floorTile']=False
            for name,pos,r,tint,flash,emission in objs:
                pr['orient'].write(r.T.astype('f').tobytes())
                pr['offset']=tuple(pos)
                pr['flash']=flash;pr['glow']=emission
                pr['tint']=tuple(tint);pr['floorTile']=name=='floor'
                self.meshes[name].render()
            if particles:self.particles.render(instances=len(particles))
        self.stage.build_mipmaps(max_level=6)
        self.out.use();ctx.disable(gl.DEPTH_TEST)
        if label not in self.labels:self.labels[label]=self.texture(footer(label))
        for i,tex in enumerate([self.ui,self.stage,self.labels[label],self.digits]):tex.use(i)
        self.post['progress']=time/total
        self.post['digits']=tuple(map(int,f'{int(time*100):03}{int(total*100):03}'))
        self.quad.render(vertices=3)
        return self.out.read(components=4)
