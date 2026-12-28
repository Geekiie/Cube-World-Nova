#pragma once
namespace cube::tavern {
// Lantern Dice is a friendly table game. Its rolls and points stay in the
// conversation. Neither purse nor world RNG is touched, even in co-op.
struct Dice {
    static constexpr int goal=20;
    unsigned state=1;
    int bank[2]{},turn=0,last=0,side=0,winner=-1;
    unsigned long long due=0;
    void start(unsigned seed) { *this=Dice{};state=seed?seed:1; }
    int face() {
        state^=state<<13;state^=state>>17;state^=state<<5;
        return 1+int(state%6);
    }
    enum Beat { Invite, Rolled, Lost, Saved, Won } beat=Invite;
    int actor=0,amount=0;
    bool move(bool bankIt,unsigned long long now) {
        if(winner>=0 || now<due || (bankIt && turn==0))return false;
        actor=side;
        if(!bankIt) {
            last=face();
            if(last!=1) {
                turn+=last;
                if(bank[side]+turn<goal) {
                    beat=Rolled;due=now+(side?850:230);
                    return true;
                }
            }
        }
        amount=turn;
        if(!bankIt && last==1)beat=Lost;
        else {
            bank[side]+=turn;beat=Saved;
            if(bank[side]>=goal){winner=side;beat=Won;}
        }
        turn=0;side=1-side;due=now+(side?950:380);
        return true;
    }
    void respond(unsigned long long now) {
        if(side && winner<0 && now>=due) {
            const int target=bank[0]>=16?goal-bank[1]:bank[0]>bank[1]?10:7;
            move(turn>=target,now);
        }
    }
};
}
