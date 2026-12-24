// Included inside cube::vigil. The world owns story objects and choices.
// Visitors own their drink, reinforcement, discoveries of loot and gifts.
namespace {
constexpr int lords[]={6,10,12,15};
bool take(Record &r,int i,Passport &b) {
    const auto story=r.story,quests=r.quests;
    switch(i) {
    case 0:if(!b.ashen){b.ashen=1;++b.charges;return true;} break;
    case 2:r.quests|=Cell;break;
    case 3:r.quests|=Loretta;break;
    case 11:r.quests|=OldCell;break;
    case 14:if(has(r.bosses,Lords|bit(14)))r.story|=ArchiveKey;break;
    case 16:if(r.bosses&bit(16))r.story|=Path;break;
    case 17:if(r.bosses&bit(17))r.story|=Eyes;break;
    case 25:if(r.bosses&bit(25))r.story|=Envoy;break;
    default:return false;
    }
    return r.story!=story||r.quests!=quests;
}
bool converse(Record &r,int i,int k,int choice) {
    auto &q=r.quests;
    const auto story=r.story,quests=q;
    switch(i) {
    case 1:
        if(k==Secondary) {
            if((q&Loretta)&&!(q&Grief))q|=Grief;
            else if((q&Grief)&&!(q&(Sent|Stay)))q|=choice?Stay:Sent;
        } else if((r.story&Eyes)&&!(r.story&Sight)&&choice)r.story|=Sight;
        else if(has(q,0xf0000000u))r.story|=Crown;
        break;
    case 2:if(q&Cell)q|=Freed;break;
    case 3:q|=Tower;break;
    case 4:q|=Meeting;break;
    case 5:
        if(k==FirstNPC)r.story|=Scrap;
        else if(k==Secondary&&(q&Tower)) {
            if(q&Patches)q|=Armour;else q|=Well;
        } else if(k==Tertiary)q|=Patches;
        break;
    case 7:if(has(q,Meeting|Horace)&&!(q&(Tell|Quiet)))q|=choice?Tell:Quiet;break;
    case 9:
        if(k==Secondary&&(q&Armour))q|=Soup;
        else if(k==Tertiary)q|=Pilgrim;
        else if(has(q,Quiet|Pilgrim))q|=Safe;
        break;
    case 11:if(has(q,OldCell|Soup))q|=PromiseKept;break;
    case 13:
        r.story|=Banner;
        if(has(r.bosses,Lords))r.story|=Basin;
        break;
    case 20:
        if((r.bosses&bit(20))&&(r.story&Sight)&&!(r.story&End))r.story|=Release;
        break;
    case 21:case 23:
        if(k==FirstNPC&&(r.story&Blood)&&!(r.story&Pigment)) {
            r.story|=Pigment;q|=choice?Nameless:Name;
        }
        break;
    case 24:q|=Trust;break;
    case 26:if(q&Trust)q|=Delivered;break;
    case 27:
        if(k==Secondary) {
            if((q&Delivered)&&!(q&(Pardon|Refuse)))q|=choice?Refuse:Pardon;
        } else if(r.bosses&bit(28))q|=Pardon;
        break;
    }
    return story!=r.story||quests!=q;
}
void finale(World &w,ServerUpdates &out) {
    auto &v=*w.m_vigil;
    v.scene[20]=5;v.director[20]=37600;notify(w,out,20);
}
bool ritual(Record &r,int i) {
    const unsigned before=r.story;
    switch(i) {
    case 0:r.story|=Drawn;break;
    case 7:r.story|=Chalice;break;
    case 13:if(before&Basin)r.story|=Vows;break;
    case 19:r.story|=Bell;break;
    case 20:if((r.bosses&bit(20))&&!(before&End))r.story|=Inherit;break;
    case 27:if(r.bosses&bit(27))r.story|=Egg;break;
    }
    return before!=r.story;
}
bool operate(Record &r,int i){
    const unsigned before=r.story;
    switch(i) {
    case 11:if(before&Path)r.story|=Meditation;break;
    case 15:r.story|=Return;break;
    case 21:if(before&Contraption)r.story|=Stairs;break;
    case 23:r.story|=Winch;break;
    }
    return before!=r.story;
}
}
