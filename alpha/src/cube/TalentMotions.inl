// The launch belongs to the pose's release. Impacts are separate Cast records:
// k.pulse is true for a hit, a field tick or a segment of a chain. Use that
// segment's actual endpoints, including after the caster has moved.
inline bool talentMotion(GameController &g,nfx::CastFx &space,const Cast &k,const P3 &o,const P3 &c,
                         const P3 &aim,const P3 &side,const P3 &base,const P3 &chest,float floorO,
                         float radius,float reach,const C4 &hot,const C4 &core,float quality)
{
    constexpr float pi=3.14159265f,tau=2*pi;
    const P3 foot(o[0],o[1],floorO+.15f),up(0,0,1),still(0,0,0);
    const C4 silver(.77f,.87f,.95f,3),gold(.99f,.74f,.28f,3),ink(.21f,.17f,.30f,1),wine(.71f,.06f,.10f,2);
    const C4 foam(.73f,.94f,1.f,2),iron(.53f,.50f,.46f,1),ivory(.98f,.86f,.68f,2);
    auto around=[&](float a){return aim*std::cos(a)+side*std::sin(a);};
    auto dot=[&](const P3 &pos,const P3 &v,const C4 &tone,float size,int life,int wait=0,int type=nfx::Mote) {
        space.add(g,type,pos,v,tone,size,life,type==nfx::Spark || type==nfx::Splash || type==nfx::Droplet);
        if(wait>0)nfx::later(g,wait);
    };
    // Keep the endpoints and the timing when the particle setting reduces
    // detail. Native per-frame budgeting still applies to every cell.
    auto trace=[&](int points,auto draw) {
        const int count=(std::max)(2,int(float(points)*(std::min)(1.f,quality)+.5f));
        for(int j=0;j<count;++j)draw(float(j)/float(count-1));
    };
    auto line=[&](P3 a,P3 b,P3 v,C4 col,int points,float size,int life,int wait=0,int write=0) {
        trace(points,[&](float t){dot(a+(b-a)*t,v,col,size,life,wait+int(t*write));});
    };
    auto shot=[&](P3 p,P3 dir,float speed,float distance,const C4 &tone,int wait) {
        const float flight=(std::min)(.65f,distance/speed);
        for(int j=0;j<6;++j)dot(p-dir*(.19f*j),dir*speed,j?tone:core,.16f-.014f*j,
            int(flight*1000.f),wait);
    };
    auto cross=[&](P3 p,P3 horizontal,P3 vertical,P3 vel,int wait) {
        for(int j=-2;j<=2;++j) {
            dot(p+horizontal*float(j),vel,core,.14f,520,wait);
            if(j)dot(p+vertical*float(j),vel,hot,.15f,520,wait+40);
        }
    };
    const auto clear=[&](float maxD){
        return (std::min)(maxD,g.m_world.rayLength(space.world(chest),aim,maxD,false,true));
    };
    if(k.pulse) {
        const P3 gap=c-o;
        const bool hop=k.reach<=0.f && k.width<=0.f;
        switch(k.technique) {
        // A chain's last record covers the entire spell and has no new hit.
        case TkHeadshot:
            if(hop) {
                const P3 end=c+up*.66f;
                const P3 start=o+up*.41f;
                line(start,end,(end-start)*.04f,silver,28,.092f,195,0,62);
                for(int j=0;j<4;++j) {
                    const P3 d=side*std::cos(pi*.5f*j)+up*std::sin(pi*.5f*j);
                    line(end+d*.97f,end+d*.40f,-d*1.9f,hot,5,.12f,275,52);
                }
            }
            return true;
        case TkFalconStrike:
            if(hop)for(int sign:{-1,1})trace(11,[&](float t){
                const float wing=std::sin(t*pi);
                dot(o+gap*t+up*(.52f+wing*1.36f)+side*(sign*wing*.71f),
                    side*(sign*wing)+up*(.64f-t),t>.7f?gold:hot,.144f,270,int(94*t));
            });
            return true;
        case TkRunicChains:
            if(hop) {
                const int links=std::clamp(int(gap.length()*.8f),2,10);
                for(int j=0;j<links;++j) {
                    const P3 mid=o+gap*((j+.5f)/links);
                    const P3 axis=(j%2?side:up)*.19f;
                    for(int sign:{-1,1})line(mid+axis*float(sign),mid-axis*float(sign),gap*.025f,hot,2,.14f,375,j*20);
                    dot(mid+gap*(.41f/links),up*.4f,core,.16f,385,j*20);
                }
            }
            return true;
        case TkAmbushStrike:
            if(hop)for(int sign:{-1,1})
                line(c-side*float(sign)-up,c+side*float(sign)+up,-aim*2.f,sign<0?wine:core,14,.13f,290,sign<0?0:75,62);
            return true;
        case TkBarrage:
            for(int j=-2;j<=2;++j)shot(chest+aim*.9f,around(.195f*j+float(k.serial%2)*.06f),44.f,reach,ivory,17*(j+2));
            return true;
        case TkKunaiVolley:
            for(int j=-1;j<=1;++j) {
                const P3 d=around(j*.28f),tip=chest+d;
                shot(tip,d,49.f,reach,silver,18*(j+1));
                for(int sign:{-1,1})dot(tip-d*.54f+side*(sign*.18f),d*49.f,hot,.16f,245,18*(j+1));
            }
            return true;
        case TkCaltrops:
            for(int j=0;j<9;++j) {
                P3 p=base+around(j*2.40f)*(.33f*radius*(1+j%3));
                p[2]=groundUnder(g,space,p)+.18f;
                for(int n=0;n<3;++n)dot(p+around(n*tau/3)*.14f,still,iron,.185f,990);
                dot(p+up*.23f,up*.12f,silver,.13f,905,70);
            }
            return true;
        case TkBladeStorm:
            for(int j=0;j<4;++j)trace(9,[&](float t){
                const float a=j*pi*.5f+t*1.46f+float(k.serial%6);
                dot(c+around(a)*(radius*(.57f+.43f*t))+up*((j%2?1:-1)*(.51f-t)),
                    around(a+pi*.5f)*3.8f,t>.66f?silver:hot,.11f+.07f*t,225,int(113*t));
            });
            return true;
        case TkStarfall:
            for(int j=0;j<4;++j) {
                const P3 star=base+around(j*2.4f+k.serial%5)*(radius*(.32f+j*.2f));
                const int wait=53*j;
                line(star+up*5.f-aim,star+up*7.9f-aim*1.58f,aim*5.f-up*25.f,core,9,.17f,300,wait);
                for(int l=0;l<5;++l)line(star,star+around(l*tau/5)*.65f,up*1.2f,hot,3,.12f,290,wait+165);
            }
            return true;
        default:return false; // use its elemental impact, terrain reaction or area marker
        }
    }

    switch(k.technique) {
    // Survival and combat.
    case TkBandage:
        trace(40,[&](float t) {
            const P3 r=around(t*tau*2.3f);
            dot(foot+r*(.94f-.28f*t)+up*(.25f+1.72f*t),-r*.55f+up*.47f,ivory,.19f,450,int(t*288));
        });
        cross(chest+up*1.2f,side*.16f,up*.16f,up*.91f,210);
        break;
    case TkBattleFocus:
        for(int s:{-1,1})for(int h:{-1,1}) {
            const P3 p=chest+aim*.91f+side*(1.34f*s)+up*(.97f*h);
            line(p,p-side*(.45f*s),side*(-2.4f*s)-up*(h*1.53f),core,4,.125f,350);
            line(p,p-up*(.43f*h),side*(-2.4f*s)-up*(h*1.53f),hot,4,.125f,350);
        }
        break;
    // Warrior.
    case TkHamstring:
        trace(23,[&](float t){
            const float a=1.16f-t*2.32f;
            const P3 dir=around(a);
            dot(foot+dir*(reach*.71f)+up*(.24f+.31f*std::cos(2*pi*t)),
                around(a-pi*.5f)*4.2f-dir*2.f,t<.63f?silver:hot,.16f,236,int(t*124));
        });
        break;
    case TkWarCry:
        for(int j=0;j<3;++j)trace(19,[&](float t) {
            const auto d=around(t*tau);
            dot(chest+d*(.72f+.31f*j)+up*.56f,d*(13.f-1.9f*j)-up*(.5f*j),j==0?core:hot,.18f,580,j*94);
        });
        break;
    case TkShockwave: {
        const float range=clear(reach);
        for(int sign:{-1,1})trace(21,[&](float t){
            P3 p=foot+aim*(range*t)+side*(sign*(.12f+radius*t));
            p[2]=groundUnder(g,space,p)+.18f;
            dot(p,up*(3.4f+t*4.2f)+side*(sign*2.2f),t<.44f?iron:ivory,.24f,410,int(t*180),nfx::Spark);
        });
        break;
    }
    case TkCharge:
        for(int j=0;j<3;++j)for(int sign:{-1,1}) {
            const auto p=foot+aim*.58f+up*(.34f+.58f*j);
            line(p-side*(.78f*sign)-aim*.84f,p,aim*23.f,1==j?gold:ivory,6,.142f,346,j*24,39);
        }
        break;
    case TkSecondWind:
        for(int sign:{-1,1})trace(22,[&](float t) {
            const auto bend=around(sign*pi*(t-.32f));
            dot(foot+bend*(.48f+t*1.61f)+up*(t*t*2.13f),up*1.89f-bend*1.3f,t>.68f?core:hot,.17f,578,int(t*156));
        });
        break;
    case TkReave:
        trace(33,[&](float t){
            const auto d=around((t-.5f)*3.4f);
            dot(chest+d*(1.24f+reach*.63f)+up*(.68f-t),-d*9.6f+up*(t-.28f),t<.35f?hot:wine,.173f,440,int(118*t));
        });
        break;
    case TkBloodlust:
        for(int sign:{-1,1})for(int j=0;j<3;++j) {
            const auto p=chest+side*float(sign)+aim*(.18f*j);
            line(p-up*.58f,p+up*.85f+side*(sign*(.19f+j*.3f)),up*(.9f+.6f*j),j==0?wine:hot,7,.13f,480,j*48,95);
        }
        break;
    case TkBloodLeap:
        trace(28,[&](float t){
            const auto p=chest+(c-chest)*t+up*(std::sin(pi*t)*2.52f);
            dot(p,up*(1.78f-3.2f*t),t<.57f?wine:hot,.21f,251,int(t*264));
        });
        break;
    case TkShieldBash:
        for(int j=0;j<2;++j)trace(15,[&](float t) {
            auto d=side*std::cos(t*tau)+up*std::sin(t*tau);
            dot(chest+aim*.55f+d*(.34f+.51f*j),aim*9.3f+d*1.12f,j?silver:core,.175f,265,j*31);
        });
        break;
    case TkShieldWall:
        for(int j=-3;j<=3;++j) {
            const auto d=around(j*.34f);
            const auto p=foot+d*1.51f;
            line(p,p+up*(2.26f-.34f*(j&1)),up*.43f,j==0?core:hot,9,.226f,820,std::abs(j)*57,115);
        }
        break;
    case TkRallyBanner: {
        const P3 tip=foot-side*1.09f+up*3.73f;
        line(tip-up*3.67f,tip,up*.31f,gold,18,.155f,980,0,135);
        for(int y=0;y<4;++y)trace(8,[&](float t){
            dot(tip+side*(1.73f*t)+aim*(.27f*std::sin(pi*2*t)) - up*(y*.24f+.3f*t),
                side*.47f+up*.27f,y?hot:core,.22f,825,130+int(107*t));
        });
        break;
    }
    case TkBastion:
        for(int j=0;j<6;++j) {
            const P3 d=around(j*tau/6),p=foot+d*1.91f;
            for(int sign:{-1,1})line(p,p+up*1.39f+around(j*tau/6+sign*pi*.5f)*.57f,
                d*4.21f,sign<0?silver:hot,5,.21f,645,0,79);
        }
        break;
    // Ranger. Arrows leave the weapon first. For fields, the fall or
    // burst is drawn later at the authoritative impact record.
    case TkPiercingArrow: {
        const float length=clear(reach);
        const P3 start=chest+aim*.91f;
        for(int sign:{-1,1})trace(23,[&](float t){
            const P3 spin=side*std::cos(t*6*pi)+up*std::sin(t*6*pi);
            dot(start+aim*(length*t)+spin*(sign*(.28f-.21f*t)),aim*2.f,sign<0?silver:hot,.12f,210,int(t*153));
        });
        break;
    }
    case TkEagleEye:
        for(int sign:{-1,1})for(int j=0;j<5;++j) {
            auto d=side*float(sign);
            auto p=chest+d*(.31f+.33f*j)+up*(.84f+.17f*j);
            line(p,p+d*.57f-up*(.86f-j*.062f),up*.57f+d*.57f,j%2?ivory:gold,6,.162f,619,j*40);
        }
        break;
    case TkVolley:
        for(int j=-2;j<=2;++j)shot(chest+aim*.91f,aim*.41f+side*(j*.084f)+up*.91f,25.f,9.31f,ivory,(j+2)*23);
        break;
    case TkCaltrops:
        for(int j=0;j<11;++j){
            const auto d=around(j*2.4f);
            dot(o+d*.34f,d*(4.f+j%4)+up*2.96f,iron,.23f,699,9*j,nfx::Spark);
        }
        break;
    case TkSnareTrap:
        trace(36,[&](float t) {
            const auto d=around(t*tau*1.76f);
            dot(base+d*(radius*(.43f+.55f*t))+up*(.34f*t),-d*.62f+up*.85f,t<.6f?ivory:hot,.131f,736,int(125*t));
        });
        break;
    case TkHeadshot:
        for(int sign:{-1,1})line(chest+side*(sign*.43f),chest+aim*1.84f,aim*2.7f,ivory,7,.105f,163);
        break;
    case TkSteadyAim:
        for(int j=0;j<3;++j)trace(14,[&](float t){
            const auto d=side*std::cos(t*tau)+up*std::sin(t*tau);
            dot(chest+aim*(1.12f+.71f*j)+d*(.58f-.12f*j),-d*.34f+aim*.19f,j==2?core:hot,.094f,555,j*54);
        });
        break;
    case TkExplosiveShot: {
        const auto v=(c-chest)*3.66f;
        for(int j=0;j<10;++j) {
            dot(chest+aim*.84f,v,j<3?core:hot,.245f-.012f*j,290,j*9,nfx::Ember);
            dot(chest+(c-chest)*(j*.1f),up*.83f,iron,.215f,376,j*27,nfx::Smoke);
        }
        break;
    }
    case TkBarrage:
        for(int j=-2;j<=2;++j)line(chest-side*.59f, chest+around(j*.17f)*1.04f,
            aim*2.f,hot,5,.092f,185,22*(j+2));
        break;
    case TkSweepingShot:
        for(int j=0;j<7;++j){
            const P3 d=around((j-3)*.34f);
            shot(chest+d,d,32.f,reach,j%2?ivory:silver,j*19);
        }
        break;
    case TkFleetfoot:
        for(int j=0;j<5;++j) {
            const auto p=foot+aim*(j*.52f)+side*(j%2?.45f:-.45f);
            line(p-aim*.47f,p,up*.5f,hot,4,.16f,353,j*50);
            for(int k=-1;k<=1;++k)dot(p+side*(k*.13f)+aim*.17f,up*.94f,core,.10f,385,j*50);
        }
        break;
    case TkTumbleShot:
        for(int j=-1;j<=1;++j)shot(chest+up*(.37f*j),around(j*.24f),29.f,reach,ivory,(j+1)*32);
        trace(18,[&](float t){
            const P3 d=aim*std::cos(pi*t)+up*std::sin(pi*t);
            dot(chest+d*.86f,-aim*4.15f,hot,.15f,285,int(114*t));
        });
        break;
    case TkFalconStrike:
        for(int sign:{-1,1})line(chest+side*(1.12f*sign)+up*1.08f,chest+aim*1.32f,
            aim*4.31f-up*1.83f,gold,10,.144f,299);
        break;
    case TkSmokePellet:
        for(int j=0;j<20;++j) {
            const P3 d=around(j*2.4f);
            dot(foot+d*(.26f+j*.04f),d*2.12f+up*(1.f+j%4),j%3?ink:iron,.44f,635,j*6,nfx::Smoke);
        }
        break;
    // Mage. Separate launch, travel and impact for the schools.
    case TkFrostNova:
        for(int j=0;j<6;++j) {
            const auto d=around(j*pi/3);
            line(foot,foot+d*(radius*.78f),d*2.f+up*.79f,foam,9,.183f,436,0,134);
            // A single shared root for each fork. Both branches keep
            // their outer samples and the same growth rate.
            const P3 root=foot+d*(radius*.47f);
            dot(root,up*1.77f,hot,.17f,330,82);
            for(int sign:{-1,1}) {
                const auto branch=around(j*pi/3+sign*.89f)*1.45f;
                const int n=quality<.5f?1:quality<.875f?2:3;
                for(int step=1;step<=n;++step) {
                    const float t=float(step)/n;
                    dot(root+branch*t,up*1.77f,hot,.17f,330,82+int(t*80));
                }
            }
        }
        break;
    case TkArcaneSurge:
        for(int j=0;j<4;++j)trace(12,[&](float t){
            const auto d=around(t*1.6f+j*pi*.5f);
            dot(foot+d*(.48f+t*1.47f)+up*(2.6f*t),-d*2.45f+up*(2.74f-4.4f*t),t>.78f?core:hot,.189f,641,int((1-t)*163));
        });
        break;
    case TkDragonBreath:
        for(int sign:{-1,1})for(int j=0;j<3;++j) {
            const P3 d=up*float(sign),p=chest+aim*(.46f+j*.26f)+d*(.62f-j*.12f);
            line(p-side*.42f,p+side*.42f,aim*5.f+d*float(j),j?hot:core,6,.19f,302,j*34);
            dot(p+side*(sign*.39f),aim*3.7f-d*2.1f,ivory,.24f,245,73);
        }
        break;
    case TkFlamePillar:
        for(int j=0;j<3;++j)trace(14,[&](float t){
            const auto d=around(j*tau/3+t*pi);
            dot(base+d*(radius*(1.f-t*.89f))+up*(t*1.77f),up*(t*8.f+2.2f)-d*1.4f,t>.66f?core:hot,.249f,490,int(t*91),nfx::Ember);
        });
        break;
    case TkCombustion:
        for(int j=0;j<5;++j) {
            const P3 d=around(j*tau/5),p=o+d*.88f+up*(.21f*j);
            for(int l=0;l<6;++l)dot(p,around(l*tau/6)*1.63f+up*(2.f+l%4),l%2?core:hot,.19f,474,j*67,nfx::Ember);
            dot(p,up*1.6f,ink,.31f,571,j*67,nfx::Smoke);
        }
        break;
    case TkRingOfFire:
        for(int j=0;j<12;++j)trace(5,[&](float t){
            const P3 d=around((j+t)*tau/12);
            dot(foot+d*(radius*.77f)+up*(.54f*std::sin(pi*t)),d*2.2f+up*(1.7f+3.f*t),
                t>.68f?core:hot,.215f,507,j*21,nfx::Ember);
        });
        break;
    case TkTidalWave: {
        const float run=clear(reach);
        for(int j=0;j<4;++j)trace(14,[&](float t){
            const float crest=std::sin(t*pi),forward=(.12f+.21f*j)*run;
            auto p=foot+side*((2.f*t-1.f)*radius)+aim*forward;
            p[2]=groundUnder(g,space,p)+.39f+crest*(.5f+.22f*j);
            dot(p,aim*6.62f+up*(3.8f+crest),j>1?foam:hot,.194f,434,j*65,nfx::Splash);
        });
        break;
    }
    case TkTidalMend:
        for(int j=0;j<3;++j) {
            const auto d=around(j*tau/3);
            cross(o+d*1.04f,around(j*tau/3+pi*.5f)*.144f,up*.144f,d*2.65f+up*1.34f,74*j);
        }
        break;
    case TkUndertow:
        for(int j=0;j<8;++j) {
            const auto d=around(j*pi*.25f);
            for(int sign:{-1,1})line(foot+d*(radius*.53f),foot+around(j*pi*.25f+sign*.115f)*(radius*.74f),
                -d*7.72f+up*.42f,foam,4,.148f,555,j%2*78);
        }
        break;
    case TkBubbleWard:
        for(int j=0;j<3;++j)trace(16,[&](float t){
            const float a=t*tau;
            const P3 d=around(j*pi/3)*std::cos(a)+up*std::sin(a);
            dot(o+d*1.68f,-d*.81f+up*.25f,t>.7f?foam:hot,.131f,490,j*82+int(t*165));
        });
        break;
    case TkHealingRain:
        for(int j=-2;j<=2;++j) {
            const P3 p=base+side*(j*1.18f)+aim*(.81f*std::sin(j*3.5f))+up*(3.7f-.31f*std::abs(j));
            cross(p,side*.15f,up*.15f,-up*4.7f,48*std::abs(j));
        }
        break;
    case TkWhirlpool:
        trace(47,[&](float t){
            const float a=t*tau*2.5f;
            const auto d=around(a);
            dot(base+d*(radius*t)+up*(t*t*2.6f),around(a+pi*.5f)*4.36f-d*3.53f-up*1.3f,
                t<.27f?core:foam,.142f+.068f*t,483,int(181*(1-t)));
        });
        break;
    // Rogue.
    case TkGouge:
        for(int j=0;j<3;++j){
            const auto start=chest+aim*.54f+side*(.21f*j-.2f)+up*.44f;
            line(start,start+aim*2.f-side*.86f-up*.42f,aim*.69f,j==1?wine:silver,9,.116f,234,22*j,55);
        }
        break;
    case TkShadowstep:
        for(int j=0;j<3;++j)for(int sign:{-1,1})trace(7,[&](float t){
            const auto p=foot+aim*(j*1.38f)+up*(t*2.43f)+side*(sign*(.31f+.43f*std::sin(pi*t)));
            dot(p,-aim*1.34f+up*.46f,j?ink:hot,.255f,430,j*54,nfx::Smoke);
        });
        break;
    case TkFanOfKnives:
        for(int j=0;j<10;++j){
            const auto d=around(j*pi*.2f),h=around(j*pi*.2f+pi*.5f);
            line(o+d*1.61f,o+d*.72f+h*.23f,d*11.7f,silver,5,.143f,308,j*9);
            dot(o+d*.72f,d*11.7f,hot,.192f,290,j*9);
        }
        break;
    case TkSmokeBomb:
        for(int j=0;j<9;++j) {
            const P3 d=around(j*tau/9);
            for(int y=0;y<3;++y)dot(base+d*(.43f*y)+up*(.59f*y),d*4.2f+up*(y+.3f),
                y?ink:iron,.48f,659,y*27,nfx::Smoke);
            dot(base+d*.94f,d*2.1f+up*4.17f,core,.161f,465,j*7,nfx::Spark);
        }
        break;
    case TkTumble:
        for(int sign:{-1,1})trace(17,[&](float t) {
            const P3 d=up*std::sin(t*pi)+aim*std::cos(t*pi);
            dot(foot+side*(sign*.58f)+d*1.28f-aim*(t*2.36f),-aim*4.07f+d*.77f,sign<0?hot:silver,.132f,307,int(t*171));
        });
        break;
    case TkPoisonBlades:
        for(int sign:{-1,1}) {
            const P3 h=chest+side*float(sign)+aim*.5f;
            line(h-up*.61f,h+up*.85f+aim*.54f,up*.42f,hot,12,.139f,540,0,158);
            for(int j=0;j<4;++j)dot(h+up*(j*.25f),side*(sign*.41f),core,.122f,463,115+j*73,nfx::Droplet);
        }
        break;
    case TkToxicCloud:
        for(int j=0;j<5;++j)trace(7,[&](float t) {
            const P3 d=around(j*tau/5);
            dot(base+d*(.2f+t*radius*.78f)+up*(.35f+std::sin(t*pi)),
                d*(1.1f-t)+up*(.5f+t),t>.74f?ink:hot,.38f,850,38*j+int(t*138),nfx::Smoke);
        });
        break;
    case TkMarkDeath: {
        const auto mark=chest+up*1.62f;
        for(int sign:{-1,1}) {
            line(mark-side*.83f-up*(.78f*sign),mark+side*.83f+up*(.78f*sign),up*.35f,wine,12,.142f,661,sign<0?0:84,100);
            line(mark+side*(.78f*sign)+up*.37f,mark+side*(.78f*sign)+up*.95f,up*.35f,core,5,.11f,615,131);
        }
        break;
    }
    case TkAmbushStrike:
        trace(24,[&](float t) {
            const auto p=chest+side*(std::sin(t*tau)*.51f)+aim*(t*5.72f);
            dot(p,aim*5.65f-up*.47f,t>.73f?wine:ink,.179f,268,int(t*80));
        });
        break;
    case TkKunaiVolley:
        for(int j=-1;j<=1;++j)line(chest+side*(.52f*j)-up*.23f,chest+aim*.81f+up*.54f,aim*1.4f,silver,6,.114f,190,25*(j+1),37);
        break;
    case TkFlicker:
        for(int j=-1;j<=1;++j)for(int sign:{-1,1}){
            const P3 d=around(j*2.1f);
            line(o+d*1.04f+side*(.57f*sign)-up,o+d*1.04f+up*.93f-side*(.57f*sign),
                d*1.1f,j==0?hot:ink,7,.17f,243,104*(j+1));
        }
        break;
    case TkShadowLeap:
        for(int j=0;j<6;++j)trace(7,[&](float t) {
            const auto d=around(j*tau/6+t*.87f);
            dot(foot+d*(1.64f-t)+up*(2.5f*t),-aim*2.93f+up*1.5f,t>.71f?hot:ink,.17f,369,int(t*165));
        });
        break;
    case TkBladeStorm:
        for(int j=0;j<6;++j){
            const auto d=around(j*pi/3);
            line(o+d*.74f-up*.72f,o+d*1.1f+up*.91f,around(j*pi/3+pi*.5f)*4.f+d*3.2f,silver,7,.126f,273,j*16);
        }
        break;
    // Runekeeper. The tracing order follows the joints of each glyph.
    case TkRuneBlade:
        for(int j=0;j<5;++j){
            const auto d=around(-1.11f+j*.55f);
            const auto edge=around(-1.11f+j*.55f+pi*.5f);
            line(o+d*1.74f,o+d*3.4f+up*.46f,d*4.21f,hot,8,.146f,357,j*29,59);
            line(o+d*1.9f-edge*.33f,o+d*1.9f+edge*.33f,d*4.21f,core,3,.154f,283,j*29);
        }
        break;
    case TkRuneWard:
        for(int j=0;j<4;++j){
            const P3 d=around(j*pi*.5f),along=around((j+1)*pi*.5f);
            for(int sign:{-1,1}){
                const auto p=o+d*1.3f+along*(sign*.55f);
                line(o+d*1.3f-up*.66f,p,up*.37f,hot,4,.164f,640,26*j);
                line(p,o+d*1.3f+up*.66f,up*.37f,core,4,.149f,600,107+26*j);
            }
        }
        break;
    case TkRunicChains:
        for(int j=0;j<4;++j)trace(8,[&](float t){
            const P3 loop=(j%2?side:up)*std::cos(t*tau)+aim*std::sin(t*tau);
            dot(chest+aim*(.6f+j*.61f)+loop*.38f,aim*2.f,j%2?gold:hot,.131f,267,j*44);
        });
        break;
    case TkRuneTrap:
        for(int j=0;j<3;++j){
            const P3 first=around(j*tau/3),second=around((j+1)*tau/3);
            line(base+first*radius,base+second*radius,up*.12f,hot,14,.177f,916,j*58,97);
            line(base-first*.28f,base+first*(radius*.57f),up*.41f,core,6,.132f,819,166,101);
        }
        break;
    case TkSigilPower:
        for(int j=0;j<5;++j)line(foot+around(j*tau/5)*3.32f,foot+around((j+2)*tau/5)*3.32f,
            up*.43f,j%2?hot:core,13,.191f,705,j*42,82);
        break;
    case TkEarthGrasp:
        for(int j=0;j<5;++j)for(int digit=-1;digit<=1;++digit){
            const P3 d=around(j*tau/5+digit*.11f);
            trace(5,[&](float t) {
                dot(foot+d*(radius*(.66f-.11f*t*t))+up*(t*(digit?1.39f:1.74f)),
                    -d*3.7f+up*(2.2f-t*2.f),t>.72f?ivory:iron,.218f,510,int(t*154));
            });
        }
        break;
    case TkStoneskin:
        for(int j=0;j<7;++j)for(int h=0;h<4;++h){
            const P3 d=around((j+.5f*(h&1))*tau/7);
            dot(foot+d*1.13f+up*(.26f+h*.45f),-d*.99f+up*.53f,(h+j)%3?iron:hot,.364f,534,h*72);
            dot(foot+d*1.48f,up*(2.85f+h*.72f)-d*1.4f,iron,.137f,438,h*58,nfx::Spark);
        }
        break;
    case TkBastionRune:
        for(int j=0;j<6;++j){
            const P3 d=around(j*tau/6),along=around(j*tau/6+pi*.5f);
            const P3 p=foot+d*2.84f;
            line(p-along*.58f,p+along*.58f,up*1.69f,hot,5,.181f,600);
            line(p,p+up*1.42f,up*1.69f,core,6,.182f,582,75,109);
        }
        break;
    case TkForesight:
        for(int sign:{-1,1})trace(16,[&](float t){
            const P3 p=chest+up*1.58f+side*((t-.5f)*2.48f)+up*(sign*.52f*std::sin(t*pi));
            dot(p,up*.42f,hot,.151f,633,int(t*162));
        });
        line(chest+up*1.22f,chest+up*1.94f,up*.42f,gold,6,.176f,610,143);
        break;
    case TkMendingRune:
        for(int j=0;j<4;++j){
            const auto d=around(j*pi*.5f),arm=around(j*pi*.5f+pi*.5f);
            line(foot+d*.33f,foot+d*1.94f,up*1.48f,hot,8,.153f,580,j*40,120);
            line(foot+d*1.62f-arm*.48f,foot+d*1.62f+arm*.48f,up*1.48f,core,5,.156f,622,136+j*40);
        }
        break;
    case TkStarfall:
        for(int j=0;j<5;++j){
            const P3 d=around(j*tau/5);
            const auto p=base+up*(5.f+j*.58f)+d*(radius*.78f);
            line(p,p+up*1.71f-d*.42f,-up*5.61f,core,7,.15f,414,j*31);
            dot(p,-up*5.71f,hot,.32f,463,j*31);
        }
        break;
    default:return false;
    }
    return true;
}
