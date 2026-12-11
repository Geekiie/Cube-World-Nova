#pragma once
#include <algorithm>
#include <climits>

namespace cube::wollay::orders {
enum Goods { Supper, CooperHoop };
enum ErrandActivity { TakingOrder=5, AtTheCounter, CarryingGoods, RegularBringingGoods, Unpacked, EatingSupper };
constexpr int FamilyTag=0x484f0000;
constexpr int FieldhandTag=0x4e460000, WorkingDoor=11, OpenStall=12, DoorReach=13, StallReach=14;
enum DoorTrade { GardenTrade, LinenTrade, CooperTrade, OvenTrade, StableTrade };
inline int doorActivity(int a){return a==DoorReach?WorkingDoor:a==StallReach?OpenStall:a;}
// Still on the way (HouseholdWalk has not reached its stop): what speech may say while walking.
// ShelterRun: heading in out of the rain. HeadingHome: back to the house (evening, night or
// after a turn outside). HeadingOut: out to the door step or garden strip. ErrandThere: standing
// at the errand's destination. Older builds read these as unknown and fall back to no line.
constexpr int ShelterRun=15, HeadingHome=16, HeadingOut=17, ErrandThere=18;
// 2.2.9: two people met at an errand's end talking, face to face: the one speaking, and the one
// listening (HouseholdWalk pairs them; the client gestures for the speaker).
constexpr int Chatting=19, ChatListening=20;
// 2.2.9: the hand gesture a tag asks for while its creature stands idle: 1 talking, 2 writing.
// Guild hall actors (0x4744 family, TownGuild.h PoseTalk / PoseWrite bits) and chatting households.
inline int talkPose(int tag) {
    if((tag&0xffff0000)==0x47440000) return (tag&0x8000)?1:(tag&0x4000)?2:0;
    if((tag&0xffff0000)==FamilyTag) return ((tag>>8)&255)==Chatting?1:0;
    return 0;
}
inline bool tendingDoor(int tag) {
    const int a=doorActivity((tag>>8)&255);
    return (tag&0xffff0000)==FamilyTag && (a==WorkingDoor || a==OpenStall);
}
enum CropRound { Homeward, ToField, Tending, WithCrop, AtStoop, ReturningEmpty };
inline bool fieldhand(int tag){return (tag&0xffff0000)==FieldhandTag;}
inline int fieldLoad(int tag){return fieldhand(tag) && ((tag>>8)&255)==WithCrop?(tag&255):0;}
inline int carried(int tag) {
    if ((tag&0xffff0000)!=FamilyTag) return 0;
    const int trade=tag&255,activity=(tag>>8)&255;
    if(trade!=0 && trade!=2)return 0;
    if(activity==TakingOrder || activity==AtTheCounter)return trade==0?1:2;
    if(activity==CarryingGoods || activity==RegularBringingGoods || activity==EatingSupper)return trade==0?3:4;
    return 0;
}
constexpr int PantryDish=0x484d5301, WorkshopBarrel=0x484d5302;
constexpr int SellerTag=0x5c000000, NameMask=511, Returning=512;
inline bool remembers(int tag) {return (tag&0xfc000000)==SellerTag;}
inline int rememberedTag(int shopper,bool regular) {return SellerTag|((shopper|(regular?Returning:0))<<16);}
inline int lastCustomer(int tag){return (tag>>16)&NameMask;}
inline bool regular(int tag){return ((tag>>16)&Returning)!=0;}
struct House {
    int version=1,preparedDay=-1,paidDay=-1,visits=0,delivered=0,shelf=0,mealDay=-1,purse=0;
    bool sound() const {
        return version==1 && preparedDay>=-1 && paidDay>=-1 && paidDay<=preparedDay &&
            visits>=0 && delivered>=0 && delivered<=visits && visits-delivered<=1 &&
            shelf>=0 && shelf<=3 && mealDay>=-1 && purse>=0 && purse<=3;
    }
    bool carrying() const {return visits>delivered;}
};
struct Counter {
    int version=1,last=-1,repeated=0,copper=0;
    long long hoopWatch=-1;
    bool sound() const {
        return version==1 && last>=-1 && last<=NameMask && repeated>=0 && repeated<=1 &&
            copper>=0 && hoopWatch>=-1;
    }
};
inline bool packForWork(House &h,int day) {
    if (day<0 || h.preparedDay>=day || h.carrying()) return false;
    h.preparedDay=day;h.purse=std::min(3,h.purse+1);return true;
}
inline bool exchange(House &h,Counter &c,int code,Goods goods,int day,long long watch,int marketUnits,bool oreHoop=false) {
    if (code<0 || code>NameMask || h.preparedDay!=day || h.paidDay>=day || h.carrying() ||
        h.purse<1 || h.visits==INT_MAX || c.copper==INT_MAX) return false;
    if (goods==Supper ? marketUnits<1 : (!oreHoop && c.hoopWatch>=watch)) return false;
    --h.purse;++h.visits;h.paidDay=day;
    c.last=code;c.repeated=h.visits>1;++c.copper;
    if (goods==CooperHoop)c.hoopWatch=watch;
    return true;
}
inline bool bringHome(House &h) {
    if (!h.carrying())return false;
    h.delivered=h.visits;h.shelf=std::min(3,h.shelf+1);return true;
}
inline bool serveSupper(House &h,int day) {
    if (!h.shelf || h.mealDay>=day)return false;
    --h.shelf;h.mealDay=day;return true;
}
}
