// When two routes intersect a roof or tree, their clearance cuts can
// remove both springers while leaving the upper masonry intact. Link the
// remaining vertical runs, not individual cubes. Ground, even a one-voxel
// diagonal brace, and continuations of a structure in the adjoining zone
// all count as support. No inspection of neighboring streamed zones.
void Plan::support() {
    if(i==20||i==24||i==25||i==29)return; // deliberately suspended ruins
    struct Segment {int parent;short lo,hi;};
    std::vector<Segment> parts;
    parts.reserve(16384);
    parts.push_back({0,0,0});
    auto root=[&](int n) {
        while(parts[n].parent!=n) {
            int p=parts[n].parent;
            parts[n].parent=parts[p].parent;
            n=parts[n].parent;
        }
        return n;
    };
    auto merge=[&](int a,int b) {
        a=root(a);b=root(b);
        if(a!=b)parts[max(a,b)].parent=min(a,b);
    };
    std::vector<int> first(65537);
    for(int n=0;n<65536;++n) {
        first[n]=int(parts.size());
        const auto &f=zone.m_fields[n];
        const int end=f.m_baseZ+f.m_size;
        if(!f.m_blocks||end<=f.m_groundZ+1||f.m_groundZ<f.m_baseZ)continue;
        int x=n%256,y=n/256;
        auto solid=[&](int h){return f.m_blocks[h-f.m_baseZ].isSolid();};
        for(int h=f.m_groundZ+1;h<end;) {
            if(!solid(h)){++h;continue;}
            const int lo=h;
            while(h<end&&solid(h))++h;
            const int hi=h-1;
            const int id=int(parts.size());
            bool attached=!x||!y||x==255||y==255||lo==f.m_groundZ+1;
            if(!attached)for(int delta:{-257,-256,-255,-1,1,255,256,257}) {
                const auto &adj=zone.m_fields[n+delta];
                if(adj.m_groundZ<lo-1)continue;
                // Material below a field's base is solid. Respect any
                // actual opening beneath an elevated walk or river.
                const int a=lo-1-adj.m_baseZ;
                if(a<0||(a<adj.m_size&&adj.m_blocks[a].isSolid())) {
                    attached=true;
                    break;
                }
            }
            parts.push_back({attached?0:id,short(lo),short(hi)});
            auto adjacent=[&](int col) {
                for(int k=first[col];k<first[col+1];++k) {
                    if(parts[k].lo>hi+1)break;
                    if(parts[k].hi>=lo-1)merge(id,k);
                }
            };
            if(x)adjacent(n-1);
            if(y) {
                if(x)adjacent(n-257);
                adjacent(n-256);
                if(x<255)adjacent(n-255);
            }
        }
    }
    first[65536]=int(parts.size());
    for(int n=0;n<65536;++n)for(int k=first[n];k<first[n+1];++k) {
        if(!root(k))continue;
        auto &field=zone.m_fields[n];
        for(int h=parts[k].lo;h<=parts[k].hi;++h)
            field.m_blocks[h-field.m_baseZ]=Block();
    }
}
