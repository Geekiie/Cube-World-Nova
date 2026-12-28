// Alternate opening pages for the two inn visitors. The runner reads the
// real daily postings. Selection, signing up, accepting and reporting back
// all use the existing host-side paper and party checks.
if(talk.runner && talk.page==PageMain) {
    int pick=-1;
    if(it!=boards.end()) {
        const unsigned salt=wollay::landHash(unsigned(g.m_world.m_day),talk.townX,talk.townY);
        for(int i=0;i<guild::NoticeCount;++i) {
            int slot=int((salt%guild::NoticeCount+i)%guild::NoticeCount);
            const Paper &p=it->second.papers[slot];
            if(!p.valid || !p.e.layer ||
               (state(p.e)&(guild::NoticeYours|guild::NoticeLocked|guild::NoticeDoneToday|64)))continue;
            pick=slot;break;
        }
    }
    ui.body=ready?L"Back already? I'll take those reports to the hall.":
        pick>=0?L"Just came from the hall. This one caught my eye on the way out.":
                L"Have a seat. I bring the day's jobs over with my breakfast.";
    if(!member())add(ChoiceJoin,L"Join the guild",L"Free",true)->glyph=pixel_art::Crest;
    if(ready)add(ChoiceHandIn,L"Hand in work",std::to_wstring(ready)+L" ready",true)->glyph=pixel_art::Pouch;
    if(pick>=0)paper(pick,it->second.papers[pick]);
    add(ChoiceBoard,L"See all local jobs",L"")->glyph=pixel_art::Scroll;
    add(ChoiceLeave,L"Leave",L"")->glyph=pixel_art::Door;
    return;
}
if(talk.diceHost) {
    using Dice=tavern::Dice;
    auto &match=talk.match;
    const auto now=GetTickCount64();
    match.respond(now);
    ui.badge=nullptr;
    const std::wstring who=match.actor?L"House":L"You";
    if(match.winner>=0)ui.body=match.winner?L"House wins. Fancy another round?":L"You win! Best throw I've seen all night.";
    else if(match.beat==Dice::Invite)
        ui.body=L"First to 20 wins. Roll to build a pot. Bank it to pass the die. Roll a one and lose this turn's pot.";
    else if(match.beat==Dice::Lost)ui.body=who+L" rolled a one. Lost "+std::to_wstring(match.amount)+L" points.";
    else if(match.beat==Dice::Saved)ui.body=who+L" banked "+std::to_wstring(match.amount)+L" points.";
    else ui.body=who+L" rolled "+std::to_wstring(match.last)+L". The pot is "+std::to_wstring(match.turn)+L".";
    ui.extra=[](float x,float y,float width,int pass) {
        const float k=skin::K(),height=46.f*k;
        const auto &m=talk.match;
        if(pass==1) {
            skin::rounded({x,y,width,height},skin::kr(4),skin::rgba(.06f,.13f,.11f,.85f));
            float mid=x+width*.5f;
            skin::rounded({mid-14*k,y+9*k,28*k,28*k},skin::kr(3),skin::rgba(.86f,.82f,.69f,1.f));
            auto dot=[&](int u,int v) {
                skin::fill(mid+(u*8-2)*k,y+(21+v*8)*k,4*k,4*k,skin::rgba(.16f,.12f,.10f,1.f));
            };
            const int n=m.last?m.last:6;
            if(n&1)dot(0,0);
            if(n>=2){dot(-1,-1);dot(1,1);}
            if(n>=4){dot(1,-1);dot(-1,1);}
            if(n==6){dot(-1,0);dot(1,0);}
        } else if(pass==2) {
            for(int i=0;i<2;++i) {
                const float cx=x+width*(i?.77f:.23f);
                skin::text(i?L"House":L"You",cx,y+14*k,9*k,
                           (m.winner<0?m.side:m.winner)==i?skin::pal::good:skin::pal::muted,1,true,2.f);
                skin::text(std::to_wstring(m.bank[i])+L" / 20",cx,y+31*k,11*k,skin::pal::ink,1,true,2.f);
            }
        }
        return height;
    };
    if(match.winner>=0)add(ChoiceAgain,L"Play again",L"",true);
    else {
        add(ChoiceRoll,match.side?L"House rolling...":L"Roll",L"",true,!match.side);
        add(ChoiceBank,L"Bank points",std::to_wstring(match.turn),false,!match.side && match.turn>0);
    }
    add(ChoiceLeave,L"Leave table",L"")->glyph=pixel_art::Door;
    return;
}
