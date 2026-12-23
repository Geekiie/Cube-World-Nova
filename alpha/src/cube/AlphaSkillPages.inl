// Included inside skill_view. The original 300 x 460 PLX window owns the frame.
// Preserve the specialization row, four ability keys and three travel pairs.
// Open one tree at a time in that same window, sharing the full book's hit
// records, pending ranks, tooltips, assignment, save and payment code.
static constexpr int travelNodes[]={40,42,30,32,31,34};

// These are Alpha's own specialization, parent skill and child skill nodes,
// including the original frames, number labels and connecting arrows.
void prepareAlphaButtons(GameController &g)
{
    auto &v=view();
    if (!v.wasOpen) { opened(g); v.wasOpen=true; }
    if (!v.overview) return;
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

static void drawAlphaBook(GameController &g, Creature &me, Book &b, View &v,
                          const Node *&hoveredNode, skin::Rect &focusRect)
{
    auto *panel = g.m_skillPanel->widget();
    const float x = panel->viewX(), y = panel->viewY();
    const int cls = me.m_entityData.classType, spec = me.m_entityData.specialization;
    const int tree = treeOf(v.tab), chosen = specOfTab(v.tab);
    const bool other = chosen >= 0 && chosen != spec;
    const auto white=skin::rgba(1,1,1), cyan=skin::rgba(.2f,1,1), green=skin::rgba(.4f,1,.35f);
    v.box = {x,y,300,460};
    v.canvas = v.box;
    v.nodes.clear();
    v.hovered=0; v.hoveredTab=-1;
    for (auto &r:v.tabs) r={};
    v.home=v.resetTree=v.resetAll=v.choose=v.ok={};
    auto label=[&](skin::Rect r, std::wstring text, bool selected=false, float size=10.f) {
        const float w=skin::textWidth(text,size);
        if(w>r.w-4) size*=(r.w-4)/w;
        skin::text(text,r.cx(),r.cy()+size*.35f,size,inside(g,r)?cyan:selected?green:white,1,true,2.f);
    };
    auto picture=[&](skin::Rect q,plasma::Texture *t,bool lit,bool focus) {
        skin::well(q,focus,0,false);
        skin::flush(true,true);
        if(t) skin::image(t,q.x+3,q.y+3,q.w-6,q.h-6,lit?1.f:.4f);
    };
    auto show=[&](const Node &n, skin::Rect q, plasma::Texture *image) {
        const int rank=v.pending[n.id];
        const bool hot=v.focused?v.focused==n.id:inside(g,q);
        if (hot) {hoveredNode=&n; v.hovered=n.id; focusRect=q;}
        v.nodes.push_back({q,n.id});
        if(v.overview) return; // native home-page buttons were drawn by Plasma
        picture(q,image,rank || blocked(me,v.pending,n)==Open,hot);
        skin::text(std::to_wstring(rank),q.r(),q.b(),9,
                   rank>b.ranks[n.id]?green:white,2,true,2.f);
    };
    auto pointText=[&](int t) {
        int total=general(t)?generalEarned(me,t):classEarned(me);
        return L"Points "+std::to_wstring(total-available(me,v.pending,t))+L"/"+std::to_wstring(total);
    };
    skin::text(L"Skills",x+15,y+25,12,white,0,true,3.f);
    if(v.overview) skin::text(pointText(tree),x+15,y+45,10,white,0,true,2.f);
    else skin::text(pointText(tree),x+285,y+25,10,white,2,true,2.f);
    if (v.overview) {
        for (int i=0; i<specCount(cls); ++i) {
            const int tab=TreeSpecA+i;
            auto &r=v.tabs[tab];
            r={x+25+70*i,y+45,50,50};
            auto *image=g.m_specializationIcons[{cls,i}];
            if(!image)image=icon(g,treeGlyph(tab,cls),treeTone(tab,cls));
            if(i>=PlayerSpecializationCount) picture(r,image,spec==i,inside(g,r));
            label({r.x-9,r.b()+1,68,18},specName(cls,i),spec==i,9);
        }
        const int skills[]={SkillPetTaming,SkillPetRiding,SkillClimbing,SkillHangGliding,SkillSwimming,SkillBoatDriving};
        for(int i=0;i<6;++i)
            show(*node(travelNodes[i]),{x+30+55*(i%2),y+190+60*(i/2),40,40},g.m_skillIcons[skills[i]]);
        int row=0;
        for (int t=0; t<TreeCount; ++t) {
            if (t!=TreeClass && !general(t)) continue;
            auto &r=v.tabs[t];
            r={x+138,y+185+row++*24,154,23};
            std::wstring name=treeName(t,cls);
            const int spare=available(me,v.pending,t);
            if (spare>0) name+=L" +"+std::to_wstring(spare);
            label(r,name,t==TreeClass);
        }
    } else {
        v.home={x+6,y+29,64,24};
        label(v.home,L"< Skills");
        label({x+72,y+29,220,24},treeName(tree,cls),true);
        auto position=[&](const Node &n) {
            return skin::Rect{x+24+55*n.col,y+58+36*n.row,31,31};
        };
        int count=0;
        const Node *all=catalog(count);
        for(int i=0;i<count;++i) {
            const auto &n=all[i];
            if(!shown(n,cls) || n.tree!=tree || !n.need) continue;
            const Node *parent=node(n.need);
            if(!parent)continue;
            const auto a=position(*parent), z=position(n);
            const auto ink=v.pending[n.need]>=needed(n)?green:skin::rgba(.45f,.45f,.45f);
            const float bend=z.y-3.f;
            skin::fill(a.cx(),a.b(),2,bend-a.b()+1,ink);
            skin::fill((std::min)(a.cx(),z.cx()),bend,std::fabs(z.cx()-a.cx())+2,2,ink);
            skin::fill(z.cx(),bend,2,3,ink);
        }
        for(int i=0;i<count;++i) {
            const auto &n=all[i];
            if(shown(n,cls) && n.tree==tree)
                show(n,position(n),nodeIcon(g,n,other?chosen:spec));
        }
    }
    int current[SlotCount]; keys(me,current);
    for (int i=0;i<SlotCount;++i) {
        auto &q=v.keyRects[i];
        if(v.overview) q={x+30+55*i,y+130,40,40};
        else q={x+20+43*i,y+353,32,32};
        if(!v.overview) picture(q,abilityTexture(g,current[i]),true,inside(g,q));
        skin::text(keyName(i),q.x+1,q.y+7,8,white,0,true,2.f);
    }
    for(int i=0;i<2;++i) {
        auto &q=v.kits[i];
        if(v.overview) q={x+244,y+127+23*i,46,22};
        else q={x+198+44*i,y+357,43,24};
        label(q,i?L"Set II":L"Set I",bool(i)==b.secondSet,9);
    }
    v.learn={x,y+430,150,30}; v.undo={x+150,y+430,150,30};
    if (changed(b)) {
        skin::text(L"Learn",x+100,y+440,12,inside(g,v.learn)?cyan:white,1,true,3.f);
        skin::text(L"Cancel",x+200,y+440,12,inside(g,v.undo)?cyan:white,1,true,3.f);
    }
    v.close={x+240,y+406,55,23};
    label(v.close,L"Close");
    if(b.notice) {
        v.ok={x+6,y+406,229,23};
        label(v.ok,L"Points recalculated    OK",true);
    } else if(other) {
        v.choose={x+6,y+406,229,23};
        label(v.choose,v.confirm==3?L"Confirm change":std::wstring(L"Become a ")+specName(cls,chosen));
    } else {
        v.resetTree={x+6,y+406,115,23}; v.resetAll={x+122,y+406,111,23};
        label(v.resetTree,v.confirm==1?L"Confirm":L"Unlearn tree");
        label(v.resetAll,v.confirm==2?L"Confirm":L"Unlearn all");
    }
    std::wstring hint;
    if(!v.note.empty() && GetTickCount64()-v.noteAt<3500) hint=v.note;
    else if(v.overview) hint=L"Movement   "+pointText(TreeMovement);
    else hint=std::to_wstring(treeSpent(v.pending,tree,cls,spec))+L" in this tree";
    label({x+6,y+386,288,19},hint,false,9);
    skin::flush(true,true);
}
