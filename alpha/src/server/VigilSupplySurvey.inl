// A traveler learns the portable kit at a local campfire. Supply identities
// and allocation limits are the same in every regional version of a site.
inline void supplies(Log &log) {
    for(int i=0;i<goods::Total;++i) {
        const auto &entry=goods::book[i];
        log.check(entry.name && *entry.name && entry.tip && *entry.tip &&
                  entry.price>=0 && entry.copper>=0,-1,"provision catalog",i);
    }
    Passport book;
    book.azure=1;
    book.shards=Shards;
    for(unsigned n=0;n<=11;++n) {
        book.upgrades=n;
        for(unsigned blue=0;blue<=book.capacity();++blue) {
            book.bag.allotted=static_cast<unsigned char>(blue);
            book.refill();
            log.check(book.sane() && book.left(true)==blue && book.left()+blue==book.capacity(),
                      -1,"valid refill and allocation",int(n));
        }
        ++book.bag.allotted;
        log.check(!book.sane(),-1,"refuse excess allocation",int(n));
    }
}
