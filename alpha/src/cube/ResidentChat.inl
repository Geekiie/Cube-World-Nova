// Everyday conversation (2.2.8). Included by WollayResidents.cpp inside namespace wollay.
// Townspeople talk about themselves: a greeting that fits who they are and how well they
// know the traveler, their own work, family, worries and opinions, the weather and season,
// and real local news. Places are named only when somebody actually asks the way.
// Each person's voice is seeded from their town, trade and name, so it never changes.
// FieldSightings.h is included at the top of WollayResidents.cpp.

namespace {
unsigned chatHash(const char *text,unsigned h) {
    for(int i=0;i<16 && text[i];++i)h=(h^unsigned((unsigned char)text[i]))*16777619u;
    return h;
}
int crownChatWork(int tag) {
    const int role=tag&255;
    if(crownHouseTag(tag)) {
        const int job=role-30;
        return job==8?WorkBaker:(job==0 || job==1)?WorkSmith:WorkTrader;
    }
    switch(role) {
    case 20:return WorkWatch;
    case 0:case 1:case 2:case 3:case 5:return WorkRoad;
    case 21:case 22:return WorkTrader;
    case 53:return WorkStable;
    case 33:return WorkSmith;
    case 36:return WorkHerbal;
    case 38:return WorkBaker;
    case 40:return WorkLamp;
    case Provisioner:return WorkTrader;
    case Weaver:return WorkWeaver;
    case Joiner:return WorkWood;
    case Armorer:return WorkSmith;
    case Courier:return WorkStable;
    // 2.2.39: the ring stops' householders (WollayCrown.h ringPurpose, role 70+purpose).
    case 70+RingWeaver:return WorkWeaver;
    case 70+RingJoiner:case 70+RingCooper:return WorkWood;
    case 70+RingHerbs:return WorkHerbal;
    case 70+RingChandler:return WorkTrader;
    case 70+RingNetMender:return WorkFolk;
    default:break;
    }
    if(role>=30 && role<50) {
        static const int groups[]={WorkSmith,WorkFolk,WorkStable,WorkFolk};
        return groups[(role-30)/5];
    }
    return -1;
}
}

ChatVoice chatVoice(const World &w,const Creature &c) {
    ChatVoice v;
    const auto &e=c.m_entityData;
    if(e.hp<=0 || e.hostilityType!=HostilityFriendlyNpc)return v;
    const int tag=e.questZone[2];
    int work=-1;
    bool town=true;
    if(orders::fieldhand(tag))work=WorkGrower;
    else if((tag&0xffff0000)==HouseholdTag) {
        const int trade=tag&255;
        static const int home[]={WorkGrower,WorkWeaver,WorkWood,WorkBaker,WorkStable};
        static const int shops[]={WorkGrower,WorkTrader,WorkHerbal,WorkHerbal,WorkSmith,WorkSmith,WorkWeaver,
            WorkTrader,WorkTrader,WorkInn,WorkTrader}; // 2.2.17: the identifier
        if(trade>=0 && trade<5)work=home[trade];
        else if(settlement::isShop(trade))work=shops[trade-settlement::FarmStall];
        else work=WorkFolk;
    } else if(const int role=wardRole(c);role>=0) {
        static const int ward[]={WorkBaker,WorkSmith,WorkStable,WorkInn,WorkWatch,WorkWood,WorkTrader,WorkRoad,
            WorkRoad,WorkStable,WorkLamp,WorkYoung};
        work=ward[role];
    } else if((tag&~3)==0x43524530) {
        return v; // rescued guild scouts at the inn (WonderNights.inl)
    } else if((tag&0xffff0000)==CrownTravelerTag || crownHouseTag(tag)) {
        work=crownChatWork(tag);
    } else if(portResident(tag)) {
        work=WorkStable;
    } else if(wonders::actor(tag) || tag==omen::Spirit) {
        return v; // wonder walkers and the veil's spirit have their own words (WonderNights.inl)
    } else if(tag==0 || tag==-1 || (e.appearance.appearanceFlags&(1<<AppearanceFlagHasDialog))) {
        // Alpha's own villagers.
        switch(e.classType) {
        case ClassSmith:work=WorkSmith;break;
        case ClassCarpenter:work=WorkWood;break;
        case ClassTailor:work=WorkWeaver;break;
        case ClassInnkeeper:work=WorkInn;break;
        default:work=WorkFolk;break;
        }
        town=false;
    }
    if(work<0)return v;
    v.work=work;
    if(town) {v.townX=e.questZone[0];v.townY=e.questZone[1];}
    else {v.townX=int(e.position[0])/BlocksPerSceneryRecord;v.townY=int(e.position[1])/BlocksPerSceneryRecord;}
    unsigned h=landHash(unsigned(w.m_generationSeed)^0x63686174u,v.townX,v.townY);
    h=chatHash(e.name,h^unsigned(tag&0xffff00ff));
    if(!e.name[0])h^=unsigned(c.m_id)*2654435761u;
    v.key=h*2246822519u;
    v.voice=int((v.key>>11)%ChatVoiceCount);
    // 2.2.11 (the player: "Someone talked to me like they were an old lady, but they were a young male
    // elf"): the voice must suit who is speaking (TownCensus.h voiceFits: the "dear"/"love" kindly
    // voice only from an elder or a grown woman, no gruff youngsters, no shy elders). A voice that
    // does not suit is replaced by one that does, from the same seed, so it never changes.
    v.person=townPerson(w,c);
    if(!census::voiceFits(v.voice,v.person)) {
        int allowed[ChatVoiceCount],n=0;
        for(int k=0;k<ChatVoiceCount;++k) if(census::voiceFits(k,v.person)) allowed[n++]=k;
        if(n) v.voice=allowed[(v.key>>17)%unsigned(n)];
    }
    return v;
}

std::wstring chatGreeting(const World &w,const ChatVoice &v,int acquaintance,const char *traveler,unsigned turn) {
    if(v.voice<0)return {};
    static const wchar_t *const stranger[ChatVoiceCount][2]={
        {L"{T}! Nice to see a new face.",L"Oh, hello there! Passing through?"},
        {L"Hm. {T}.",L"You're not from round here."},
        {L"Oh. Um, hello.",L"Sorry, I didn't see you there."},
        {L"A traveler! Where've you come from, then?",L"Haven't seen you before. Staying long?"},
        {L"Oh, you made me jump. Hello.",L"{T}. Are the roads safe out there?"},
        {L"{T}! You'll have heard of me, I expect.",L"A visitor. You picked the right town."},
        {L"{T}. Lost, or just curious?",L"Another traveler. We get a few."},
        {L"{T}, dear. You look like you've walked a long way.",L"Hello, love. Welcome."}};
    static const wchar_t *const known[ChatVoiceCount][2]={
        {L"You're back! {T}!",L"Oh, it's you again. Good!"},
        {L"You again.",L"{T}. Still about, then."},
        {L"Oh, hello again.",L"It's you. Hello."},
        {L"Back again? What have you been up to?",L"There you are. I wondered where you'd got to."},
        {L"Oh good, you're still in one piece.",L"Back safe? Good."},
        {L"Back for more of my company, eh?",L"My favourite visitor. After me, of course."},
        {L"Can't keep away, can you?",L"You again. Should I start charging?"},
        {L"There you are, dear. Eating properly?",L"Hello again, love."}};
    static const wchar_t *const friendly[ChatVoiceCount][2]={
        {L"{N}! There you are!",L"{N}! Best part of my day."},
        {L"{N}. Good to see you. Don't tell anyone I said so.",L"{N}. Pull up a stool, if you like."},
        {L"Hello, {N}. I hoped you'd come by.",L"Oh, {N}. Hello."},
        {L"{N}! Tell me everything.",L"{N}, at last. What's the news?"},
        {L"{N}! I was starting to fret.",L"{N}, you're back. Thank goodness."},
        {L"{N}! The two finest people in town, together again.",L"{N}! You'll want to hear what I've done."},
        {L"{N}. Back to bother me again.",L"Well, if it isn't {N}."},
        {L"{N}, dear! Come here, let me look at you.",L"{N}, love. You're always welcome."}};
    const bool named=traveler && traveler[0];
    const int level=acquaintance>=2 && named?2:acquaintance>=1?1:0;
    const wchar_t *line=(level==2?friendly:level==1?known:stranger)[v.voice][(v.key>>3^turn)&1];
    const int hour=w.m_time/Hour;
    const wchar_t *time=hour<5 || hour>=21?L"Evening":hour<12?L"Morning":hour<18?L"Afternoon":L"Evening";
    std::wstring out;
    for(const wchar_t *p=line;*p;++p) {
        if(p[0]==L'{' && p[1]==L'T' && p[2]==L'}') {out+=time;p+=2;continue;}
        if(p[0]==L'{' && p[1]==L'N' && p[2]==L'}') {
            for(int i=0;i<16 && traveler[i];++i)out+=wchar_t((unsigned char)traveler[i]);
            p+=2;continue;
        }
        out+=*p;
    }
    return out;
}

namespace {
const wchar_t *weatherTalk(const World &w,const Creature &speaker,const ChatVoice &v,unsigned turn) {
    const unsigned seed=unsigned(w.m_generationSeed);
    const auto s=sky::at(seed,w.m_day,w.m_time);
    const int hour=w.m_time/Hour;
    const auto land=landAt(w.m_generationSeed,int(speaker.m_entityData.position[0]),int(speaker.m_entityData.position[1]),
                           w.m_compactSettlements,w.m_livingGeography).biome;
    auto one=[&](const wchar_t *a,const wchar_t *b){return ((v.key>>7)+turn)&1?b:a;};
    if(s.weather==sky::Weather::Thunder && s.intensity>.2f)
        return one(L"Hear that thunder? It rattled my cups.",L"Storms always roll in of an afternoon here.");
    if(wetHere(w,speaker))
        return one(L"This rain's good for the gardens, at least.",L"Wet again. My boots never dry out.");
    if(s.weather==sky::Weather::Mist)
        return one(L"Thick mist this morning. Couldn't see my own gate.",L"I like a misty morning. Everything goes quiet.");
    if(w.m_livingGeography && wonders::fogStrength(seed,w.m_day,w.m_time)>.3f) // 2.2.39: a fog night
        return one(L"Can't see past my own fence for fog. Stay in tonight.",L"Thick as wool out there. Even the dogs won't go out.");
    if(hour>=21 || hour<5)
        return one(L"Clear night. You can see every star.",L"I like the town at night. Peaceful.");
    if(land==Savanna)
        return one(L"Dry again. The dust gets into everything.",L"Hot one today. Too hot for work, really.");
    if(land==DeadLands)
        return one(L"Grit on the wind again. I've given up sweeping.",L"Grey sky, grey dust. Same as ever out here.");
    if(land==Swamp)
        return one(L"Damp as ever. My bread goes green in two days.",L"The frogs were loud last night. Rain coming, maybe.");
    switch(s.season) {
    case sky::Season::Spring:return one(L"Spring at last. Everything's green again.",L"The birds are back. Noisy, but I missed them.");
    case sky::Season::Summer:return one(L"Long days. I'm tired just thinking about them.",L"Warm one today. Good drying weather.");
    case sky::Season::Autumn:return one(L"Leaves are turning. My favourite time of year.",L"Nights are drawing in. Feels like autumn.");
    default:return one(L"Cold mornings lately. I can see my breath.",L"Winter's slow here. We just wait it out.");
    }
}
}

const wchar_t *chatTopic(const World &w,const Creature &speaker,const ChatVoice &v,int topic,unsigned turn) {
    if(v.voice<0)return nullptr;
    if(topic==TopicWeather)return weatherTalk(w,speaker,v,turn);
    if(topic==TopicLife) {
        static const wchar_t *const life[ChatVoiceCount][6]={
            {L"My sister's expecting this season. I can't stop smiling.",L"Slept like a stone last night. Best in weeks.",
             L"Someone left flowers on my step. I still don't know who.",L"We had a dance in the square last week. My feet still ache.",
             L"I've decided today's a good day. No arguments.",L"[a]My little one said a new word yesterday. It was 'no'."},
            {L"[Y]My knees know rain before the sky does.",L"Neighbour's dog barks all night. I've had words.",
             L"Folk talk too much round here.",L"Never trust anyone who won't sweep their own step.",
             L"My brother owes me six coins. Three years now.",L"[Y]Young ones these days can't tie a proper knot."},
            {L"I'm learning the pipe. I only play when nobody's home.",L"I don't get out much. It's nice, talking.",
             L"[E]There's someone in town I'd like to talk to. I never quite manage it.",L"I keep a little book of pressed leaves. It's silly, really.",
             L"Crowds make me nervous. Market days are the worst.",L"[y]My mother says I should speak up more. I'm trying."},
            {L"The couple two doors down had a row last night. Plates, I think.",L"Somebody's been buying a lot of rope lately. Makes you wonder.",
             L"I saw my neighbour sneaking out before dawn. Again.",L"Who keeps leaving the gate open? I have my ideas.",
             L"A cart came through last week, all covered up. Never said what was in it.",L"I know everyone's business here. Someone has to."},
            {L"[Y]My boy wants to go adventuring. I keep telling him no.",L"Something's been at the hens. Three gone this month.",
             L"The nights feel longer lately. Do you feel it?",L"If the harvest's short again, I don't know what we'll do.",
             L"I heard wolves near the fields last night.",L"My cousin went to the next town days ago. Should be back by now."},
            {L"I once carried a full barrel up the hill. No rest. Ask anyone.",L"Best hands in town, these. Everyone says so.",
             L"[Y]I was a fair fighter in my day. Still am, if it came to it.",L"My stew won the harvest pot two years running.",
             L"[Y]They wanted me on the town council. I said I was too busy.",L"[Y]I could've been an adventurer. Somebody had to keep things running."},
            {L"[Y]My other half says I'm too quiet. I say there's enough talk for both of us.",L"The town meeting ran three hours. We agreed to meet again.",
             L"My cat has more sense than half this street.",L"Every year someone says the well's haunted. Every year it's a frog.",
             L"[m]I tried growing a beard once. The children still laugh.",L"Nothing ever happens here. That's how we like it."},
            {L"Have you eaten? You look thin.",L"[e]My grandchildren visit at the turn of the season. I'm baking already.",
             L"Take care out there. The road's no place after dark.",L"We look after each other here. It's a good place.",
             L"[e]I travelled when I was young. Now I just hear about it.",L"If you ever need a warm meal, just knock."}};
        return census::pick(life[v.voice],6,(v.key+turn)%6u,v.person);
    }
    static const wchar_t *const trade[ChatWorkCount][5]={
        {L"Work, supper, sleep. Same as ever.",L"We're thinking of painting the door. Green, maybe.",
         L"There's always something to mend in a house.",L"A neighbour's teaching me to fish. I'm hopeless.",
         L"It's a good town. Small, but good."},
        {L"The soil's good this year. Dark and crumbly.",L"Slugs got half my lettuce. We're at war.",
         L"You learn patience, growing things. Or you go mad.",L"My grandmother planted by the moon. I think she was right.",
         L"Pumpkins are easy. It's the beans that break your heart."},
        {L"My fingers are sore from the loom. Good sore, mostly.",L"Everyone wants blue this season. I can't dye it fast enough.",
         L"A good stitch is one you never notice.",L"I'm making my aunt a shawl. She'll say it's too bright.",
         L"Moths got into the wool chest. I could cry."},
        {L"Oak's dear this year. I'm making do with ash.",L"A cask that leaks is worse than no cask at all.",
         L"I've had splinters in places you wouldn't believe.",L"Measure twice, cut once. My father said it every day.",
         L"Wood creaks before it breaks. You learn to listen."},
        {L"Up since before dawn. Bread doesn't wait.",L"Flour in my hair, flour in my bed. Flour everywhere.",
         L"My starter's older than some of my customers.",L"Folk grumble at the price of a loaf. They should try making one.",
         L"Nothing beats the smell of the first batch."},
        {L"One of the horses kicked me yesterday. We're not speaking.",L"[Y]My back's not what it was. Too many sacks.",
         L"Animals are easier than people. They tell you what they want.",L"The roads get worse every season. Nobody mends them.",
         L"Hauled twice my weight today. I'll feel it tomorrow."},
        {L"Burned my thumb this morning. Third time this week.",L"Good iron's hard to come by. Folk want miracles from scrap.",
         L"You stop hearing the hammer after a while.",L"A blade's only as good as the hand that holds it.",
         L"My arms ache by supper. Every single day."},
        {L"Half the town comes to me for their aches. The other half should.",L"Stung myself on nettles this morning. Beginner's mistake.",
         L"Folk think it's magic. It's mostly boiling things carefully.",L"Never eat a mushroom you can't name.",
         L"Everything I own smells of mint. I don't mind."},
        {L"Trade's slow this week. Everyone's saving.",L"A cart was late again. I'm short on rope.",
         L"Folk haggle over a copper, then waste a silver.",L"I write down every sale. My family calls it my diary.",
         L"Business is good when the roads are safe."},
        {L"Full house last night. Someone snored like a bear.",L"Every story in town reaches me sooner or later.",
         L"The stew's been on since morning. It only gets better.",L"Spilled ale is the bane of my life.",
         L"Travelers keep me in business. And in gossip."},
        {L"Quiet shift so far. I like quiet.",L"My boots are wearing through. Nobody pays for new ones.",
         L"You'd be surprised how many folk get lost at night.",L"I watch the road. Can't help it now.",
         L"The worst of it is the waiting. Hours of nothing."},
        {L"I've slept under more trees than roofs this year.",L"Roads are long. My feet keep count.",
         L"Every town thinks its ale is the best. None of them are right.",L"A town's good for a night or two. Then the road calls.",
         L"You meet strange folk on the road."},
        {L"Soot gets into everything. My shirts are all grey.",L"A steady flame needs a clean wick. Folk forget that.",
         L"I like evenings best. That's when my work shows.",L"Lamp oil's gone up again.",
         L"Trimmed forty wicks today. I counted."},
        {L"They say I'll be ready in a few years. A few!",L"I'm saving up for my own hammer.",
         L"Six errands already, and I've not had breakfast.",L"Don't tell anyone, but I fell asleep in the woodpile.",
         L"One day I'm going to see the world. Like you."}};
    const int work=v.work>=0 && v.work<ChatWorkCount?v.work:WorkFolk;
    return census::pick(trade[work],5,((v.key>>5)+turn)%5u,v.person);
}

std::wstring chatGossip(const World &w,const Creature &speaker,const ChatVoice &v,unsigned turn) {
    if(v.voice<0)return {};
    const auto &at=speaker.m_entityData.position;
    // The town's own gate: the guard's replicated flags say what the red watch did.
    int watch=0;
    for(const auto &entry:w.m_creatures) {
        const auto *guard=entry.second;
        if(!guard || guard==&speaker || guard->m_entityData.hp<=0 || wardRole(*guard)!=Guard)continue;
        const float gx=float(guard->m_entityData.position[0]-at[0]),gy=float(guard->m_entityData.position[1]-at[1]);
        if(gx*gx+gy*gy>=160.f*160.f)continue;
        const int flags=wardActions(*guard);
        if(flags&HasLoad){watch=1;break;}
        if(flags&HasStock)watch=2;
    }
    if(watch==1) {
        static const wchar_t *const now[]={L"The red watch is at the gate. Keep your head down.",
            L"Did you hear the horn? Raiders at the gate again.",L"Stay off the walls tonight. The red watch is out there."};
        return now[(v.key+turn)%3u];
    }
    std::wstring news;
    if(watch==2) {
        static const wchar_t *const after[]={L"Somebody saw off the red watch at our gate. Folk still talk about it.",
            L"They say a traveler stood at the gate when the red watch came. Was that you?",
            L"Since the red watch was driven off, I sleep a bit easier."};
        news=after[(v.key+turn)%3u];
    }
    const auto seen=legends::innReport(w,speaker);
    if(seen.species>=0 && seen.species<legends::Count && (news.empty() || (turn&1))) {
        static const wchar_t *const ways[]={L"north",L"northeast",L"east",L"southeast",L"south",L"southwest",L"west",L"northwest"};
        static const wchar_t *const told[legends::Count][2]={
            {L"A carter swears something huge swam through the sky to the ",L"My cousin saw a great shape in the clouds, out to the "},
            {L"There's talk of a walking turtle with towers on its back, off to the ",L"A drover says the hills move out to the "},
            {L"Someone saw a fox that glows at night, out to the ",L"The children say there's a spirit fox to the "},
            {L"They say a black dragon sleeps in the mountains to the ",L"A climber came back white as milk from the peaks to the "},
            {L"A forester swears a hill breathes, out to the ",L"Old story says one of the hills to the "},
            {L"A boatman saw a serpent in the water to the ",L"Fishers won't go out on the water to the "}};
        static const wchar_t *const tail[legends::Count][2]={
            {L". I don't believe it. Mostly.",L". Big as a town, she says."},
            {L". Sounds like ale talking to me.",L". I'd like to see that."},
            {L". Pretty, they say, but don't follow it.",L". I've never seen it myself."},
            {L". It stirs after dark, they say.",L". Wouldn't say what he heard."},
            {L". Moss on its back and all.",L" is really asleep. Just an old story."},
            {L". Bigger than his boat.",L". Not since something broke the surface."}};
        const unsigned pick=((v.key>>9)+turn)&1u;
        return std::wstring(told[seen.species][pick])+ways[legends::bearing(seen.dx,seen.dy)]+tail[seen.species][pick];
    }
    if (news.empty() && w.m_livingGeography && w.m_marketTerritories >= 7 &&
        (v.work==WorkRoad || v.work==WorkInn || v.work==WorkStable || v.work==WorkSmith)) {
        auto tale=crown_trail::hearsay(int(at[0]),int(at[1]),v.key^unsigned(w.m_generationSeed),turn,
                                      w.m_day,w.m_time/World::MillisecondsPerHour);
        if(!tale.empty())return tale;
    }
    // 2.2.39: what folk have heard of the old peoples' doors and ruins, a vague way off (AncientLayers.h).
    if(news.empty()?((v.key>>11)+turn)%2u==0u:turn%3u==2u) {
        auto heard=ancients::hearsay(w,int(at[0]),int(at[1]),v.key,turn);
        if(!heard.empty())return heard;
    }
    // 2.2.40: now and then, a faint word of a far-off wonder and which way it lies (WorldLandmarks.h).
    if(news.empty() && ((v.key>>13)+turn)%2u==1u) {
        auto heard=landmarks::hearsay(w,int(at[0]),int(at[1]),v.key,turn);
        if(!heard.empty())return heard;
    }
    return news;
}

const wchar_t *chatFarewell(const ChatVoice &v,unsigned turn) {
    static const wchar_t *const bye[ChatVoiceCount][2]={
        {L"Lovely talking! Come by again.",L"Off you go, then. Have a good day!"},
        {L"Right. Work won't do itself.",L"That's enough chatter for one day."},
        {L"I should get on. Thank you for talking.",L"Um. I'd better go. Bye."},
        {L"Come back and tell me what you find.",L"Don't be a stranger. I want to hear everything."},
        {L"Be careful out there. Please.",L"Mind how you go."},
        {L"Tell them you met me. They'll be impressed.",L"Well, I'm a busy person. You understand."},
        {L"Well. This was nearly interesting.",L"I'll let you get back to wandering."},
        {L"Take care of yourself, love.",L"Off you go, dear. Eat something."}};
    return v.voice<0?nullptr:bye[v.voice][(v.key^turn)&1];
}

const wchar_t *chatPrompt(const ChatVoice &v) {
    static const wchar_t *const ask[ChatVoiceCount]={L"What can I do for you?",L"What is it?",
        L"Did you, um, need something?",L"Ask away. I know everything.",L"Is something wrong?",
        L"Ask me anything. Nobody knows this town better.",L"Go on, then.",L"What do you need, dear?"};
    return v.voice<0?L"":ask[v.voice];
}
