// The lever and register are at their original surveyed height underneath.
// The two open bays keep the shaft visible from the street at ordinary eye height.
static void roofTheWindingCourt(World &world,Zone &zone,const CrownPlan &plan,WardPoint mouth)
{
    const int bx=zone.m_position[0]*256,by=zone.m_position[1]*256;
    if(mouth.u+21<bx || mouth.u-9>=bx+256 || mouth.v+6<by || mouth.v-6>=by+256)return;
    const std::array<Color,6> colors={Color(104,74,51),Color(134,100,66),Color(191,181,153),
        Color(75,130,116),Color(185,144,79),Color(81,93,114)};
    for(int v=-6;v<=6;++v)for(int u=-9;u<=21;++u) {
        const int x=mouth.u+u,y=mouth.v+v;
        if(x<bx || y<by || x>=bx+256 || y>=by+256)continue;
        const int grade=crownGrade(plan,x,y);
        auto place=[&](int h,int hue) {
            auto color=colors[hue];
            const int shade=int(landHash(plan.key,u/3,h+v/3)%7)-3;
            for(int i=0;i<3;++i)color[i]=static_cast<unsigned char>(int(color[i])+shade);
            placeScarBlock(world,zone,x,y,grade+h,Block(color,BlockBuilding));
        };
        const int a=magnitude(u),b=magnitude(v);
        if(a<=8 && b<=5) {
            if((a==7 && b<=4 || b==4 && a<=7))place(7,0);
            int ridge=8+(5-b)/2;
            place(ridge,b==5?0:1);
        }
        if(a<=3 && b<=3) {
            int rim=largest(a,b);
            place(12,3);
            if(a==2 && b==2)for(int h=11;h<=19;++h)place(h,h==18?4:3);
            if(a<=2 && b<=2) {
                place(20,3);
                if(rim<=1)place(21,3);
                if(!rim){place(22,4);place(18,0);place(17,4);place(14,4);}
                if(rim<=1 && a+b<=1)place(16,4);
                if(rim<=1)place(15,4);
            }
        }
        // An open-sided slate reading porch on the approach to the actual ledger.
        if(u>=9 && u<=21 && b<=4) {
            const int roof=8+(4-b)/2;
            place(roof,b==4?2:5);
            if(b==3 && (u==10 || u==20)) {
                const int foot=u<=14?-nearer(7-b,14-u):0;
                for(int h=foot+1;h<roof;++h)place(h,h==foot+1 || h==7?2:0);
            }
            if(b==3 && u>=10 && u<=20)place(7,0);
        }
        if((u==-7 || u==7) && b==4 && v>0)
            addTownLantern(zone,x,y,grade+5,.47f,true);
        if((u==12 || u==18) && v==-3)
            addTownLantern(zone,x,y,grade+6,.39f,true);
    }
}
