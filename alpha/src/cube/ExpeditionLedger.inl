// Keep the original clear/survey prefix and the opportunity to collect its new vault.
struct Ledger {
    int version=2,clear=0,survey=0;
    unsigned char stage[MaxFloors]={};
    unsigned char reserved[2]={};
};
static_assert(sizeof(Ledger)==28);
template<class Reader> bool unpackLedger(Reader &bytes,Ledger &ledger) {
    const bool original=bytes.size()==3*sizeof(int);
    if(!original && bytes.size()!=sizeof(Ledger))return false;
    ledger=Ledger{};
    bytes.read(&ledger,original?3*sizeof(int):sizeof(ledger));
    if(original){if(ledger.version!=1)return false;ledger.version=2;}
    return ledger.version==2;
}
inline int signalByte(int stage,bool cleared,bool prepared=false){return 32+2*stage+(prepared?1:0)+(cleared?64:0);}
inline bool needsFieldKit(int reach){return reach==2 || reach==5 || reach==8;}
inline unsigned kitBit(int reach){return reach==2?32u:reach==5?64u:reach==8?128u:0u;}
inline bool kitPrepared(unsigned record,int reach) {
    return (record&kitBit(reach))!=0 || ((record&15)==unsigned(reach) && (record&16)!=0);
}
inline unsigned char prepareKit(unsigned record,int reach) {
    return static_cast<unsigned char>(record|kitBit(reach)|((record&15)==unsigned(reach)?16u:0u));
}
inline unsigned char nextSignal(unsigned record) {
    const unsigned next=(record&15)+1;
    return static_cast<unsigned char>((record&224)|next|((record&kitBit(int(next)))?16u:0u));
}
inline unsigned char fixtureSignal(int role,unsigned record,bool clear) {
    const int stage=record&15;
    const int state=signalByte(stage,clear,kitPrepared(record,stage));
    return static_cast<unsigned char>(state|((role>=32 && kitPrepared(record,role-32))?128:0));
}
