#pragma once
// Wear the crown on the skull, independently of a character's haircut.
// Only the hair sprite is clipped. Faces, ears, fins and other features of
// the head itself keep their original colors and shape.
#include <cmath>
#include <memory>
#include <tuple>
#include <vector>
#include <map>
#include <utility>
#include <algorithm>
#include "cube/RaceIds.h"
#include "cube/NovaFolk.h"
#include "cube/Sprite.h"
#include "cube/WollayGoods.h"
#include "plasma/Matrix.h"

namespace cube { namespace wollay {

// Mirrors FIT in tools/fitted_hats.py: canvas, inner box [x0,x1) x [y0,y1), seat z, interior top z.
struct HatFit { int w, d, h, x0, x1, y0, y1, seat, top; };
inline const HatFit &hatFit(int style)
{
    static const HatFit fits[] = {
        {18, 18, 7, 3, 15, 3, 15, 0, 6},  // WayfarerHat (trail-hat.cub)
        {14, 18, 4, 1, 13, 5, 17, 0, 3},  // RiverBandanna
        {14, 6, 4, 0, 14, 0, 6, 0, 4},    // BrassSpectacles
        {14, 14, 4, 1, 13, 1, 13, 0, 2},  // FlowerCrown
        {24, 14, 12, 6, 18, 1, 13, 0, 1}, // StagAntlers
        {14, 14, 6, 1, 13, 1, 13, 0, 2},  // KingCrown (tools/royal_attire.py)
        {14, 14, 6, 1, 13, 1, 13, 0, 1},  // QueenCrown
    };
    return fits[std::max(0, std::min(style, (int)LastHat))];
}

// Brow line (first layer under the hat) and lowest eye layer, in Alpha's head canvases.
inline int hatBrow(int race, int skullBottom, int skullTop)
{
    switch (race) {
    case RaceHumanMale: case RaceHumanFemale: case RaceElfMale: case RaceElfFemale: return 8;
    case RaceDwarfMale: case RaceDwarfFemale: return 11;
    case RaceOrcMale: case RaceOrcFemale: case RaceUndeadMale: case RaceUndeadFemale: return 8;
    case RaceGoblinMale: case RaceGoblinFemale: return 11;
    case RaceLizardmanMale: case RaceLizardmanFemale: return 10;
    case RaceFrogmanMale: case RaceFrogmanFemale: return 4;
    default: return folk::hatBrow(race, skullBottom, skullBottom + (skullTop - skullBottom) * 2 / 3);
    }
}
inline int hatEye(int race, int skullBottom, int skullTop)
{
    switch (race) {
    case RaceHumanMale: case RaceHumanFemale: case RaceElfMale: case RaceElfFemale: return 4;
    case RaceDwarfMale: case RaceDwarfFemale: return 8;
    case RaceOrcMale: case RaceOrcFemale: return 6;
    case RaceUndeadMale: case RaceUndeadFemale: return 5;
    case RaceGoblinMale: case RaceGoblinFemale: case RaceLizardmanMale: case RaceLizardmanFemale: return 8;
    case RaceFrogmanMale: case RaceFrogmanFemale: return 1;
    // Patch 716: the Sylph and the five folk have heads of their own; the pack's table gives their eye line.
    default: return folk::hatEye(race, skullBottom, skullBottom + (skullTop - skullBottom) * 2 / 5);
    }
}

// Close the pinched seam and round off the brim on the shipped Wayfarer.
// Do this once on the shared model so bags, shop displays and worn hats
// all agree. Leave other canvases and replacement models alone.
inline void finishWayfarer(Sprite *model)
{
    if (!model || !model->m_voxels || model->sizeX()!=18 || model->sizeY()!=18 || model->sizeZ()!=7) return;
    for (int y=5; y<13; ++y)
        for (int x=8; x<=9; ++x)
            if (!model->isEmpty(&model->voxel(x,y,6),true) ||
                model->isEmpty(&model->voxel(x,y,5),true) ||
                model->isEmpty(&model->voxel(x==8?7:10,y,6),true)) return;
    for (int y=5; y<13; ++y)
        for (int x=8; x<=9; ++x)
            model->voxel(x,y,6)=model->voxel(x==8?7:10,y,6);
    for (int x=1; x<=16; ++x)
        for (int y=1; y<=17; ++y)
            if (std::min(x-1,16-x)+std::min(y-1,17-y)<3)
                model->voxel(x,y,0)={0,0,0};
    model->updateMesh();
}

// Each row holds the cross-section of the skull at that height. Narrow
// protrusions (ears, antlers, whiskers) must not set the band diameter
// or lift the crown. Keep the eye columns separately for spectacles.
struct HeadProfile {
    enum { Layers=48 };
    int bottom=Layers, top=0;
    struct Row {int x0=0,x1=0,y0=0,y1=0,front=0;} row[Layers];
};
inline HeadProfile measureHead(Sprite &head)
{
    HeadProfile p;
    const int w=head.sizeX(), d=head.sizeY();
    if (!head.m_voxels || w<1 || d<1) return p;
    std::vector<int> columns(w+d);
    for (int z=0; z<std::min<int>(HeadProfile::Layers,head.sizeZ()); ++z) {
        auto &r=p.row[z];
        std::fill(columns.begin(),columns.end(),0);
        int count=0;
        for (int y=0; y<d; ++y)
            for (int x=0; x<w; ++x) {
                if (head.isEmpty(&head.voxel(x,y,z),false)) continue;
                ++columns[x]; ++columns[w+y]; ++count;
                if (std::abs(2*x+1-w)<=7) r.front=y+1;
            }
        if (!count) continue;
        p.bottom=std::min(z,p.bottom);
        const int thick=std::max(3,(*std::max_element(columns.begin(),columns.begin()+w)+2)/3);
        r.x1=w; r.y1=d;
        while (r.x0<w && columns[r.x0]<thick) ++r.x0;
        while (r.x1>r.x0 && columns[r.x1-1]<thick) --r.x1;
        while (r.y0<d && columns[w+r.y0]<3) ++r.y0;
        while (r.y1>r.y0 && columns[w+r.y1-1]<3) --r.y1;
        if (r.x1-r.x0>=4 && r.y1-r.y0>=4 && count>=16) p.top=z+1;
    }
    return p;
}

struct HatCache {
    std::map<Sprite *,HeadProfile> heads;
    // Keyed by the actual cut in hair-space, so identical styles,
    // characters and dyes can all reuse the same trimmed mesh.
    using Cut=std::tuple<Sprite *,int,int,int,int,int>;
    struct Hair { std::unique_ptr<Sprite> trimmed; bool original=false; };
    std::map<Cut,Hair> cuts;
};
inline auto &hatCaches() {
    static std::map<IDirect3DDevice9 *,HatCache> caches;
    return caches;
}
inline void releaseHatFits(IDirect3DDevice9 *device) {hatCaches().erase(device);}

inline Sprite *trimHair(Sprite &head,Sprite *hair,int seat,bool covered,int x0,int x1,int y0,int y1)
{
    if (!hair || !hair->m_voxels) return hair;
    const int w=hair->sizeX(), d=hair->sizeY(), h=hair->sizeZ();
    // Both sprites rotate about their exact canvas centers, including
    // mismatched odd/even sizes. Keep only fully clear cells at the edge.
    const int cut=int(std::floor(seat+.5f*(h-head.sizeZ())));
    if (cut>=h) return hair;
    if (covered) x0=x1=y0=y1=0;
    else {
        const float ox=.5f*(w-head.sizeX()),oy=.5f*(d-head.sizeY());
        x0=int(std::ceil(x0+ox)); x1=int(std::floor(x1+ox));
        y0=int(std::ceil(y0+oy)); y1=int(std::floor(y1+oy));
    }
    auto inserted=hatCaches()[head.m_device].cuts.try_emplace(HatCache::Cut{hair,cut,x0,x1,y0,y1});
    auto &entry=inserted.first->second;
    if (inserted.second) {
        const std::size_t count=std::size_t(w)*d*h;
        std::vector<plasma::Vector<3,unsigned char>> vox(hair->m_voxels,hair->m_voxels+count);
        bool changed=false,any=false;
        for (int z=0; z<h; ++z) for (int y=0; y<d; ++y) for (int x=0; x<w; ++x) {
            auto &c=vox[(z*d+y)*w+x];
            if (hair->isEmpty(&c,hair->m_showMarkers)) continue;
            // A closed hat covers the entire crown. Open bands retain
            // the central tuft but clear both the rim and beveled corners.
            const bool inside=x>=x0 && x<x1 && y>=y0 && y<y1 &&
                !((x==x0 || x==x1-1) && (y==y0 || y==y1-1));
            if (z>=cut && !inside) { c={0,0,0};changed=true; }
            else any=true;
        }
        entry.original=!changed;
        if (changed && any) {
            entry.trimmed=std::make_unique<Sprite>(hair->m_device,false);
            entry.trimmed->setVoxels(w,d,h,vox.data(),hair->m_showMarkers);
        }
    }
    return entry.original?hair:entry.trimmed.get();
}

// Places a worn hat model: `out` starts as the head model's matrix (origin at its canvas corner).
inline bool fitHat(int style, int race, Sprite *head, Sprite *&hair, Sprite *model, plasma::Matrix<float> &out)
{
    if (!head || !head->m_voxels || !model || model->sizeX()<1 || model->sizeY()<1 || model->sizeZ()<1 ||
        style<WayfarerHat || style>LastHat) return false;
    auto &heads=hatCaches()[head->m_device].heads;
    auto it=heads.find(head);
    if (it==heads.end()) it=heads.emplace(head,measureHead(*head)).first;
    const auto &p=it->second;
    if (p.top<=p.bottom) return false;
    const int eye=std::clamp(hatEye(race,p.bottom,p.top),0,HeadProfile::Layers-2);
    if (style==BrassSpectacles) {
        const int front=std::max(p.row[eye].front,p.row[eye+1].front);
        if (!front) return false;
        out.translate(.5f*(head->sizeX()-model->sizeX()),front+1.f-model->sizeY(),eye-1.f);
        return true;
    }
    const bool covered=style==WayfarerHat;
    const int brow=hatBrow(race,p.bottom,p.top);
    const int wanted=covered || style==RiverBandanna?brow:p.top-2;
    const int seat=std::clamp(std::max(eye+2,wanted),p.bottom,p.top-1);
    const int end=covered?p.top:std::min(p.top,seat+(style==RiverBandanna?3:2));
    int x0=head->sizeX(),y0=head->sizeY(),x1=0,y1=0;
    for (int z=seat; z<end; ++z) {
        const auto &r=p.row[z];
        if (r.x0>=r.x1 || r.y0>=r.y1) continue;
        x0=std::min(x0,r.x0); x1=std::max(x1,r.x1);
        y0=std::min(y0,r.y0); y1=std::max(y1,r.y1);
    }
    if (x1<=x0 || y1<=y0) return false;
    const HatFit &f=hatFit(style);
    const float mx=float(model->sizeX())/f.w, my=float(model->sizeY())/f.d, mz=float(model->sizeZ())/f.h;
    const float pad=covered?-.18f:.12f;
    const float sx=(x1-x0+2*pad)/((f.x1-f.x0)*mx),sy=(y1-y0+2*pad)/((f.y1-f.y0)*my);
    const float s=(sx+sy)*.5f;
    const float sz=covered?std::max(.77f*s,(p.top-seat+.25f)/((f.top-f.seat-1)*mz)):s;
    out.translate(x0-pad-f.x0*mx*sx,y0-pad-f.y0*my*sy,seat-f.seat*mz*sz);
    out.scale(sx,sy,sz);
    hair=trimHair(*head,hair,seat,covered,x0,x1,y0,y1);
    return true;
}
}}
