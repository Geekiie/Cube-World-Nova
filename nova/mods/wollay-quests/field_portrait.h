// A pencil study uses the same head, hair and relative model origins as the
// Alpha portrait. Headless animals and plants sit for their body study instead.
std::string fieldPortrait(cube::World &world,const cube::Creature::Appearance &look,bool close,
                          const cube::Creature::EntityData *sitter=nullptr) {
    using namespace cube;
    Sprite *face=world.m_spriteManager.sprite(look.headModel);
    if(face && !face->m_voxels)face=nullptr;
    Sprite *hair=face?world.m_spriteManager.sprite(look.hairModel):nullptr;
    if(!face) face=world.m_spriteManager.sprite(look.chestModel);
    if(!face) return {};
    struct Layer {Sprite *model;bool tint;float scale;plasma::Vector<3,float> center;};
    const auto origin=plasma::Vector<3,float>(0,0,0);
    std::vector<Layer> layers{{face,false,1.f,origin},{hair,true,1.f,origin}};
    if(sitter) {
        // Use the sitter's actual garment and its position relative to the head.
        // The page keeps this sitting after they change clothes or leave town.
        auto *coat=world.m_spriteManager.itemSprite(&sitter->equipment.chest);
        if(!coat)coat=world.m_spriteManager.sprite(look.chestModel);
        const float headScale=(std::max)(.01f,look.headScale);
        const auto center=(look.chestPosition-look.headPosition)*(1.f/headScale);
        layers.push_back({coat,false,look.chestScale/headScale,center});
        if(sitter->equipment.shoulder.category) {
            auto *shoulder=world.m_spriteManager.itemSprite(&sitter->equipment.shoulder);
            layers.push_back({shoulder,false,(look.chestScale+.1f)/headScale,center});
        }
        for(int side=-1;side<=1;side+=2) {
            const auto &held=side<0?sitter->equipment.weaponLeft:sitter->equipment.weaponRight;
            if(held.category!=ItemCategoryWeapon || held.id!=WeaponShield)continue;
            auto *shield=world.m_spriteManager.itemSprite(&held);
            if(!shield)continue;
            const float scale=look.weaponScale/headScale;
            // Ink the shield at the same resting wrist as the native grasp.
            const auto wrist=plasma::Vector<3,float>(side*look.handsPosition[0],look.handsPosition[1]+2.1f,
                                                     look.handsPosition[2]-4.1f);
            auto grip=(wrist-look.headPosition)*(1.f/headScale);
            grip[1]+=scale*(3.f+shield->sizeY()*.5f);
            layers.push_back({shield,false,scale,grip});
        }
    }
    // A small three-quarter view, looking down at the crown of the head.
    // Nearer voxels win across both the face and its hair or helmet.
    struct Mark {float x,y,depth;char wash;};
    std::vector<Mark> marks;
    float left=1e6f,right=-1e6f,top=1e6f,bottom=-1e6f;
    for(auto layer:layers) {
        auto *model=layer.model;
        if(!model || !model->m_voxels) continue;
        const auto &s=model->m_size;
        if(s[0]<1 || s[1]<1 || s[2]<1 || s[0]>128 || s[1]>128 || s[2]>128) continue;
        auto visibleVoxel=[&](int at) {
            return !model->isEmpty(&model->m_voxels[at],model->m_showMarkers);
        };
        for(int z=0;z<s[2];++z) for(int y=0;y<s[1];++y) for(int x=0;x<s[0];++x) {
            const int at=(z*s[1]+y)*s[0]+x;
            if(!visibleVoxel(at)) continue;
            // The sitter is seen from above and from positive X and Y.
            if(x+1<s[0] && y+1<s[1] && z+1<s[2] && visibleVoxel(at+1) &&
               visibleVoxel(at+s[0]) && visibleVoxel(at+s[0]*s[1])) continue;
            const auto &c=model->m_voxels[at];
            const int r=c[0],g=c[1],b=c[2];
            const float ax=(x-(s[0]-1)*.5f)*layer.scale+layer.center[0];
            const float ay=(y-(s[1]-1)*.5f)*layer.scale+layer.center[1];
            const float az=(z-(s[2]-1)*.5f)*layer.scale+layer.center[2];
            const float forward=.342f*ax+.940f*ay;
            // For a face study, sit at eye level. A distant study keeps the view from above.
            const float tilt=sitter && close?.23f:.50f,up=sitter && close?.973f:.866f;
            const float u=.94f*ax-.342f*ay,v=tilt*forward-up*az;
            const float depth=up*forward+tilt*az;
            const int red=layer.tint?r*look.hairColor[0]/255:r;
            const int green=layer.tint?g*look.hairColor[1]/255:g;
            const int blue=layer.tint?b*look.hairColor[2]/255:b;
            char wash='6';
            if(red+2*green+blue<235) wash='#';
            else if(blue>red+18 && blue>green-12) wash='4';
            else if(green>red+10 && green>blue+8) wash='3';
            else if(red>green+34 && green<blue+34) wash='2';
            else if(red>blue+28 && green>blue+14) wash='1';
            else if(red+green+blue>520) wash='5';
            else if(red>green+9 && green>=blue) wash='7';
            marks.push_back({u,v,depth,wash});
            left=(std::min)(left,u);right=(std::max)(right,u);
            top=(std::min)(top,v);bottom=(std::max)(bottom,v);
        }
    }
    if(marks.empty()) return {};
    constexpr int Width=29,Height=20;
    const float step=(std::max)(.83f,(std::max)((right-left+1)/(close?Width:11),(bottom-top+1)/(close?Height:8)));
    const int cols=(std::min)(Width,1+int((right-left)/step));
    const int rows=(std::min)(Height,1+int((bottom-top)/step));
    std::array<float,Width*Height> depths;depths.fill(-1e6f);
    std::array<char,Width*Height> ink;ink.fill(' ');
    for(const auto &m:marks) {
        const int col=(std::min)(cols-1,int((m.x-left)/step)),row=(std::min)(rows-1,int((m.y-top)/step));
        const int at=row*Width+col;
        if(m.depth>=depths[at]) {depths[at]=m.depth;ink[at]=m.wash;}
    }
    std::string page;
    for(int y=0;y<rows;++y) {
        if(y) page.push_back('/');
        std::string line;
        for(int x=0;x<cols;++x) {
            const int at=y*Width+x;
            char pigment=ink[at];
            if(pigment!=' ') {
                const bool edge=x==0 || y==0 || x+1==cols || y+1==rows || ink[at-1]==' ' ||
                    ink[at+1]==' ' || ink[at-Width]==' ' || ink[at+Width]==' ';
                if(edge) pigment='#';
                else if(!close) pigment='.';
            }
            line.push_back(pigment);
        }
        const auto last=line.find_last_not_of(' ');
        if(last!=std::string::npos) page+=line.substr(0,last+1);
    }
    return page;
}
