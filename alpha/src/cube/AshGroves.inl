static void growAshGrove(World &world,Zone &zone,int x,int y,int z,unsigned key)
{
    const int direction=(key>>11)&3;
    const int alongX[]={1,0,-1,0},alongY[]={0,1,0,-1};
    const int dx=alongX[direction],dy=alongY[direction];
    auto paint=[&](int u,int v,int h,const Color &color,int type) {
        solid(world,zone,x+dx*u-dy*v,y+dy*u+dx*v,z+h,color,type|32);
    };
    const int kind=int(key%19);
    const Color charred(69,62,74),bark(94,82,87),heart(148,123,110),lichen(124,141,132);
    if(kind<7)return;
    if(kind<11) {
        // Broken tilted shale fins; their feet bite into the hillside.
        for(int i=0;i<3;++i) {
            int height=2+int((key>>(4*i+3))%5);
            for(int h=-2;h<height;++h)for(int j=0;j<(height-h+1)/3+1;++j)
                paint(i*3+h/4,j-i+int((key>>19)&1),h,h==height-1?Color(143,128,137):Color(84+i*5,77+i*4,94+i*4),BlockRock);
        }
        return;
    }
    const int height=kind<14 ? 3+int(key%4) : 10+int((key>>15)%10);
    auto reach=[&](int u,int v,int h,int du,int dv,int size) {
        for(int t=0;t<size;++t) {
            int level=h+(t*3+1)/4,side=v+dv*((t+1)/3);
            paint(u+du*t,side,level,t+1==size?heart:bark,BlockTree);
            if(t+1<size)paint(u+du*t,side,level+1,charred,BlockTree);
            if(dv && (t+1)%3==0)paint(u+du*t,side-dv,level,charred,BlockTree);
        }
    };
    // Bent ash trunks fork above the breast, with a downwind snag on one side.
    for(int h=-2;h<height;++h) {
        const int lean=(std::max)(0,h)/5;
        paint(lean,0,h,h==height-1?heart:bark,BlockTree);
        if(h<height*2/3 || h%5==0)paint(lean-1,0,h,charred,BlockTree);
        if(h<height/2)paint(lean,1,h,h==2 && (key&16)?lichen:bark,BlockTree);
    }
    for(int n=0;n<3;++n) {
        paint(-n,0,(1-n)/2,charred,BlockTree);
        paint(0,-n,1-n/2,bark,BlockTree);
    }
    if(height>8) {
        int lower=height/2,upper=height*3/4;
        reach(lower/5,0,lower,-1,-1,4+int(key%4));
        reach(upper/5,0,upper,1,1,4+int((key>>5)%5));
        int t=height-3;
        for(int n=0;n<4;++n)paint(t/5,n,t+n/2,n==3?heart:charred,BlockTree);
    }
}
