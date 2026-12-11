namespace school_draw {
using V=binding::V;
using Color=plasma::Vector<4,float>;
using Matrix=plasma::Matrix<float>;
struct Brush {
    Sprite *unit;CubeShader *shader;
    const Matrix &view,&projection;
    const Color &tint;
    void stroke(const V &start,const V &end,float width,float depth,const Color &color)const {
        const V d=end-start;const float length=d.length();
        if(length<.004f || width<.005f || depth<.005f)return;
        Matrix m;m.identity();m.translate(start);
        m.rotateZ(std::atan2(-d[0],d[1])*57.29578f);
        m.rotateX(std::atan2(d[2],std::hypot(d[0],d[1]))*57.29578f);
        m.scale(width,length,depth);m.translate(-.5f,0,-.5f);
        shader->setMatrices(m,view,projection);shader->setMaterialColor(color*tint);unit->draw();
    }
};
const V up(0,0,1);
void vine(const Brush &b,const binding::Pose &p,const V &soil,const V &feet,const V &side,
          float height,float radius,float rise,float shed) {
    const bool runner=p.kind==schools::RunningSnare;
    const Color bark(.31f,.205f,.105f,1),tip(.48f,.50f,.19f,1),leaf(.43f,.75f,.17f,1);
    if(p.grounded && !runner) {
        const V nock=soil-p.heading*(.49f+.16f*shed)+up*(.34f-.19f*shed);
        b.stroke(soil,nock,.041f,.044f,bark);
        b.stroke(nock,nock+p.heading*.14f+side*.063f,.073f*(1.f-shed),.042f,{.77f,.74f,.51f,1});
        b.stroke(nock,nock+p.heading*.14f-side*.063f,.073f*(1.f-shed),.042f,{.77f,.74f,.51f,1});
    }
    for(int branch=0;branch<2;++branch) {
        V last=soil+side*(branch?-.19f:.25f);
        const int bends=branch?6:8;
        for(int j=1;j<=bends;++j) {
            const float t=float(j)/bends,previous=float(j-1)/bends;
            if(rise<previous)break;
            const float turn=(branch?-1.f:1.f)*(t*(runner?3.8f:5.4f))+(branch?3.3f:.35f);
            const float h=height*t*(branch?.67f:runner?.73f:.97f);
            V to=feet+(side*std::cos(turn)+p.heading*std::sin(turn))*radius*(1.f-.24f*t)+up*h;
            to+=side*((branch?-1.f:1.f)*shed*(.16f+.39f*t))-up*(shed*shed*(.25f+h*.56f));
            const float grown=binding::clamp01((rise-previous)*bends);
            const V end=last+(to-last)*grown;
            const float thick=(branch?.11f:.145f)*(.75f+radius*.35f)*(1.f-.36f*t)*(1.f-.72f*shed);
            b.stroke(last,end,thick,thick,j==bends?tip:bark);
            if(j%2==0 && grown>.85f) {
                const V shoot=side*(std::cos(turn)*(.27f+.10f*t))+p.heading*(.18f*std::sin(turn))+up*.13f;
                const V root=end+side*(shed*.22f*(branch?-1.f:1.f))-up*(shed*shed*.39f);
                b.stroke(root,root+shoot,.10f*(1.f-.70f*shed),.053f,leaf);
                b.stroke(root+shoot*.48f,root+shoot+up*.11f,.12f*(1.f-.7f*shed),.044f,leaf);
            }
            last=to;
        }
    }
}
void jaws(const Brush &b,const binding::Pose &p,const V &feet,const V &side,float height,float radius,float close,float shed,float age) {
    const bool cold=p.kind==schools::RimeBind,guide=p.kind==schools::GuidingRune;
    const Color outside=guide?Color(.26f,.65f,.50f,1):cold?Color(.22f,.62f,.80f,1):Color(.57f,.15f,.055f,1);
    const Color edge=guide?Color(.74f,.96f,.72f,1):cold?Color(.70f,.94f,.98f,1):Color(1.f,.54f,.10f,1);
    const float jaw=(std::max)(.20f,radius*.42f);
    for(int hand:{-1,1}) {
        const float sign=float(hand);
        const V outward=side*sign;
        const V centre=feet+up*(height*(hand<0?.69f:.43f));
        const V outer=centre+outward*(radius*(1.36f+.75f*(1.f-close))+.63f*shed)+
            p.heading*((hand<0?-.13f:.16f)*radius)+up*(sign*height*(.12f*(1.f-close)+.22f*shed));
        const V elbow=outer+up*(sign*height*.24f)-outward*.12f;
        const V tooth=elbow-outward*(radius*(cold?.82f:.70f))-
            up*(sign*height*(cold?.21f:.11f));
        b.stroke(outer,elbow,jaw*.86f,jaw*(1.f-shed*.88f),outside);
        b.stroke(elbow,tooth,jaw*.93f,jaw*(1.f-shed*.88f),outside);
        b.stroke(elbow-up*(sign*.06f),tooth-up*(sign*.06f),jaw*.54f,.09f*(1.f-.86f*shed),edge);
        if(cold) {
            const V shard=outer+up*(sign*.08f);
            b.stroke(shard,shard-outward*(radius*.37f)-up*(sign*height*.18f),jaw*.45f,.10f*(1.f-.86f*shed),edge);
        }
        if(age>.18f && age<.57f) {
            const float flash=std::sin((age-.18f)*8.05f);
            const V glint=tooth-outward*(.07f+.12f*flash);
            b.stroke(glint,glint+up*(.11f+.11f*flash),.13f*flash,.10f*flash,edge);
        }
    }
}
void tether(const Brush &b,World &w,const binding::Pose &p,const V &anchor,const V &side,float radius,float close,float shed) {
    if(!p.grounded)return;
    const Color shadow(.105f,.058f,.16f,1),rim(.29f,.14f,.39f,1);
    V previous=anchor;
    for(int i=0;i<3;++i) {
        const float reach=(.46f+i*.97f)*(1.f-.4f*shed)+.53f*shed;
        const float along=(1.f-binding::smooth(close))*1.1f+reach;
        const auto pt=p.anchor-binding::P(p.heading*along);
        const auto cell=toBlock(pt);
        bool supported=false;int z=cell[2];
        for(int top=z+1;top>=cell[2]-3;--top)if(w.getBlock(cell[0],cell[1],top,nullptr).isSolid()) {
            if(!w.getBlock(cell[0],cell[1],top+1,nullptr).isSolid()){supported=true;z=top+1;}break;
        }
        if(!supported)break;
        V point=anchor-p.heading*along;point[2]=float(z)+.044f+.017f*i;
        if(std::abs(point[2]-previous[2])>1.15f)break;
        const float width=(radius*.84f+.16f)*(1.f-.17f*i)*(1.f-.87f*shed);
        const float remaining=binding::smooth(close*2.f-float(i)*.22f);
        const V end=point-p.heading*(.57f*remaining);
        b.stroke(point,end,width,.034f,shadow);
        b.stroke(point+side*width*.24f,end+side*width*.24f-p.heading*.14f,width*.48f,.028f,rim);
        if(shed<.3f)b.stroke(previous,point,.055f,.030f,shadow);
        previous=end;
    }
    if(shed>0)for(int i=0;i<3;++i) {
        const V chip=anchor+p.heading*(shed*(1.3f+i*.46f))+side*((i-1)*.12f)+up*(.12f+std::sin(shed*3.14f)*(.22f+i*.17f));
        b.stroke(chip,chip+p.heading*.10f+up*.14f,.10f*(1.f-shed),.075f,rim);
    }
}
void draw(World &w,Creature &actor,const binding::Pose &p,Sprite *unit,CubeShader *shader,
          const Matrix &view,const Matrix &projection,const Fixed &ox,const Fixed &oy,const Color &tint) {
    if(!p.visible(unsigned(w.getClock())) || !unit || !shader)return;
    Brush brush{unit,shader,view,projection,tint};
    const V side(p.heading[1],-p.heading[0],0);
    const V anchor(float(p.anchor[0]+ox),float(p.anchor[1]+oy),float(p.anchor[2]));
    const auto &position=actor.m_drawnPosition;
    const V body(float(position[0]+ox),float(position[1]+oy),float(position[2]));
    const float age=float(unsigned(w.getClock())-p.start),t=binding::clamp01(age/p.duration);
    const bool plant=p.kind==schools::Entangle || p.kind==schools::RunningSnare;
    const Color signal=plant?Color(.45f,.62f,.21f,1):p.kind==schools::CinderBind?Color(.98f,.44f,.12f,1):
        p.kind==schools::ShadowBind?Color(.39f,.19f,.50f,1):Color(.51f,.86f,.89f,1);
    if(p.phase==binding::Spent) {
        for(int i=0;i<3;++i) {
            const V at=anchor+p.heading*((i-1)*.18f+t*(.26f+i*.21f))+side*((i-1)*t*.31f)+up*(.07f+std::sin(t*3.14f)*(.17f+.11f*i));
            brush.stroke(at,at-p.heading*.16f+up*.06f,.074f*(1.f-t),.065f,signal);
        }
    } else if(p.phase==binding::Draw) {
        const float pull=binding::smooth(t);
        const auto &rig=actor.m_animationState;
        const V hand=rig.m_hasSpriteUpdate && rig.m_handsSprite?
            rig.m_rightHandMatrix*V(rig.m_handsSprite->sizeX()*.5f,rig.m_handsSprite->sizeY()*.5f,rig.m_handsSprite->sizeZ()*.56f):
            body+p.heading*(.28f+.27f*pull)+side*.31f+up*.17f;
        brush.stroke(hand,hand+p.heading*(.13f+.32f*pull),(.07f+.03f*pull),.06f,signal);
        if(!plant)brush.stroke(hand+side*(.22f-.11f*pull),hand-side*.05f+up*(.16f+.08f*pull),.074f,.064f,signal);
    } else {
        const auto &size=actor.m_entityData.appearance.size;
        const float height=(std::clamp)(size[2],.7f,6.5f),radius=(std::clamp)((std::max)(size[0],size[1])*.52f,.32f,2.2f);
        const V feet=body-up*(height*.5f);
        const float close=binding::smooth(age/305.f),shed=binding::smooth((age-p.duration)/binding::Shedding);
        if(plant)vine(brush,p,p.grounded && (anchor-feet).squaredLength()<36.f?anchor:feet,feet,side,height,radius,close,shed);
        else if(p.kind==schools::ShadowBind) {
            const V heel=feet-p.heading*(radius*.38f);
            const V tug=heel-p.heading*(.42f+.28f*close)+up*.06f;
            brush.stroke(heel,tug,radius*.26f*(1.f-shed),.073f,{.20f,.095f,.29f,1});
            if(p.grounded && (tug-anchor).squaredLength()<30.f)
                brush.stroke(tug,anchor,radius*.14f*(1.f-shed),.038f,{.15f,.073f,.22f,1});
            tether(brush,w,p,anchor,side,radius,close,shed);
        }
        else jaws(brush,p,feet,side,height,radius,close,shed,age*.001f);
    }
    shader->setMaterialColor(tint);
}
}
