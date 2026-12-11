// Sample Alpha's climate palettes on a coarse world-aligned grid. Neighboring
// zones meet at identical grid corners. Per-block shading takes four reads.
class StreetGround {
public:
    StreetGround(World &w,int baseX,int baseY,int floor,bool living):x0(baseX),y0(baseY) {
        if(!living)return;
        for(int j=0;j<=8;++j)for(int i=0;i<=8;++i) {
            const int x=x0+i*32,y=y0+j*32;
            auto &s=samples[i+j*9];
            const auto native=w.terrainBlock(x,y,floor,w.terrainHumidity(x,y,nullptr),w.terrainTemperature(x,y,nullptr),nullptr);
            s.leaf=native.color;s.soil=Color(w.groundColor(x,y,floor,nullptr));
            auto land=landAt(w.m_generationSeed,x,y,w.m_compactSettlements,true);
            if(land.biome==DeadLands) {
                s.soil=ashStratum(land.country,x+13,y+5,floor);
                for(int ch=0;ch<3;++ch)s.soil[ch]=static_cast<unsigned char>(int(s.soil[ch])*9/10);
            }
        }
    }
    Color spread(int x,int y,int seed,int wear,bool low=false)const {
        const int u=x-x0,v=y-y0,i=u/32,j=v/32;
        const int fx=u%32,fy=v%32;
        const auto &a=samples[i+j*9],&b=samples[i+1+j*9],&c=samples[i+(j+1)*9],&d=samples[i+1+(j+1)*9];
        // Large patches continue through a town boundary. The smaller grain
        // is subdued enough to keep a broad Alpha face at walking distance.
        auto patch=[&](int step) {
            int gx=x/step,gy=y/step,sx=x%step,sy=y%step;
            auto h=[&](int ix,int iy){return int(landHash(seed,ix,iy)%27)-13;};
            return ((h(gx,gy)*(step-sx)+h(gx+1,gy)*sx)*(step-sy)+
                    (h(gx,gy+1)*(step-sx)+h(gx+1,gy+1)*sx)*sy)/(step*step);
        };
        const int broad=patch(17),grain=int(landHash(seed^37,x/3,y/3)%5)-2;
        const int exposed=std::clamp(wear+broad+(low?7:0),12,90);
        Color result;
        for(int k=0;k<3;++k) {
            auto mix=[&](const Soil &s){return (int(s.leaf[k])*(100-exposed)+int(s.soil[k])*exposed)/100;};
            int n=((mix(a)*(32-fx)+mix(b)*fx)*(32-fy)+(mix(c)*(32-fx)+mix(d)*fx)*fy)/1024;
            // Worn soil is warm under dry feet. Damp silty shoulders pick up a
            // little neutral blue. Keep the actual source biome in both.
            n=(n*4+(k==0?131:k==1?129:87))/5+broad/2+grain;
            if(low)n+=k==2?4:-6;
            result[k]=static_cast<unsigned char>(std::clamp(n,0,255));
        }
        return result;
    }
private:
    struct Soil {Color leaf,soil;};
    Soil samples[81];int x0,y0;
};
