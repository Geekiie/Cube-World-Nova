// The road to the gate has its own sky. Its key is the expedition's
// landscape, never the climate of the mainland beneath that part of the map.
namespace high_towers {
namespace land=wollay::realms::country;
namespace route=wollay::realms;
using V=plasma::Vector<3,float>;
using C=plasma::Vector<4,float>;
using Matrix=plasma::Matrix<float>;
constexpr int Top=architecture::CrownTop;
inline float smooth(float x) {x=std::clamp(x,0.f,1.f);return x*x*(3.f-2.f*x);}
inline V rgb(unsigned c) {return {((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f};}
inline V mix(V a,V b,float t) {return a+(b-a)*t;}

struct Palette {unsigned low,high,rim,dusk,shade;};
static Palette palette(int floor) {
    // Scattered daylight, zenith, pale horizon, evening clouds, indirect light.
    static constexpr Palette air[]={
        {0x69bbff,0x2960cd,0xf3e4c8,0xf58e85,0x8794a6}, // rolling pasture
        {0x6ac4e6,0x455ca1,0xffce97,0xee7658,0x9b8b84}, // straw
        {0x93b4d4,0x434e88,0xd9ddd2,0xb687b8,0x7c9195}, // mist
        {0x45cefa,0x225ad5,0xffe3ba,0xff9380,0x8299ae}, // beaches
        {0x77b6e7,0x355c9f,0xe1dfd6,0xe9a88e,0x818fa0}, // fir
        {0x76afda,0x59538e,0xffce8a,0xe47754,0x9a908c},
        {0x93c1fd,0x645bcd,0xffd5d4,0xfc87be,0x998ba3},
        {0x89c7f9,0x2e4f99,0xf4f0fc,0xe89cb3,0x849cbc},
        {0x918ba5,0x3d3a61,0xf1ae86,0xcf6049,0x857b89},
        {0x63bef4,0x2a6abe,0xffe1c4,0xf19e7e,0x879cab},
        {0x75bbf6,0x5540a5,0xe1dcfd,0xd181cb,0x9188af},
        {0xa48cd4,0x433f84,0xead9c4,0xda82be,0x9685a6},
        {0x90b6ec,0x464d93,0xffdbb8,0xf78f98,0x958e9c},
        {0xaba0bc,0x55416e,0xefbc98,0xe47558,0x98838c},
        {0x777ea5,0x292c53,0xc1b4b2,0xcc6b7c,0x72738c},
        {0x6faac9,0x444581,0xf6d0aa,0xe18483,0x889297}
    };
    static_assert(sizeof(air)/sizeof(*air)==land::Ancient+1);
    switch(floor) {
    case 22:return {0x82bcf3,0x293582,0xffdfd3,0xfb949b,0x8090a9};
    case 27:return {0x739bcc,0x363569,0xe3b496,0xd86a5f,0x8a8495};
    case 35:return {0x767b97,0x262e52,0xaac7bf,0xa075ad,0x727d88};
    case 55:return {0x789abc,0x313052,0xefba93,0xde6155,0x827d89};
    case 61:return {0x6cc6fa,0x3946a4,0xffdece,0xf799be,0x8894ac};
    case 65:return {0x7f7697,0x352447,0xe59e8f,0xc54254,0x796d84};
    case 66:return {0x727daa,0x20234a,0xd0c6d0,0xbf628a,0x6a718a};
    case 100:return {0xae9df2,0x433488,0xffdc8e,0xff7366,0x9586b2};
    default:return air[land::profile(floor).cover];
    }
}

static void grade(int floor,float sun,float clouds,float rain,float hour,
                  C &low,C &high,C &rim,C &front,C &back,C &fog,C &ambient,C &tint) {
    // Briarwater uses Nova's unmodified surface atmosphere and weather.
    if(floor==1)return;
    const auto p=palette(floor);
    const float day=smooth((sun-.06f)*1.16f),afterglow=4.f*day*(1.f-day);
    const float storm=std::clamp(.47f*clouds+.26f*rain,0.f,.68f);
    const V sunset=mix(rgb(p.dusk),rgb(0xffc092),hour<12?.28f:.03f);
    const V night=mix(rgb(0x172246),rgb(p.high),.11f);
    const V weather=mix(rgb(0x253353),rgb(0x93a2b8),day);
    V a=mix(night,rgb(p.low),day);
    V b=mix(rgb(0x080e27),rgb(p.high),day);
    V c=mix(mix(rgb(0x273456),sunset,.055f),rgb(p.rim),day);
    a=mix(mix(a,sunset,afterglow*.62f),weather,storm);
    b=mix(mix(b,rgb(0x4a387a),afterglow*.35f),weather*.70f,storm);
    c=mix(mix(c,sunset,afterglow*.87f),weather*1.15f,storm);
    const V key=mix(rgb(0x344879),mix(rgb(0xa7a5a2),sunset*.83f,.38f*afterglow),day);
    const V fill=mix(rgb(0x304468),rgb(p.shade),day);
    auto wash=[](C &out,const V &target,float w) {
        for(int k=0;k<3;++k)out[k]+=(target[k]-out[k])*w;
    };
    // Retain flashes and world-time changes, but even a full bank has
    // distinct foreground shadows, a warm lower sky and a cool ceiling.
    wash(low,a,.93f);wash(high,b,.94f);wash(rim,c,.95f);
    wash(fog,mix(a,c,.68f),.90f);
    wash(ambient,fill*(.91f-.10f*storm),.85f);
    wash(back,fill*(.74f-.13f*storm),.75f);
    wash(front,key*(1.f-.27f*storm),.81f);
    wash(tint,{1.f,1.f,1.f},.80f);
}

struct Landmark {
    int floor=0,x=0,y=0,base=0;
    explicit operator bool() const {return x!=0;}
};
static Landmark locate(GameController &g,int floor) {
    auto &world=g.m_world;
    if(floor) {
        const auto gate=route::Plan(world.m_generationSeed,floor).site(4,2);
        return {floor,gate.x*256+128,gate.y*256+128,land::Grade};
    }
    const int dx=int(g.m_cameraPosition[0])-wollay::WorldMidpoint;
    const int dy=int(g.m_cameraPosition[1])-wollay::WorldMidpoint;
    // Ordinary worlds can host outlying encounters and the Crown at once.
    // The encounter ledger tells us nothing about visibility at world zero.
    if(!world.m_hasMarketWard || !world.m_livingGeography ||
       std::abs(dx)>8700 || std::abs(dy)>8700)return {};
    const auto p=wollay::crownPlan(world.m_generationSeed,true);
    return {0,p.cx,p.cy,wollay::crownGrade(p,p.cx,p.cy)};
}

// The monument is made of the same solid blocks at every distance. Build
// exposed faces from exactly the world generator's integer coordinates and
// materials. Only coplanar runs of one material may be joined. Retain each
// one-block turn of the flutes, windows and stepped shoulders.
constexpr int Radius=architecture::CrownRadius;
constexpr int Across=2*Radius+1;
constexpr int Height=192;
constexpr int Bands=(Top+Height-1)/Height;
using Strips=std::array<std::vector<Vertex>,Bands>;
static_assert(Across<=255 && Height<=255,"terrain vertices use byte coordinates");

static Strips masonry() {
    using I=plasma::Vector<3,int>;
    using M=architecture::Material;
    using Cell=unsigned char;
    Strips output;
    // A one-voxel overlap between courses hides shared internal faces.
    constexpr int stride=Across+2,area=stride*stride;
    const int step[]={1,stride,area};
    std::vector<Cell> cells(area*(Height+2));
    // Keep two bits of skylight occlusion alongside the material.
    // Merge exposed blocks only when the recess on both sides agrees.
    static_assert(unsigned(M::Joint)<64);
    std::vector<Cell> mask(Height*Height);
    static_assert(Height>=Across,"mask includes both planar axes");
    std::array<int,Across*Across> cap{};
    for(int y=0;y<Across;++y)for(int x=0;x<Across;++x)
        cap[x+y*Across]=architecture::spindle::ceiling((std::max)(std::abs(x-Radius),std::abs(y-Radius)));
    for(int slab=0;slab<Bands;++slab) {
        const int base=slab*Height;
        const int size[]={Across,Across,(std::min)(Height,Top-base)};
        std::fill(cells.begin(),cells.end(),Cell(0));
        for(int z=0;z<=size[2]+1;++z)for(int y=0;y<Across;++y) {
            int n=z*area+(y+1)*stride+1;
            for(int x=0;x<Across;++x)if(base+z<=cap[x+y*Across])
                cells[n+x]=Cell(architecture::crownVoxel(x-Radius,y-Radius,base+z));
        }
        auto &vertices=output[slab];
        for(int axis=0;axis<3;++axis)for(int side:{-1,1}) {
            const int u=(axis+1)%3,v=(axis+2)%3;
            I normal(0,0,0);normal[axis]=side;
            const int width=size[u],height=size[v];
            for(int plane=0;plane<size[axis];++plane) {
                const int start=area+stride+1+plane*step[axis];
                bool any=false;
                for(int j=0;j<height;++j) {
                    int n=start+j*step[v];
                    for(int i=0;i<width;++i,n+=step[u]) {
                        const int outside=n+side*step[axis];
                        Cell face=0;
                        if(cells[n] && !cells[outside]) {
                            const int shade=int(cells[outside-step[u]]!=0)+int(cells[outside+step[u]]!=0)
                                           +int(cells[outside-step[v]]!=0)+int(cells[outside+step[v]]!=0);
                            face=Cell(cells[n]|((std::min)(3,shade)<<6));
                            any=true;
                        }
                        mask[j*width+i]=face;
                    }
                }
                if(!any)continue;
                for(int j=0;j<height;++j)for(int i=0;i<width;) {
                    const int a=j*width+i;
                    const Cell m=mask[a];
                    if(!m){++i;continue;}
                    int w=1,h=1;
                    while(i+w<width && mask[a+w]==m)++w;
                    while(j+h<height) {
                        int dx=0;
                        while(dx<w && mask[a+h*width+dx]==m)++dx;
                        if(dx<w)break;
                        ++h;
                    }
                    for(int y=1;y<h;++y)std::fill_n(mask.data()+a+y*width,w,Cell(0));
                    const unsigned col=architecture::rgb(M(m&63));
                    const float light=(axis==2?(side>0?1.f:.65f):.94f)-.115f*(m>>6);
                    const C paint(((col>>16)&255)/255.f,((col>>8)&255)/255.f,(col&255)/255.f,light);
                    I p;p[axis]=plane+(side>0);p[u]=i;p[v]=j;
                    I b=p,c=p,d=p;b[u]+=w;c[u]+=w;c[v]+=h;d[v]+=h;
                    if(side<0)std::swap(b,d);
                    for(const auto &q:{p,b,c,p,c,d})vertices.emplace_back(q,normal,paint);
                    i+=w;
                }
            }
        }
    }
    return output;
}

static void draw(GameController &g,const Landmark &s,float sight,float farClip,const C &tint) {
    // Only CPU memory on the worker. The graphics device and all resident
    // buffers stay on the render thread, in the terrain cache for this world.
    static const auto work=std::async(std::launch::async,[]{return masonry();}).share();
    if(work.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
    const auto &eye=g.m_cameraPosition;
    const V delta(float(Fixed(s.x)-eye[0])+.5f,float(Fixed(s.y)-eye[1])+.5f,float(s.base+1)-float(eye[2]));
    const float dist=std::hypot(delta[0],delta[1]);
    const float reach=(std::max)(124.f,sight);
    const float opacity=smooth((dist/reach-.78f)/.19f)*(s.floor?1.f:smooth((8700.f-dist)/2800.f));
    if(opacity<.002f)return; // Native terrain already draws the whole tower.
    // A far tower maintains a minimum angular size. Uniform scale preserves
    // square blocks. Bring its depth inside the terrain fog along the same
    // camera rays so fully transparent hills cannot cut off its silhouette.
    const float apparent=(std::max)(1.f,dist/1200.f);
    const float height=Top*apparent,radius=125.f*apparent;
    const float extent=std::hypot(dist+radius,(std::max)(std::abs(delta[2]),std::abs(delta[2]+height)));
    const float compress=(std::min)({.97f,(farClip-32.f)/extent,.974f*reach/dist});
    const float scale=compress*apparent;
    const V camera(float(eye[0]+g.m_drawOriginX),float(eye[1]+g.m_drawOriginY),float(eye[2]));
    V root=camera+delta*compress;
    // Above the treetops the projected street can otherwise float well
    // above the horizon. Preserve its grade when compressing distance.
    // Bury the far end in the valleys beyond the last visible ridgeline.
    const float beyond=smooth((dist/reach-1.f)*.8f);
    const float drop=(std::max)(0.f,-delta[2])*(1.f-compress)+.10f*dist*compress;
    root[2]-=beyond*(std::min)(.40f*dist*compress,drop);
    bool visible[Bands]{};
    country_view::Mesh *mesh[Bands]{};
    int count=0;
    for(int i=0;i<Bands;++i) {
        visible[i]=true;
        for(int k=0;k<5;++k) {
            const auto &f=g.m_frustum[k];
            const float z=root[2]+(i+(f[2]>0.f))*Height*scale;
            if(f[0]*root[0]+f[1]*root[1]+f[2]*z+f[3]<-125.f*scale) {
                visible[i]=false;break;
            }
        }
        if(!visible[i])continue;
        // Negative X is outside the unsigned 16-bit zone address space.
        auto &entry=g.m_countryView.tiles[{-1,i}];
        entry.appeared=GetTickCount64();
        if(!entry.cover.buffer && !country_horizon::upload(g.m_device,entry.cover,work.get()[i]))return;
        mesh[i]=&entry.cover;
        ++count;
    }
    if(!count)return;
    auto *device=g.m_device;
    DWORD cull,write,zwrite,depth;
    device->GetRenderState(D3DRS_CULLMODE,&cull);
    device->GetRenderState(D3DRS_COLORWRITEENABLE,&write);
    device->GetRenderState(D3DRS_ZWRITEENABLE,&zwrite);
    device->GetRenderState(D3DRS_ZFUNC,&depth);
    device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
    device->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
    device->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESSEQUAL);
    country_horizon::clearLocalLights(g);
    g.m_shader->setMaterialColor(tint);
    g.m_shader->setAlpha(opacity);
    const float air=1.f-.27f*beyond;
    g.m_shader->setFogScale(compress*(dist*1.64f+height*.66f)*air);
    auto render=[&] {
        for(int i=0;i<Bands;++i)if(mesh[i]) {
            Matrix model;model.identity();
            model.translate(root[0]-(Radius+.5f)*scale,root[1]-(Radius+.5f)*scale,root[2]+i*Height*scale);
            model.scale(scale,scale,scale);
            g.m_shader->setMatrices(model,g.m_viewMatrix,g.m_projectionMatrix);
            device->SetStreamSource(0,mesh[i]->buffer.get(),0,sizeof(Vertex));
            // D3D9 hardware with the smaller primitive-count cap.
            for(UINT start=0;start<mesh[i]->count;start+=60000*3) {
                device->DrawPrimitive(D3DPT_TRIANGLELIST,start,(std::min)(60000u,(mesh[i]->count-start)/3));
                ::cube::nova_perf::countDraw();
            }
        }
    };
    if(opacity<.999f) {
        device->SetRenderState(D3DRS_COLORWRITEENABLE,0);
        render();
        device->SetRenderState(D3DRS_COLORWRITEENABLE,write);
        device->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
        device->SetRenderState(D3DRS_ZFUNC,D3DCMP_EQUAL);
    }
    render();
    device->SetRenderState(D3DRS_CULLMODE,cull);
    device->SetRenderState(D3DRS_ZWRITEENABLE,zwrite);
    device->SetRenderState(D3DRS_ZFUNC,depth);
    g.m_shader->setAlpha(1.f);
    g.m_shader->setFogScale(sight);
}
}
