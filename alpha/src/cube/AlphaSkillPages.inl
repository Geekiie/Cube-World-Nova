// Included inside skill_view. The original 300 x 460 PLX window owns the frame.
// Preserve the specialization row, four ability keys and three travel pairs.
// Extend it with a second, adjacent sheet, sharing the full book's hit
// records, pending ranks, tooltips, assignment, save and payment code.
static constexpr int travelNodes[]={40,42,30,32,31,34};

// These are Alpha's own specialization, parent skill and child skill nodes,
// including the original frames, number labels and connecting arrows.
void prepareAlphaButtons(GameController &g)
{
    auto &v=view();
    if (!v.wasOpen) { opened(g); v.wasOpen=true; }
    auto &me=*g.m_player;
    auto *panel=g.m_skillPanel->widget();
    const float x=panel->viewX()+50.f, y=panel->viewY()+70.f;
    auto bind=[&](plasma::Node *button,float cx,float cy,plasma::Texture *icon,bool lit) {
        auto *t=button->transformation();
        t->m_translation=plasma::Vector<2,float>(cx,cy)-t->m_pivot.value();
        t->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
        button->setVisible(true);
        const bool hot=button->widget()->isPointerOver();
        button->findNode(L"frame")->display()->setFillColor(plasma::Vector<4,float>(hot?0.f:1.f,1.f,1.f,1.f));
        auto *mesh=static_cast<plasma::SmoothMeshShape *>(button->getShape());
        mesh->m_texture=icon?icon->id():-1;
        mesh->m_textureSaturation=lit?1.f:0.f;
        mesh->updateDrawingTextures();
    };
    for(int i=0;i<PlayerSpecializationCount;++i) {
        auto *image=g.m_specializationIcons[{me.m_entityData.classType,i}];
        if(!image)image=icon(g,treeGlyph(TreeSpecA+i,me.m_entityData.classType),treeTone(TreeSpecA+i,me.m_entityData.classType));
        bind(g.m_specializationButtons[i],x+70*i,y,image,i==me.m_entityData.specialization);
    }
    int current[SlotCount]; keys(me,current);
    for(int i=0;i<SlotCount;++i) {
        auto *button=g.m_skillButtons[SkillClassAbilityFirst+i];
        auto *n=nodeForAbility(me,current[i]);
        bind(button,x+55*i,y+80,abilityTexture(g,current[i]),true);
        button->setText(n?std::to_wstring(v.pending[n->id]):L"");
    }
    for(int i=0;i<6;++i) {
        auto *button=g.m_skillButtons[i];
        const auto &n=*node(travelNodes[i]);
        bind(button,x+55*(i%2),y+140+60*(i/2),g.m_skillIcons[i],v.pending[n.id] || blocked(me,v.pending,n)==Open);
        button->setText(std::to_wstring(v.pending[n.id]));
    }
}

static plasma::Texture *alphaTravelIcon(GameController &g, const Node &n)
{
    switch (n.id) {
    case 40: return g.m_skillIcons[SkillPetTaming];
    case 42: return g.m_skillIcons[SkillPetRiding];
    case 30: return g.m_skillIcons[SkillClimbing];
    case 32: return g.m_skillIcons[SkillHangGliding];
    case 31: return g.m_skillIcons[SkillSwimming];
    case 34: return g.m_skillIcons[SkillBoatDriving];
    default: return nullptr;
    }
}
static void alphaPlate(const skin::Rect &q, bool over, bool open, int rank, int committed, bool ultimate)
{
    using namespace skin::vanilla;
    const auto frame = over || rank > committed ? tone::cyan : rank ? tone::green :
                       open ? tone::white : skin::rgba(.50f,.50f,.50f,1.f);
    if (ultimate) box(skin::grow(q, 3.f*skin::K()), tone::darkGlass, skin::pal::gold, 1.f, 1.f);
    box(q, tone::darkGlass, frame);
}

static void drawAlphaBook(GameController &g, Creature &me, Book &b, View &v,
                          const alpha_layout::BookLayout &page, const Node *&hoveredNode, skin::Rect &focusRect)
{
    const float x=page.x, y=page.y, k=page.k;
    const bool native=k==1.f;
    const int cls=me.m_entityData.classType, spec=me.m_entityData.specialization;
    const int tree=treeOf(v.tab), chosen=specOfTab(v.tab);
    const bool other=chosen>=0 && chosen!=spec;
    const auto white=skin::vanilla::tone::white, cyan=skin::vanilla::tone::cyan, green=skin::vanilla::tone::green;
    auto rect=[&](float dx,float dy,float w,float h) { return skin::Rect{x+dx*k,y+dy*k,w*k,h*k}; };
    auto label=[&](skin::Rect r,const std::wstring &t,bool selected=false,float size=10.f) {
        size=skin::fitSize(t,size,r.w-4*k);
        skin::text(t,r.cx(),r.cy()+size*.35f*k,size,inside(g,r)?cyan:selected?green:white,1,true,2.f);
    };
    v.box=rect(0,0,300,460);
    v.canvas={page.treeX,y,350*k,460*k};
    v.nodes.clear();
    v.hovered=0;
    v.hoveredTab=-1;
    for(auto &r:v.tabs) r={};
    v.resetTree=v.resetAll=v.choose=v.ok={};
    if(!native) skin::card(v.box,0,0);
    skin::card(v.canvas,0,0);
    skin::flush(true,true);
    auto picture=[&](skin::Rect q,plasma::Texture *tex,bool lit) {
        skin::well(q,inside(g,q),0,false);
        skin::flush(true,true);
        if(tex) skin::image(tex,q.x+3*k,q.y+3*k,q.w-6*k,q.h-6*k,lit?1.f:.4f);
    };
    skin::text(L"Skills",x+15*k,y+25*k,12,white,0,true,3.f);
    const auto points=L"Points "+std::to_wstring(classSpent(v.pending,cls,spec))+L"/"+std::to_wstring(classEarned(me));
    skin::text(points,x+285*k,y+25*k,skin::fitSize(points,10.f,180*k),white,2,true,2.f);
    for(int i=0;i<specCount(cls);++i) {
        const int tab=TreeSpecA+i;
        auto &r=v.tabs[tab];
        r=rect(25+70*i,45,50,50);
        if(!native || i>=PlayerSpecializationCount) {
            auto *image=g.m_specializationIcons[{cls,i}];
            if(!image) image=icon(g,treeGlyph(tab,cls),treeTone(tab,cls));
            picture(r,image,spec==i);
        }
        label(rect(16+70*i,97,68,19),specName(cls,i),spec==i,9);
        r.y-=2*k; r.h=74*k;
        if(inside(g,r)) v.hoveredTab=tab;
    }
    int current[SlotCount]; keys(me,current);
    for(int i=0;i<SlotCount;++i) {
        auto &q=v.keyRects[i];
        q=rect(30+55*i,130,40,40);
        if(!native) picture(q,abilityTexture(g,current[i]),true);
        skin::text(keyName(i),q.x+k,q.y+7*k,8,white,0,true,2.f);
    }
    for(int i=0;i<2;++i) {
        auto &r=v.kits[i];
        r=rect(244,127+23*i,46,22);
        label(r,i?L"Set II":L"Set I",bool(i)==b.secondSet,9);
    }
    int line=0;
    for(int t=0;t<TreeCount;++t) {
        if(t!=TreeClass && !general(t)) continue;
        auto &r=v.tabs[t];
        r=rect(138,184+24*line++,154,23);
        std::wstring name=treeName(t,cls);
        const int spare=available(me,v.pending,t);
        if(spare>0) name+=L" +"+std::to_wstring(spare);
        label(r,name,t==tree);
        if(inside(g,r)) v.hoveredTab=t;
    }
    auto show=[&](const Node &n,skin::Rect q,bool shortcut) {
        const bool hot=v.focused?v.focused==n.id:inside(g,q);
        if(hot) { hoveredNode=&n; v.hovered=n.id; focusRect=q; }
        v.nodes.push_back({q,n.id});
        if(shortcut && native) return;
        const bool preview=other && !shortcut;
        const int rank=preview?0:v.pending[n.id];
        const bool open=!preview && blocked(me,v.pending,n)==Open;
        alphaPlate(q,hot,open,rank,b.ranks[n.id],ultimateNode(n));
        skin::flush(true,true);
        auto *tex=alphaTravelIcon(g,n);
        if(!tex) tex=nodeIcon(g,n,preview?chosen:spec);
        if(tex) skin::image(tex,q.x+2*k,q.y+2*k,q.w-4*k,q.h-4*k,rank||open?1.f:.45f);
        const auto number=std::to_wstring(rank);
        skin::text(number,q.r(),q.b(),skin::fitSize(number,9.f,q.w),rank>b.ranks[n.id]?green:white,2,true,2.f);
    };
    for(int i=0;i<6;++i)
        show(*node(travelNodes[i]),rect(30+55*(i%2),190+60*(i/2),40,40),true);
    const bool note=!v.note.empty() && GetTickCount64()-v.noteAt<3500;
    const auto hints=dialog_menu::wrapText(note?v.note:gamepad::hint(L"Click to train. Drag a skill to a key.",L"Press A to train. Hold A to assign."),9,274*k,2);
    for(size_t i=0;i<hints.size();++i)
        skin::text(hints[i],x+150*k,y+(368+14*i)*k,9,note?skin::pal::gold:white,1,true,2.f);
    if(b.notice) {
        v.ok=rect(10,391,210,26);
        label(v.ok,L"Class points returned   OK",true,9);
    }
    v.close=rect(220,391,70,26);
    v.learn=rect(50,425,100,30);
    v.undo=rect(150,425,100,30);
    label(v.close,L"Close",false,9);
    label(v.learn,L"Learn",changed(b),12);
    label(v.undo,L"Cancel",false,12);

    // One native-sized companion panel, with all tiers in view at once.
    const int spent=other?0:treeSpent(v.pending,tree,cls,spec);
    const std::wstring title=treeName(tree,cls);
    skin::text(title,page.treeX+15*k,y+25*k,skin::fitSize(title,12.f,320*k),white,0,true,3.f);
    std::wstring sub=std::to_wstring(spent)+L" spent   "+std::to_wstring(available(me,v.pending,tree))+L" free";
    if(general(tree)) sub+=L"   Practice "+std::to_wstring(int(100*practiceProgress(b.xp[tree-TreeSurvival])))+L"%";
    else sub+=L"   Level "+std::to_wstring(me.m_entityData.level);
    skin::text(sub,page.treeX+15*k,y+42*k,skin::fitSize(sub,9.f,320*k),white,0,true,2.f);
    for(int row=0;row<tierRows(tree);++row) {
        const float cy=page.nodeY(row)+16*k;
        const bool unlocked=!other && treeSpent(v.pending,tree,cls,spec,row)>=tierNeed(tree,row) &&
                            (general(tree) || me.m_entityData.level>=tierLevel(row));
        const auto ink=unlocked?white:skin::pal::muted;
        skin::text(std::to_wstring(tierNeed(tree,row))+L" pts",page.treeX+12*k,cy+(general(tree)?3:-2)*k,8,ink,0,true,2.f);
        if(!general(tree)) skin::text(L"Lv "+std::to_wstring(tierLevel(row)),page.treeX+12*k,cy+10*k,8,ink,0,true,2.f);
    }
    auto position=[&](const Node &n) { return skin::Rect{page.nodeX(n.col),page.nodeY(n.row),32*k,32*k}; };
    int count=0;
    const Node *all=catalog(count);
    for(int i=0;i<count;++i) {
        const auto &n=all[i];
        if(n.tree!=tree || !shown(n,cls) || !n.need) continue;
        const Node *parent=node(n.need);
        if(!parent || parent->tree!=tree || !shown(*parent,cls)) continue;
        const auto a=position(*parent), z=position(n);
        const auto ink=!other && v.pending[n.need]>=needed(n)?green:skin::rgba(.45f,.45f,.45f);
        const float bend=z.y-6*k;
        skin::fill(a.cx(),a.b(),2*k,bend-a.b()+k,ink);
        skin::fill((std::min)(a.cx(),z.cx()),bend,std::fabs(z.cx()-a.cx())+2*k,2*k,ink);
        skin::fill(z.cx(),bend,2*k,6*k,ink);
    }
    for(int i=0;i<count;++i)
        if(all[i].tree==tree && shown(all[i],cls)) show(all[i],position(all[i]),false);
    auto action=[&](float u,float w) { return skin::Rect{page.treeX+u*k,y+396*k,w*k,26*k}; };
    if(other) {
        v.choose=action(15,320);
        label(v.choose,v.confirm==3?L"Confirm change":std::wstring(L"Become a ")+specName(cls,chosen));
        if(int cost=specializationCost(me)) skin::coins(cost,v.choose.r()-4*k,y+439*k,8,true);
    } else {
        v.resetTree=action(15,155);
        v.resetAll=action(180,155);
        label(v.resetTree,v.confirm==1?L"Confirm reset":L"Unlearn tree");
        label(v.resetAll,v.confirm==2?L"Confirm reset":L"Unlearn all");
        const int tp=treeSpent(b.ranks,tree,cls,spec), ap=pointsSpent(b.ranks,cls,spec);
        if(tp) skin::coins(unlearnCost(me,tp),v.resetTree.r()-4*k,y+439*k,8,true);
        if(ap) skin::coins(unlearnCost(me,ap),v.resetAll.r()-4*k,y+439*k,8,true);
    }
}
