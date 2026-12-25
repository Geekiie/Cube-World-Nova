// A traveler may find the sites in any order. No global campaign flags
// should be required, and travel cannot reveal an undiscovered fire.
inline void localRoutes(Log &log) {
    for(int i=0;i<Count;++i) {
        Record route{};
        int j=(i+1)%Count;
        log.check(accessible(route,i) && !lit(route,i) && !travel(route,i,j),i,"first visit from wild land");
        light(route,i);
        log.check(lit(route,i) && !lit(route,j) && !travel(route,i,j),i,"isolated discovery");
        light(route,j);
        log.check(travel(route,i,j) && travel(route,j,i) && !travel(route,i,i),i,"return journey");
    }
}
