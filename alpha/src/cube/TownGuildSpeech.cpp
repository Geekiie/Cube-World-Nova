#include "cube/GuildContracts.h"
#include "cube/RoyalNames.h" // patch 731: the royal messenger names the king and queen
#include "cube/CapitalAuction.h" // patch 731: the auction's lines
#include "cube/WollayAngling.h"
#include "cube/KeeperNames.h"
#include "cube/FieldcraftCatalog.h"
#include "cube/GuildSurveyFinds.h"
#include "cube/TownGuildGoods.h"
#include "cube/WollayLands.h"
#include "cube/WollayDifficulty.h"
#include "cube/Fieldcraft.h"
#include "cube/ItemIds.h"
#include "cube/QuestScenarios.h"
#include "cube/DeepFloors.h"
#include <cmath>
#include <cstring>
#include <initializer_list>

#include "TownGuildRequests.inl"

namespace cube { namespace guild {
// Patch 725: the hall's rank ceiling, by its region's level band (TownGuild.h). Halls with a roll stand
// only in living worlds, where a region's level comes from its place alone, so host and guest agree.
int rankCeiling(int townX,int townY) {
    const int level=wollay::encounterLevel(0,townX,townY,0,true,true);
    return level<=4?1:level<=11?2:level<=18?3:4;
}
std::wstring scenarioWords(const ServerUpdates::ScarPassage &e);
std::wstring scenarioTitle(const ServerUpdates::ScarPassage &e);
std::wstring scenarioWhere(const ServerUpdates::ScarPassage &e);
// Patch 712: a posting's theme is the low byte of its move; the floor's own look, when the host knows it, the next
// byte. A floor is called by its look's name (the name on its arrival banner and its map), "the" in lower case.
int postedTheme(const ServerUpdates::ScarPassage &e){return (e.move&255)>0?(e.move&255)-1:-1;}
std::wstring postedFloorName(const ServerUpdates::ScarPassage &e,const wchar_t *older) {
    const int look=((e.move>>8)&255)-1;
    if(look<0 || look>=deep_floors::Count)return older?older:L"";
    std::wstring name;
    for(const char *c=deep_floors::themes[look].name;c && *c;++c)name.push_back(wchar_t(static_cast<unsigned char>(*c)));
    if(name.rfind(L"The ",0)==0)name[0]=L't';
    return name;
}
std::wstring line(const ServerUpdates::ScarPassage &e){
    if(e.layer==ScenarioLayer)return scenarioWords(e); // 2.2.9 scenarios and expeditions
    static constexpr const wchar_t *themes[GalleryThemeCount]={L"Prism Quarry",L"the Brass Works",L"Stillwater Reach",
        L"the Root Commons",L"Cinder Exchange",L"the Midnight Vault"};
    // A v1 host sent a zero here and used the original six galleries in order.
    const int theme=(e.move&255)>0 ? (e.move&255)-1 : e.archiveDone;
    const std::wstring where=(theme>=0 && theme<GalleryThemeCount && e.archiveDone>=0)
        ? postedFloorName(e,themes[theme])+L" on level "+std::to_wstring(1LL+e.archiveDone) : L"the lower passages";
    const auto *find=e.layer==Survey && (e.discoveries&SurveyQuestion) && theme>=0 && theme<6 ? &surveyFinds[theme] : nullptr;
    const int subject=int(e.discoveries&~SurveyQuestion);
    const int specimen=e.layer==Supply ? mineSpecimen(subject) : -1;
    const wchar_t *goods=goodsName(subject);
    std::wstring amount=std::to_wstring(e.depth),pay=coinWords(coin(e.anchor&0xffffffffll)); // patch 739: coin
    int words=e.reply-Reply;
    const bool outlying=e.layer==Rescue && (e.discoveries&LostPartyHint);
    const wchar_t *branch=(e.discoveries&HighShelfHint)?L"upper working":L"watercourse";
    const wchar_t *pack=(e.discoveries&HighShelfHint)?L"blue pack":L"red pack";
    // Each town's messenger has their own family and their own way of asking.
    // The relative is fixed per town (the patient and the thanks agree); the
    // wording changes from day to day. Pure function of the posting, so host
    // and guests read the same words.
    const unsigned townMix=(unsigned(int(e.position[0]))*73856093u)^(unsigned(int(e.position[1]))*19349663u)^unsigned(e.worldSeed);
    const unsigned dayMix=(townMix^(unsigned(int(e.position[2]))*83492791u))*2654435761u;
    static constexpr const wchar_t *kinfolk[]={L"sister",L"mother",L"daughter",L"grandmother",L"aunt"};
    const std::wstring kin=kinfolk[(townMix*2654435761u>>16)%5u];
    const unsigned turn=(dayMix>>13)%4u;
    // 2.2.8 front desk, roll and street loiterers. layer = 1 + rank for a member (0 if not on the
    // roll), discoveries = jobs paid out since signing.
    const int rank=e.layer-1,done=int(e.discoveries&~SurveyQuestion);
    const std::wstring rankWords=std::wstring(rankName(rank))+L" rank";
    switch(words){
    case Greet:
        if(rank<0)return L"Welcome to the Adventurers' Guild. I keep the roll for this hall. There's no fee for a first signing.";
        // 2.2.11: move 2 is this character's first visit to this hall, 1 a return (0 from older hosts).
        if(e.move==2)return turn&1 ? L"A member from another branch? Welcome. We keep the same roll here: "+rankWords+L"."
                                   : L"Welcome to this hall. Your name's on the roll already, "+rankWords+L". The board has today's notices.";
        if(e.move==1)return turn&1 ? L"Back again? The board by the street door has today's notices."
                                   : L"Good to see you. "+rankWords+L", isn't it? There's fresh work on the board.";
        return L"Welcome to the hall. "+rankWords+L" on the roll. The board has today's notices.";
    case SignOffer:return L"The roll costs nothing to sign. Members take the work pinned on the board, and any hall of the guild pays it.";
    // 2.2.11: signed from the talk menu at once; one roll for every hall, each hall a branch.
    case Signed:return L"There, your name's on the roll at Copper rank. It's one roll for every hall in the land, so your standing travels with you.";
    case Branch: {
        static constexpr const wchar_t *welcome[]={
            L"You're on the roll already. Every hall keeps the same one. ",
            L"Your name's here. One guild, many halls; this is just another branch. ",
            L"No need to sign twice. The roll goes with you from hall to hall. "};
        return std::wstring(welcome[turn%3u])+rankWords+L", "+std::to_wstring(done)+(done==1?L" job":L" jobs")+L" done.";
    }
    case NothingDue: {
        if(done<=0)return L"I've nothing of yours to pay out here. Finished work is paid at the hall that posted it.";
        return L"None of your work for this hall is finished yet. You have "+std::to_wstring(done)+(done==1?L" job":L" jobs")+L" in hand.";
    }
    case ClerkHow: {
        std::wstring standing=rankWords+L", "+std::to_wstring(done)+(done==1?L" job":L" jobs")+L" done";
        const int next=nextRankAt(rank);
        // Patch 725: a hall raises its members only as far as its own ceiling.
        const int ceiling=rankCeiling(int(e.position[0]),int(e.position[1]));
        if(next>done && rank>=ceiling)
            return standing+L". That's as high as this hall can raise you. A hall in harder country can take you to "+rankName(rank+1)+L".";
        if(next>done)standing+=L", "+std::to_wstring(next-done)+L" more to "+rankName(rank+1);
        else standing+=L", the highest rank the roll knows";
        return standing+L". The same roll is kept at every hall.";
    }
    case NotMember:return L"You're not on the guild roll yet. The clerk at the front desk inside will sign you on.";
    case RankLow:return L"That one's hard work. The guild gives it to Iron rank and up. Finish a few easier notices first.";
    case RankUp:return L"Your name moves up the roll. You're "+rankWords+L" now.";
    case RankCeiling:
        return turn&1 ? L"That's paid. I can't move you past "+rankWords+L" from this desk. The halls in harder country can."
                      : std::wstring(L"Paid in full. ")+rankName(rank)+L" is as high as this hall raises anyone. Take work at a hall in harder country to climb further.";
    case DeskTaken:return L"You still carry work for that desk from another hall. See it through there first.";
    case Idle: {
        static constexpr const wchar_t *member[]={
            L"Hard notices pay best. The clerk only gives them out from Iron rank.",
            L"Papers change at dawn. Get to the board early.",
            L"I took a bounty last week. The wolves took most of my boots.",
            L"Hand finished work in at the front desk. The clerk pays the same as the desks."};
        static constexpr const wchar_t *stranger[]={
            L"New here? The clerk at the front desk keeps the roll. Signing's free.",
            L"The board by the door has the day's work. You'll need to be on the roll first.",
            L"The guild pays in good coin. A guide for hire will want some of it for wages.",
            L"See the crest over the door? Inside, the clerk at the front desk keeps the roll."};
        const unsigned pick=(dayMix>>9)+unsigned(e.deepest&15);
        return e.layer>0?member[pick%4u]:stranger[pick%4u];
    }
    case PatientRest:return L"They put me to bed in the cottage by the square. The mender looks in, and my family went to the guild door.";
    case PatientKnown: {
        constexpr const wchar_t *whereToLook[]={
            L"Vein violet looks like the stone. It grows in small stands along the floor's road, near where the beasts keep watch.",
            L"Tomb flax grows a fine fringe in small stands along the floor's road, near where the beasts keep watch.",
            L"Moonwater cress grows in small damp stands along the floor's road, near where the beasts keep watch.",
            L"Deep feverfew shows white heads in small stands along the floor's road, near where the beasts keep watch.",
            L"Ember clove keeps its red buds in small stands along the floor's road, near where the beasts keep watch.",
            L"Night balm has a pale edge. It grows in small stands along the floor's road, near where the beasts keep watch."
        };
        return (e.move&255)>=1 && (e.move&255)<=6?whereToLook[(e.move&255)-1]:L"The old gatherers knew which leaves to bring back.";
    }
    case PatientRecovered: {
        constexpr const wchar_t *after[]={
            L"The violet worked. My hands are steady again.",
            L"The flax worked. I slept till morning.",
            L"The cress worked. I washed the kettle myself today.",
            L"The feverfew worked. I've set out clean cups.",
            L"The clove worked. It's good to have work again.",
            L"The balm worked. I woke to birds at the window."
        };
        return (e.move&255)>=1 && (e.move&255)<=6?after[(e.move&255)-1]:L"I slept through the night. Rest on the dry bench.";
    }
    case ReturnedCrew:return L"Both scouts signed back in. Here's "+pay+L" for bringing them home.";
    case FamilyThanks:return L"Her fever broke. She's keeping the cups by the window again. Please take "+pay+L" for it.";
    case ReadSurvey:return find?find->reading:L"";
    case Paid:return L"That's everything. Here's your pay, "+pay+L". A good guide will take coin for wages.";
    case PaidStores:return L"The freight's in. That's "+pay+L" for you. Guides draw rations from those crates now.";
    case PaidWatch:return L"That's "+pay+L" for you. Our guard now keeps the lane outside clear.";
    case PaidAid:return L"I've counted out "+pay+L" for you. If you're hurt, rest by our herbalist at the back wall.";
    case PaidMaps:return L"Your copy is on the hall wall. Here's "+pay+L" for it. Others can follow the readings you brought up.";
    case PaidSeat:return L"Our doorway colors are up. Here's another "+pay+L" for you. The next guild down the road needs help too.";
    case Already:return L"You saw to my last posting. Come back after dawn and I'll have another.";
    case Elsewhere:return L"Take your findings back to the guild that sent you.";
    case Busy:return L"I've already promised someone my sword.";
    case Employed:return L"You've already a partner on the guild roll. The keeper of the roll can send them home if you want another.";
    case Parted:return L"Done. They're off your book and free to take other work. You can hire again at any hall.";
    case Joined:if(e.layer==Guard)return L"I'll take the close fights. Lead on.";
        if(e.layer==Scout)return L"I'll cover you from higher ground. Lead on.";
        return L"My pack's ready. You take point. I'll keep watch behind.";
    case Poor:return L"My price is "+pay+L", and you haven't that much on you. The four desks here pay for field work.";
    case Quote:{
        const std::wstring work=e.layer==Guard?L"I hold the close line. ":e.layer==Scout?L"I shoot from cover. ":L"Need a guide? ";
        return work+L"Level "+amount+L". My fee is "+pay+L"."; // patch 725: the choice is on the screen
    }
    case Distress:
        if(e.layer==Rescue) {
            constexpr const wchar_t *overdue[]={
                L"Traveler! My scouts went below the tower and haven't come back.",
                L"Have you come up from the tower? Two of our scouts are overdue.",
                L"Please. Our scouts' lamps went out below the tower. Nobody's come up since.",
                L"Traveler, wait. Our crew went down at dawn and nobody's signed back in."
            };
            return overdue[turn];
        }
        switch(turn){
        case 0:return L"Please, help. My "+kin+L"'s fever won't break and the herbs are gone.";
        case 1:return L"Traveler, a moment? My "+kin+L" has burned with fever for three nights. We've no herbs left.";
        case 2:return L"Please. The herbalist's shelf is bare and my "+kin+L" is getting worse.";
        default:return L"You go below, don't you? My "+kin+L" needs a cave herb for her fever.";
        }
    case UnderAttack:return L"They're between us and the stair! I'll keep my lamp on them.";
    case OnWatch:return L"Keep your voice down. These galleries carry sound a long way.";
    case Dressing:return L"The linen holds. Give me a moment. I can stand.";
    case OtherWounded:return L"My partner is still down. Please, see to them before we leave.";
    case TrailHome:if(outlying)return L"We'll follow your steps. Take us to the bench by the provisioner.";
        return L"Take the dry bank past the cut stone. We'll follow to the outpost lamps.";
    case FollowLanterns:if(outlying)return L"Stay close. We'll wait if we lose sight of you.";
        return L"The shelter is along the bank. Stay with us.";
    case Relieved:return L"The path is clear. Tell the messenger our party is safe.";
    case NoRoute:return L"The guides haven't sent word from below. Ask me again when they're back.";
    case NoHelp:return L"My whole party came back this morning.";
    case Plateau: {
        // The country grows harder with every land away from the first one,
        // and its halls pay for harder work. From the first land, any road out.
        static constexpr const wchar_t *compass[]={L"south",L"southeast",L"east",L"northeast",L"north",L"northwest",L"west",L"southwest"};
        const double east=double(int(e.position[0]))-double(wollay::StarterX);
        const double north=-(double(int(e.position[1]))-double(wollay::StarterY));
        if(std::abs(east)+std::abs(north)<2048.)
            return L"This hall's troubles are mostly answered. Follow a road into the next land. Its guild has work you haven't seen.";
        const int way=int(std::lround(std::atan2(east,north)*4./3.14159265359)+8)&7;
        return std::wstring(L"You've seen to most of what troubles this town. The halls farther ")+compass[way]+
               L" post harder work, and pay for it.";
    }
    case Taken:
        if(find)return std::wstring(L"The masons have opened the annex in ")+where+L". "+find->question;
        if(e.layer==Survey)return std::wstring(L"The masons are opening a survey annex off ")+where+L". Step inside, then bring me word.";
        if(outlying)return L"Take the "+std::wstring(branch)+L" in "+where+L". Their "+pack+L" was beside the work light.";
        if(e.layer==Rescue)return std::wstring(L"Our scouts were last seen on the far shelf in ")+where+L". Drive the creatures off and speak to either scout.";
        if(e.layer==Delve || e.layer==Remedy)return L"Look for "+requests::lowered(goods?goods:L"the herbs")+L" in "+noticeWhere(e)+L". Bring me "+amount+L".";
        if(e.layer==Cull)return L"Good hunting. Come back here when you've cleared the road.";
        // Patch 712 (the player: never "drop it beside her"): goods are handed over from the pack, by the quest
        // card's Finish button.
        return L"Bring the goods back to me. I'll take them straight from your pack.";
    }
    bool offered=words==Offer;std::wstring phrase;
    const bool board=words==Notice || words==JournalEntry;
    // Patch 728: every notice is a person's own request (TownGuildRequests.inl); spoken, on the board or in
    // the journal, the words are the same.
    using requests::fill;
    switch(e.layer){
    case Cull:{
        const int quarry=int(e.discoveries);
        phrase=quarry>=0 && quarry<TrophyCount?fill(requests::hunts[quarry],{amount}):fill(requests::hunts[0],{amount});
        break;
    }
    case Supply:
        if(subject==CrewSupper) {
            phrase=fill(requests::suppers[turn&1],{amount});
        } else if(specimen>=0) {
            const auto &quarry=fieldcraft::species[specimen];
            const std::wstring animal(quarry.name,quarry.name+std::char_traits<char>::length(quarry.name));
            const std::wstring part=requests::lowered(quarry.part);
            const std::wstring samples=e.depth==1?requests::fill(L"a sample of {0}",{part}):requests::fill(L"{0} samples of {1}",{amount,part});
            phrase=fill(requests::commissions[turn],{quarry.pattern,samples,animal});
        } else if(subject>=FirstGather && subject<FirstGather+SurfaceGatherCount) {
            phrase=fill(requests::herbs[subject-FirstGather][turn&1],{amount});
        } else if(subject>=FirstTrophy && subject<FirstTrophy+TrophyCount) {
            phrase=fill(requests::trophies[subject-FirstTrophy],{amount});
        } else {
            phrase=fill(L"I'm the outfitter, and I'm short of {0} for an order. Could you bring {1} to the hall?",
                        {requests::lowered(goods?goods:L"field supplies"),amount});
        }
        break;
    case Delve:
        if(subject>=FirstGather+SurfaceGatherCount && subject<FirstGather+GatherCount)
            phrase=fill(requests::delves[subject-FirstGather-SurfaceGatherCount],{amount});
        else phrase=fill(L"I'm the herbalist, and my shelf is bare of {0}. Could you gather {1} and bring them to the hall?",
                         {requests::lowered(goods?goods:L"cave herbs"),amount});
        break;
    case Survey:
        phrase=find?fill(requests::surveys[find-surveyFinds],{where}):fill(requests::survey,{where});
        break;
    case Remedy:
        phrase=fill(requests::remedies[turn],{kin,requests::lowered(goods?goods:L"fever herbs"),L"",amount});
        break;
    case Rescue:
        phrase=outlying?fill(requests::outlying,{where,pack,branch}):fill(requests::rescues[turn&1],{where});
        break;
    default:return L"The next ledger comes up with the morning bread.";
    }
    if(!board && (e.layer==Delve || e.layer==Remedy))
        phrase+=L" Look in "+noticeWhere(e)+L".";
    if(board || (outlying && !offered))return phrase;
    if(offered)phrase+=L" It pays "+pay+L".";
    else if(e.layer==Rescue)phrase+=L" Drive off the pursuers and speak to the crew.";
    return phrase;
}
} }


namespace cube { namespace guild {
namespace {
const wchar_t *galleryName(int theme) {
    static constexpr const wchar_t *names[GalleryThemeCount]={L"Prism Quarry",L"the Brass Works",L"Stillwater Reach",
        L"the Root Commons",L"Cinder Exchange",L"the Midnight Vault"};
    return theme>=0 && theme<GalleryThemeCount?names[theme]:nullptr;
}
int passageTheme(const ServerUpdates::ScarPassage &e){return postedTheme(e);}
int passageSubject(const ServerUpdates::ScarPassage &e){
    return e.layer==Rescue?int(e.discoveries&~(SurveyQuestion|LostPartyHint|HighShelfHint)):int(e.discoveries&~SurveyQuestion);
}
}
int noticeMaterial(const ServerUpdates::ScarPassage &e) {
    return e.layer==Supply || e.layer==Delve || e.layer==Remedy ? passageSubject(e) : -1;
}
// Patch 750: goods the traveler is to find out in the world (herbs, cave growths, parts of beasts). A crew's
// supper is cooked, not found.
bool noticeGathered(const ServerUpdates::ScarPassage &e) {
    const int subject=noticeMaterial(e);
    return subject>=0 && subject!=CrewSupper;
}
Item noticePicture(const ServerUpdates::ScarPassage &e) {
    if(e.layer==ScenarioLayer)return quests::picture(int(e.discoveries&255),e.archiveDone);
    const int subject=passageSubject(e),theme=passageTheme(e);
    switch(e.layer) {
    case Cull: return subject>=0 && subject<TrophyCount?goods(FirstTrophy+subject):Item();
    case Supply: {
        const int specimen=mineSpecimen(subject);
        if(subject==CrewSupper){Item dish;dish.category=ItemCategoryConsumable;dish.id=angling::FirstDish+angling::Perch;return dish;}
        if(specimen>=0)return fieldcraft::catalogItem(specimen);
        return goods(subject);
    }
    case Delve: case Remedy: return goods(subject);
    case Survey: return theme>=0 && theme<GalleryThemeCount?goods(galleryMaterial(theme,0)):Item();
    case Rescue: {
        Item lamp;lamp.category=ItemCategoryLamp;lamp.id=LampLamp;lamp.material=ItemMaterialIron;lamp.level=1;
        return lamp;
    }
    default: return Item();
    }
}
bool noticeSubject(const ServerUpdates::ScarPassage &e,NoticeSubject &out) {
    out=NoticeSubject{};
    auto from=[&](const quests::Foe &f) {
        if(!f.name || !f.count)return false;
        out.race=f.race;out.scale=float(f.scale10)/10.f;out.r=f.r;out.g=f.g;out.b=f.b;
        out.rat=f.race==RaceMole && std::strstr(f.name,"Rat");
        out.name.assign(f.name,f.name+std::strlen(f.name));
        return true;
    };
    if(e.layer==ScenarioLayer) {
        const int id=int(e.discoveries&255);
        if(id>=quests::FirstExpedition && id<quests::FirstExpedition+quests::ExpeditionKinds)return false;   // a place to conquer: its chart
        const auto *s=quests::scenario(id);
        if(!s)return false;
        switch(s->goal) {
        case quests::Captive: case quests::Escort: case quests::Lost: case quests::Calm:
            out.role=s->goal==quests::Captive?L"TO RESCUE":s->goal==quests::Escort?L"TO SEE HOME":s->goal==quests::Lost?L"TO FIND":L"TO GIVE REST";
            if(from(s->extra))return true;                 // whoever is to be saved, led home or calmed
            out.role=L"TO DEFEAT";
            return from(s->boss);
        case quests::Slay: case quests::Duel: case quests::Clear: case quests::Defend: case quests::Cleanse:
            out.role=s->goal==quests::Slay?L"TO DEFEAT":s->goal==quests::Duel?L"TO BEAT":L"TO DRIVE OFF";
            return from(s->boss) || from(s->crew);         // whoever is to be fought
        default: return false;                             // Recover, Salvage, Delve: a thing to bring back
        }
    }
    const int subject=passageSubject(e);
    if(e.layer==Cull) {
        if(subject<0 || subject>=TrophyCount)return false;
        out.race=trophyRace(subject);
        out.role=L"TO HUNT";out.name=quarryName(subject);
        return true;
    }
    if(e.layer==Rescue) {
        // One of the hall's scouts (TownGuild.cpp expeditionActor draws the crew from these peoples).
        static constexpr int scouts[]={RaceHumanFemale,RaceElfMale,RaceGoblinFemale,RaceDwarfMale,RaceLizardmanFemale,RaceFrogmanMale};
        out.race=scouts[wollay::landHash(unsigned(e.worldSeed)^0x5c0u,int(e.position[0])>>8,int(e.position[1])>>8)%6u];
        out.role=L"TO RESCUE";out.name=L"The guild's scouts";
        return true;
    }
    return false;
}
std::wstring noticeTitle(const ServerUpdates::ScarPassage &e) {
    if(e.layer==ScenarioLayer)return scenarioTitle(e);
    const int subject=passageSubject(e);
    const wchar_t *goods=goodsName(subject);
    switch(e.layer) {
    case Cull: return std::wstring(L"Bounty: ")+quarryName(subject);
    case Supply: {
        const int specimen=mineSpecimen(subject);
        if(specimen>=0) {
            const auto &q=fieldcraft::species[specimen];
            return std::wstring(L"Commission: ")+q.part;
        }
        if(subject==CrewSupper)return L"Supper for the road crew";
        return std::wstring(L"Supply order: ")+(goods?goods:L"field supplies");
    }
    case Delve: return std::wstring(L"Gathering: ")+(goods?goods:L"cave herbs");
    case Survey: {
        const wchar_t *g=galleryName(passageTheme(e));
        return std::wstring(L"Survey: ")+(g?postedFloorName(e,g):std::wstring(L"the lower passages"));
    }
    case Rescue: return L"Rescue: overdue scouts";
    case Remedy: return std::wstring(L"Remedy: ")+(goods?goods:L"fever herbs");
    default: return L"No posting today";
    }
}
std::wstring noticeWhere(const ServerUpdates::ScarPassage &e) {
    if(e.layer==ScenarioLayer)return scenarioWhere(e);
    if(e.layer==Delve || e.layer==Remedy) {
        if(e.archiveDone<0)return L"Inside the town dungeon";
        const auto level=L"Floor "+std::to_wstring(1LL+e.archiveDone);
        const auto name=postedFloorName(e,nullptr);
        return (name.empty()?level:name+L", "+level)+L" by the entrance";
    }
    if(noticeGathered(e))return L"";
    const wchar_t *g=galleryName(passageTheme(e));
    const std::wstring below=g?postedFloorName(e,g)+L", level "+std::to_wstring(1LL+e.archiveDone)+L" below the town tower":
                               std::wstring(L"The passages below the town tower");
    switch(e.layer) {
    case Cull: return L"Above ground, in the country round town";
    case Supply: return L"The factor at the posting guild hall"; // a crew's supper
    case Survey: case Rescue: return below;
    default: return L"";
    }
}
} }

// ---- 2.2.9 scenarios and expeditions (QuestScenarios.h). Pure functions of the passage, so the host's
// words and every guest's are the same. discoveries: id | octant<<8 | distance<<11 | scenery kind<<20.
namespace cube { namespace guild {
namespace {
using namespace ::cube::quests;
int passageId(const ServerUpdates::ScarPassage &e){return int(e.discoveries&255);}
bool passageExpedition(const ServerUpdates::ScarPassage &e){const int id=passageId(e);return id>=FirstExpedition && id<FirstExpedition+ExpeditionKinds;}
int passageSteps(const ServerUpdates::ScarPassage &e){return int((e.discoveries>>11)&511)*(passageExpedition(e)?25:10);}
const wchar_t *passageCompass(const ServerUpdates::ScarPassage &e) {
    static const wchar_t *const compass[]={L"south",L"southeast",L"east",L"northeast",L"north",L"northwest",L"west",L"southwest"};
    return compass[(e.discoveries>>8)&7];
}
std::wstring widen(const char *s){return s?std::wstring(s,s+std::char_traits<char>::length(s)):std::wstring();}
std::wstring roughly(int steps) {
    if(steps<100)return L"a short walk";
    const int rounded=steps<1000?(steps+25)/50*50:(steps+250)/500*500;
    return L"about "+std::to_wstring(rounded)+L" steps";
}
std::wstring lower(const wchar_t *s) {
    std::wstring out=s?s:L"";
    if(!out.empty() && out[0]>=L'A' && out[0]<=L'Z')out[0]=wchar_t(out[0]-L'A'+L'a');
    return out;
}
const wchar_t *expeditionTitle(int variant){
    static const wchar_t *const t[]={L"Conquer the old ",L"Expedition: the ",L"The keeper of the ",L"Break the siege of the "};
    return t[variant&3];
}
}
std::wstring scenarioTitle(const ServerUpdates::ScarPassage &e) {
    if(passageExpedition(e)) {
        const auto keeper=keeper_names::name(e.worldSeed,e.discoveries>>24);
        return std::wstring(expeditionTitle(passageId(e)-FirstExpedition))+siteNoun(int((e.discoveries>>20)&15))+L" / "+std::wstring(keeper.begin(),keeper.end());
    }
    const auto *s=scenario(passageId(e));
    return s?s->title:L"A notice";
}
std::wstring scenarioWhere(const ServerUpdates::ScarPassage &e) {
    const std::wstring way=roughly(passageSteps(e))+L" "+passageCompass(e)+L" of town";
    if(passageExpedition(e))return std::wstring(L"A ")+siteNoun(int((e.discoveries>>20)&15))+L", "+way;
    const auto *s=scenario(passageId(e));
    // 2.2.17: city work lies inside the walls, under the streets or in the back alleys.
    if(s && s->site==Sewer)return std::wstring(s->place)+L", under the "+passageCompass(e)+L" streets";
    if(s && s->site==Alley)return std::wstring(s->place)+L", in the back lanes "+passageCompass(e)+L" of the square";
    return s?std::wstring(s->place)+L", "+way:way;
}
// Patch 731: the capital's auction (CapitalAuction.h): the auctioneer's patter and the calls from the benches.
std::wstring auctionWords(const ServerUpdates::ScarPassage &e) {
    int n=0;const auction::Lot *all=auction::lots(n);
    const auction::Lot &lot=all[auction::lotOf(unsigned(e.discoveries))%n];
    const std::wstring thing=lot.name,price=coinWords(e.anchor),number=std::to_wstring(auction::numberOf(unsigned(e.discoveries)));
    const unsigned turn=unsigned(e.depth);
    switch(e.move) {
    case auction::Open:return L"Take your seats, please! The exchange is selling today. Sit on a bench if you mean to bid.";
    case auction::Present:
        switch(turn%3u) {
        case 0:return L"Lot "+number+L": "+thing+L". Who'll start me at "+price+L"?";
        case 1:return L"Next, lot "+number+L". It's "+thing+L", and I want "+price+L" to open.";
        default:return L"Lot "+number+L", friends: "+thing+L". "+price+L" to begin. Who has it?";
        }
    case auction::Bid:
        switch(turn%4u) {
        case 0:return price+L"!";
        case 1:return price+L", here.";
        case 2:return L"Here! "+price+L".";
        default:return L"I'll give "+price+L".";
        }
    case auction::Standing:return L"I have "+price+L". Do I hear "+coinWords(e.depth)+L"?";
    case auction::Once:return price+L", going once...";
    case auction::Twice:return L"Going twice...";
    case auction::Sold:
        switch(turn%3u) {
        case 0:return L"Sold, for "+price+L"! Come up and collect it.";
        case 1:return L"Sold! "+price+L". It's yours, come and take it.";
        default:return L"And sold, at "+price+L". Well bought. Step up, please.";
        }
    case auction::Collected:
        switch(turn%4u) {
        case 0:return L"A fine piece. Worth every copper.";
        case 1:return L"I've wanted one of these for years.";
        case 2:return L"They'll kill me at home. It was worth it.";
        default:return L"Mine. Thank you, auctioneer.";
        }
    case auction::Close:return L"That's the last lot for today. The exchange sells again tomorrow morning. Good evening to you all.";
    case auction::Offer:return L"Lot "+number+L": "+thing+L". "+price+L" to you on the bench, traveler?";
    case auction::TravelerBid:return price+L" from the traveler on the bench! Do I hear more?";
    case auction::TravelerWon:return L"Sold to the traveler, for "+price+L"! It's on the table in your name. Come and take it.";
    case auction::Poor:return L"You haven't the coin for that bid, traveler. I need "+price+L".";
    default:return L"";
    }
}
std::wstring scenarioWords(const ServerUpdates::ScarPassage &e) {
    if(e.reply-Reply==ScenarioLine && auction::line(e.move))return auctionWords(e);
    const int id=passageId(e),words=e.reply-Reply;
    const bool trip=passageExpedition(e);
    const std::wstring noun=trip?siteNoun(int((e.discoveries>>20)&15)):L"";
    const std::wstring way=roughly(passageSteps(e))+L" "+passageCompass(e);
    const std::wstring pay=coinWords(coin(e.anchor&0xffffffffll)); // patch 739: coin
    const auto *s=trip?nullptr:scenario(id);
    if(words==Notice || words==JournalEntry) {
        if(trip) {
            // Every notice ends by asking for the work in plain words (the player, 2026-12-07).
            const auto name=keeper_names::name(e.worldSeed,e.discoveries>>24);
            const std::wstring keeper(name.begin(),name.end());
            switch(id-FirstExpedition) {
            case 0:return L"I drive the carts on the old road, and a keeper called "+keeper+L" holds the "+noun+L" "+way+L". Nobody can get past it any more. Please defeat "+keeper+L" so the road is open again.";
            case 1:return L"I'm a shepherd, and I lose sheep near the "+noun+L" "+way+L". Lights move in it at night, and travelers give it a wide berth. Please go in and defeat its keeper, "+keeper+L".";
            case 2:return L"I study the old maps, and they mark the "+noun+L" "+way+L" with a crown and a skull. Whatever holds it has a master. Please find that master, "+keeper+L", and defeat it.";
            default:return L"I led the last party out of the "+noun+L" "+way+L", and we barely escaped its keeper, "+keeper+L". Please break that garrison and defeat "+keeper+L" for us.";
            }
        }
        return s?s->notice:L"";
    }
    switch(e.move) {
    case 1: // taken
        if(trip)return L"It's yours. The "+noun+L" lies "+way+L". I've marked it on your map.";
        return s?L"It's yours. Look for "+lower(scenarioWhere(e).c_str())+L".":L"";
    case 2: // paid
        if(trip)return L"The keeper has fallen. Here's "+pay+L" for it, with the guild's thanks.";
        return s?std::wstring(s->done)+L" Here's "+pay+L" for it.":L"";
    case 3:return std::wstring(L"That one's already yours. ")+(e.depth?std::to_wstring(e.depth)+L" still to go.":L"It's done; I can pay you now.");
    case 4:return L"You saw that one through already. There'll be new notices soon.";
    case 5:return L"You're carrying four of our notices already. That's as many as the guild lets one traveler hold.";
    case 6:return L"Somebody has already seen to that one.";
    case 7:return L"Quiet! They're close. I can't get out while they're about.";
    case 8:return L"I'm free! Walk me home?";
    case 9:return s && s->goal==Lost?L"You found me! I'll stay right behind you.":L"I'm right behind you.";
    case 10:return L"Home at last! Collect your pay at the guild.";
    case 11:return L"They circle and circle. I cannot rest while they are here.";
    case 12:return L"Quiet at last. Thank you, traveler.";
    case 13:return s?L"So you're the one this town sends? We fight when you're ready. No hard feelings, after.":L"";
    case 14:return L"Good! Have at you!";
    case 15:return L"Thank goodness. The cart can wait; I'll keep up with you to town.";
    case 16:return trip?L"That's the "+noun+L" seen to.":L"";
    case 18:return L"That's work for the guild's higher ranks. Finish a few easier notices first.";
    case 21: { // a desk offers its scenario
        const std::wstring about=trip?L"The "+noun+L" lies "+way+L".":s?std::wstring(s->notice):std::wstring();
        return about+L" It pays "+pay+L".";
    }
    // Patch 731, the crown's charges (QuestScenarios.inl RoyalSlot): 22 is the royal messenger, the rest are
    // the king's or queen's own words from the throne.
    case 22: {
        const unsigned seed=unsigned(e.worldSeed);
        const int cx=int(e.position[0]),cy=int(e.position[1]);
        const std::string k=royal_names::kingTitle(seed,cx,cy),q=royal_names::queenTitle(seed,cx,cy);
        const std::wstring crown=std::wstring(k.begin(),k.end())+L" and "+std::wstring(q.begin(),q.end());
        switch((unsigned(int(e.position[2]))+unsigned(e.deepest&3))%3u) {
        case 0:return L"There you are! I've run half the city looking for you. "+crown+L" request your presence in the throne room at the citadel. They've heard what you have done for the guild. Please come as soon as you can.";
        case 1:return L"Adventurer, a word, please. I carry a summons from "+crown+L". They ask for you by name, in the throne room at the citadel, and they wouldn't tell me why. Please don't keep them waiting.";
        default:return L"I'm sent from the citadel, and it's you I was sent for. "+crown+L" request your presence in the throne room. Something has gone wrong beyond the walls, and they want someone the guild trusts. Please go to them.";
        }
    }
    case 23:return s?std::wstring(s->notice)+L" The treasury will pay "+pay+L" for it.":L"";
    case 24:return s?L"Then it is yours, and my thanks go with you. Look for "+lower(scenarioWhere(e).c_str())+L". Come back to me when it's done.":L"";
    case 25:return s?std::wstring(s->done)+L" The treasury pays you "+pay+L", and this city will not forget it.":L"";
    case 26:return s?L"The charge I gave you still stands. You'll find "+lower(scenarioWhere(e).c_str())+L". Please don't leave us waiting long.":L"";
    case 27: {
        if(e.depth)return L"You have done this crown a great service. I have nothing more to ask of you for now, so rest and enjoy my city.";
        static constexpr const wchar_t *welcome[]={
            L"Welcome to my hall, traveler. The roads beyond these walls are yours to wander.",
            L"A realm is only as strong as those who walk its roads. Walk them well.",
            L"My guards speak of monsters in the wilds. Thin their numbers and this city will remember you.",
            L"The court is quiet today, and I'm glad of it. Quiet never lasts in a city this size."};
        return welcome[(unsigned(int(e.position[2]))+unsigned(e.deepest&7))%4u];
    }
    case 28:return L"There is a matter I would trust to the right adventurer. I give the crown's charges to those the guild has proven, Silver rank or better. Take the guild's work in my city, and I will send for you when your name has risen.";
    case 29:return L"You carry four of the guild's charges already. Please finish one of them, then come back to me.";
    default:return L"";
    }
}
std::wstring noticeAsk(const ServerUpdates::ScarPassage &e) {
    const unsigned state=unsigned((e.anchor>>32)&255);
    const int need=int((e.anchor>>40)&255),left=int(e.depth);
    if(state&NoticeYours)return std::to_wstring((std::max)(0,need-left))+L" of "+std::to_wstring(need)+L" done";
    if(e.layer!=ScenarioLayer) {
        if(e.layer==Supply && passageSubject(e)==CrewSupper)return std::to_wstring(need)+L" cooked servings";
        if(e.layer==Survey)return L"One reading";
        if(e.layer==Rescue)return L"Bring both scouts home";
        return std::to_wstring(need)+L" needed";
    }
    const int id=passageId(e);
    if(id>=FirstExpedition && id<FirstExpedition+ExpeditionKinds)
        {
            const auto name=keeper_names::name(e.worldSeed,e.discoveries>>24);
            return L"Defeat "+std::wstring(name.begin(),name.end());
        }
    const auto *s=scenario(id);
    if(!s)return L"";
    switch(s->goal) {
    case Slay: return std::wstring(L"Defeat ")+widen(s->boss.name);
    case Duel: return std::wstring(L"Beat ")+widen(s->boss.name);
    case Recover: return std::wstring(L"Take it back from ")+widen(s->boss.name);
    case Clear: case Defend: return L"Drive off all "+std::to_wstring(need);
    case Cleanse: return L"Drive off the "+std::to_wstring(need)+L" round it";
    case Salvage: return L"Break all "+std::to_wstring(need);
    case Captive: return s->extra.name?L"Bring "+widen(s->extra.name)+L" home":std::wstring(L"Bring the captive home");
    case Escort: return s->extra.name?L"See "+widen(s->extra.name)+L" to town":std::wstring(L"See the cart to town");
    case Lost: return s->extra.name?L"Find "+widen(s->extra.name):std::wstring(L"Find them");
    case Calm: return L"Give the spirit its rest";
    default: return L"";
    }
}
int noticeDifficulty(const ServerUpdates::ScarPassage &e,std::wstring *word) {
    const unsigned state=unsigned((e.anchor>>32)&255);
    int marks=(state&NoticeHard)?3:(e.layer==Cull || (e.layer==Supply && mineSpecimen(int(e.discoveries))<0))?1:2;
    const wchar_t *says=marks==3?L"Hard":marks==2?L"Below ground":L"Steady";
    if(e.layer==ScenarioLayer) {
        const int id=passageId(e);
        const auto *s=scenario(id);
        marks=s?(s->tier==Common?1:s->tier==Uncommon?2:3):2;
        says=!s?L"A long road":s->tier==Legend?L"Legendary":s->tier==Rare?L"Hard":s->tier==Uncommon?L"Dangerous":L"Steady";
        if(!s && id>FirstExpedition)marks=3;
    }
    if(word)*word=says;
    return marks;
}
std::wstring noticeTime(const ServerUpdates::ScarPassage &e) {
    const unsigned state=unsigned((e.anchor>>32)&255);
    if(e.layer!=ScenarioLayer)return (state&NoticeYours)?L"Yours until it is done":L"Posted today; down at dawn";
    const int id=passageId(e);
    const bool trip=id>=FirstExpedition && id<FirstExpedition+ExpeditionKinds;
    if(state&NoticeYours)return trip?L"Yours for about two weeks":L"Yours for about a week";
    const auto *s=scenario(id);
    const wchar_t *when=s && s->when==Night?L"; after dark":s && s->when==Dusk?L"; at dusk":L"";
    return std::wstring(L"Up for about six days")+when;
}
} }