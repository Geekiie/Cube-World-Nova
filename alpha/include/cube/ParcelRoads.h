#pragma once
#include "cube/Field.h"
#include <unordered_map>
#include "cube/StreetParcels.h"
#include "cube/Block.h"
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>

namespace cube::roads {
// All coordinates are block columns. A negative street height is unused. The route is
// surveyed before materializing it, so a spilled column never cuts an existing parcel.
struct ParcelRoads {
    static constexpr int Side=256,Count=Side*Side;
    static constexpr short None=-32768;
    std::vector<unsigned char> protectedColumns;
    std::vector<short> diversion;
    int components=0,branches=0;
};
inline bool roadNeighbor(int index,int dx,int dy,int &next) {
    int x=index%256+dx,y=index/256+dy;
    if(unsigned(x)>=256 || unsigned(y)>=256)return false;
    next=x+y*256;return true;
}
inline std::vector<unsigned char> distanceTo(const std::vector<unsigned char> &source,int limit) {
    std::vector<unsigned char> distance(source.size(),static_cast<unsigned char>(limit));
    std::queue<int> q;
    for(int n=0;n<int(source.size());++n)if(source[n]){distance[n]=0;q.push(n);}
    while(!q.empty()) {
        const int n=q.front();q.pop();
        if(distance[n]+1>=limit)continue;
        for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
            int k;if(!roadNeighbor(n,x,y,k) || distance[k]<=distance[n]+1)continue;
            distance[k]=distance[n]+1;q.push(k);
        }
    }
    return distance;
}

// A finished wall or roof above the road grade that no parcel recorded, such as a
// later roadside builder or an eave written from the neighbouring zone. Loose
// boulders are destructible and may still be cleared by the carriageway.
// Alpha gives much of the original cliff and soil the same block type as masonry.
// Retain its exact colour/flags before any builder runs, only in the surveyed road strip.
class RoadCutGround {
    std::unordered_map<unsigned long long,Block> stone;
    static unsigned long long key(int x,int y,int z) {
        const unsigned column=(unsigned(x)&255u)+256u*(unsigned(y)&255u);
        return (static_cast<unsigned long long>(unsigned(z))<<16)|column;
    }
public:
    void remember(int x,int y,int grade,const Field &f) {
        const int last=(std::min)(f.m_baseZ+f.m_size-1,grade+48);
        for(int z=(std::max)(grade-1,f.m_baseZ);z<=last;++z) {
            const auto &b=f.m_blocks[z-f.m_baseZ];
            if(b.blockType()==BlockBuilding && !b.isInterior())stone.emplace(key(x,y,z),b);
        }
    }
    bool natural(int x,int y,int z,const Block &b) const {
        const auto i=stone.find(key(x,y,z));
        return i!=stone.end() && b.type==i->second.type && b.color==i->second.color;
    }
};

template<class W,class Z> bool standingBuilding(W &world,Z &zone,int x,int y,int grade,const RoadCutGround *cut=nullptr) {
    auto *field=world.getField(x,y,&zone);
    if(!field || field->m_size<=0)return false;
    // Reads the column's own blocks once: inside [m_baseZ, top] World::getBlock returns
    // exactly these (its sea-level water substitute is never a building), without a
    // getField lookup per voxel.
    const int base=field->m_baseZ,top=base+field->m_size-1;
    const int last=(std::min)(top,grade+48);
    for(int z=(std::max)(grade+1,base);z<=last;++z) {
        const auto &block=field->m_blocks[z-base];
        if(block.blockType()==BlockBuilding && !block.isDestructible() && (!cut || !cut->natural(x,y,z,block)))return true;
    }
    return false;
}

inline ParcelRoads divertStreets(int x0,int y0,const std::vector<short> &grade,
                                 const std::vector<wollay::StreetParcel> &parcels) {
    using Plan=ParcelRoads;
    ParcelRoads plan;
    if(parcels.empty() || grade.size()!=Plan::Count)return plan;
    std::vector<unsigned char> lot(Plan::Count),road(Plan::Count),seen(Plan::Count);
    bool conflict=false;
    for(const auto &r:parcels) {
        for(int y=(std::max)(0,r.bottom-y0);y<=(std::min)(255,r.top-y0);++y)
            for(int x=(std::max)(0,r.left-x0);x<=(std::min)(255,r.right-x0);++x) {
                const int n=x+y*256;lot[n]=1;conflict|=grade[n]!=Plan::None;
            }
    }
    // Every later writer (cart roads, crown and pilgrim roads, crossings, street
    // dressing) consults this mask. Publish the whole envelope even when the
    // surveyed grades miss it, or a road written later can still shear a roof.
    plan.protectedColumns=lot;
    if(!conflict)return plan;
    for(int n=0;n<Plan::Count;++n)road[n]=grade[n]!=Plan::None;
    const auto margin=distanceTo(lot,5),deviation=distanceTo(road,48);
    plan.diversion.resize(Plan::Count,Plan::None);
    const auto step=[&](int n,auto visit) {
        for(const auto d:std::array<std::pair<int,int>,4>{{{-1,0},{1,0},{0,-1},{0,1}}}) {
            int k;if(roadNeighbor(n,d.first,d.second,k))visit(k);
        }
    };
    std::vector<int> group(Plan::Count,-1),component,queue;
    for(int start=0;start<Plan::Count;++start) {
        if(!road[start] || seen[start])continue;
        component.assign(1,start);seen[start]=1;bool touches=false;
        for(size_t j=0;j<component.size();++j){
            const int n=component[j];touches|=lot[n]!=0;
            step(n,[&](int k){if(road[k] && !seen[k]){seen[k]=1;component.push_back(k);}});
        }
        if(!touches)continue;
        ++plan.components;
        std::vector<std::vector<int>> banks;
        for(int seed:component) {
            if(margin[seed]<3 || group[seed]>=0)continue;
            const int id=int(banks.size());banks.push_back({seed});group[seed]=id;
            auto &bank=banks.back();
            for(size_t j=0;j<bank.size();++j)step(bank[j],[&](int k){
                if(road[k] && margin[k]>=3 && group[k]<0){group[k]=id;bank.push_back(k);}
            });
        }
        // A custom roof can straddle the 256-square edge. Both adjoining zones know
        // its complete absolute parcel. Move their border ends to the same outward
        // shoulder of that parcel, even when one sibling generates a day later.
        for(int side=0;side<4;++side) {
            const bool vertical=side<2;
            const int seam=vertical?x0+(side==1?256:0):y0+(side==3?256:0);
            const int offset=vertical?y0:x0;
            const auto border=[&](int t){return vertical?((side==0?0:255)+256*t):(t+(side==2?0:255)*256);};
            std::array<bool,256> touched{};
            for(int n:component){const int x=n%256,y=n/256;
                if((side==0 && x==0)||(side==1 && x==255)||(side==2 && y==0)||(side==3 && y==255))touched[vertical?y:x]=true;
            }
            std::array<bool,256> shared{};
            for(const auto &r:parcels) {
                int lo=vertical?r.left:r.bottom,hi=vertical?r.right:r.top;
                if(lo>=seam || hi<seam)continue;
                int a=vertical?r.bottom:r.left,b=vertical?r.top:r.right;
                for(int t=(std::max)(0,a-offset-2);t<=(std::min)(255,b-offset+2);++t)shared[t]=true;
            }
            for(int t=0;t<256;) {
                if(!shared[t]){++t;continue;}
                int left=t,source=-1;
                while(t<256 && shared[t]){if(touched[t])source=t;++t;}
                if(source<0)continue;
                int target=left>3?left-2:t+1;
                if(target<1 || target>254 || margin[border(target)]<2)continue;
                const int node=border(target);
                short h=grade[border(source)];
                if(grade[node]==Plan::None)plan.diversion[node]=h;
                for(int j=-1;j<=1;++j)if(!lot[border(target+j)] && !road[border(target+j)])plan.diversion[border(target+j)]=h;
                if(group[node]<0) {group[node]=int(banks.size());banks.push_back({node});}
            }
        }
        // A wide road can brush one edge of a home and remain connected through a
        // narrow gutter. Give such a frontage a traversable three-wide rim too.
        for(int n:component)if(!lot[n] && margin[n]<3) {
            const int x=n%256, y=n/256;
            for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx){
                const int xx=x+dx,yy=y+dy;if(unsigned(xx)>=256 || unsigned(yy)>=256)continue;
                const int k=xx+yy*256;
                if(!road[k] && margin[k]>margin[n] && plan.diversion[k]==Plan::None)plan.diversion[k]=grade[n];
            }
        }
        if(banks.size()<2){for(const auto &bank:banks)for(int n:bank)group[n]=-1;continue;}
        std::vector<unsigned char> connected(banks.size());connected[0]=1;
        for(size_t remaining=1;remaining<banks.size();++remaining) {
            int end=-1;
            std::vector<int> previous(Plan::Count,-1);
            for(int clearance:{3,1}) {
                constexpr int Infinite=(std::numeric_limits<int>::max)();
                std::vector<int> cost(Plan::Count,Infinite);
                std::vector<int> run(Plan::Count);
                std::vector<short> startGrade(Plan::Count);
                using Node=std::pair<int,int>;
                std::priority_queue<Node,std::vector<Node>,std::greater<Node>> open;
                for(size_t i=0;i<banks.size();++i)if(connected[i])for(int n:banks[i]) {
                    cost[n]=0;open.emplace(0,n);previous[n]=-1;
                    startGrade[n]=grade[n]==Plan::None?plan.diversion[n]:grade[n];
                }
                while(!open.empty()) {
                    const auto head=open.top();open.pop();const int n=head.second;
                    if(head.first!=cost[n])continue;
                    if(group[n]>=0 && !connected[group[n]]) {
                        const short destination=grade[n]==Plan::None?plan.diversion[n]:grade[n];
                        if(std::abs(int(destination)-startGrade[n])<=run[n]){end=n;break;}
                        continue;
                    }
                    step(n,[&](int k){
                        if(margin[k]<clearance)return;
                        const int x=k%256,y=k/256;
                        if((x==0 || y==0 || x==255 || y==255) && !road[k] && group[k]<0 && plan.diversion[k]==Plan::None)return;
                        const int extra=10+deviation[k]+(margin[k]<3?12:0);
                        if(cost[n]+extra>=cost[k])return;
                        cost[k]=cost[n]+extra;previous[k]=n;run[k]=run[n]+1;
                        startGrade[k]=startGrade[n];open.emplace(cost[k],k);
                    });
                }
                if(end>=0)break;
            }
            if(end<0)break;
            connected[group[end]]=1;++plan.branches;
            queue.clear();for(int n=end;n>=0;n=previous[n])queue.push_back(n);
            const auto elevation=[&](int n){return grade[n]==Plan::None?plan.diversion[n]:grade[n];};
            const int first=elevation(queue.front()),last=elevation(queue.back());
            const int span=(std::max)(1,int(queue.size())-1);
            for(size_t j=0;j<queue.size();++j) {
                const int n=queue[j];const short h=short(std::lround(first+(last-first)*double(j)/span));
                for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx){
                    int k;if(!roadNeighbor(n,dx,dy,k) || lot[k] || road[k])continue;
                    if(plan.diversion[k]==Plan::None)plan.diversion[k]=h;
                }
            }
        }
        for(const auto &bank:banks)for(int n:bank)group[n]=-1;
    }
    return plan;
}
}
