// Route-scale spaces beyond the High Wall. Actual passage width comes
// from the walk surface, so the interior is cut through these masses
// even at a turn or change of elevation.
void Plan::earlyDistricts() {
    const RGB darker=glaze(p.rock,iron),stone=glaze(p.wall,p.rock),
        pale=glaze(p.wall,p.edge);
    auto vault=[&](int x,int y,int w,int d,int base,int peak,bool along) {
        if(!contains(x,y,max(w,d)+7))return;
        for(int t=-d;t<=d;++t)for(int k=-w;k<=w;++k) {
            int a=x+(along?k:t),b=y+(along?t:k);
            int h=peak-k*k/(w*2),bay=(t+d)%12;
            bool shaft=abs(k)==w;
            if(shaft) {
                int low=min(base,level(a,b));
                post(a,b,low,h,bay<2?p.wall:stone);
                for(int z=base+3;z<h-3;z+=8) {
                    post(a,b,z,z+1,darker);
                    if(bay==5||bay==6)post(a,b,z+2,z+5,iron);
                }
            }
            post(a,b,h-(bay<=1?2:0),h+3,bay<=1?glaze(pale,stone):darker);
            if(abs(k)==w-1&&bay<=1) {
                post(a,b,min(level(a,b),base),h,p.wall);
                post(a,b,h-5,h-4,pale);
            }
            if(abs(k)==w-2&&bay==7) {
                int z=base+5;
                post(a,b,min(level(a,b),base),z,iron);
                dot(a,b,z+1,brass);light(a,b,z+2,i==9||i==10);
            }
        }
    };
    auto bulk=[&](int x,int y,int a,int b,int z,int top,int end,int gap) {
        int n=max(abs(a-x),abs(b-y));
        if(!n||!contains((x+a)/2,(y+b)/2,n/2+8))return;
        int vx=int(abs(a-x)<abs(b-y)),vy=1-vx;
        for(int k=0;k<=n;++k) {
            int u=x+(a-x)*k/n,v=y+(b-y)*k/n,h=top+(end-top)*k/n;
            int bay=k%gap;
            int w=bay<=2?3:1;
            for(int t=-w;t<=w;++t) {
                int px=u+vx*t,py=v+vy*t;
                if(!contains(px,py))continue;
                int low=min(z,level(px,py));
                post(px,py,low,h,bay<=2?p.wall:stone);
                if(abs(t)==w)for(int j=h-6;j>low+4;j-=11) {
                    dot(px,py,j,pale);
                    if(bay==gap/2)post(px,py,j-3,j-1,darker);
                }
                post(px,py,h,h+1+int(bay<=2),i==9||i==10?0xb4c6dc:pale);
            }
        }
    };
    switch(i) {
    case 3: {
        // Charred timber houses enclose the way down from the gate.
        // A sweat-black gallery above the alley leads to the gibbet.
        for(int n=0;n<5;++n) {
            int x=-217+16*n,y=191+n%2*8,h=14+n%3*5;
            int floor=level(x,y);
            if(!contains(x,y,26))continue;
            tenement(x,y,8,9,h);
            for(int s:{-1,1}) {
                int u=x+s*7;
                post(u,y+9,floor-5,floor+h,timber);
                beam(u,y+9,floor+h-4,x,y+9,floor+h+6,oak);
                beam(u,y+9,floor+2,x,y+9,floor+8,timber);
            }
            beam(x-8,y+9,floor+8,x+8,y+9,floor+8,oak);
            if(n==1||n==3)cages(x,y+11,floor+10,1,true);
        }
        // Patchwork roofs over the gibbet and two exposed wall plates.
        for(int n=0;n<3;++n) {
            int x=-218+32*n,y=204-n*2,h=level(x,y)+19+n*2;
            for(int k=-7;k<=7;++k) {
                int t=h-abs(k)/2;
                beam(x+k,y-9,t,x+k,y+3,t-2,k%3?timber:oak);
                if(k%3==0)beam(x+k,y-9,t-1,x+k,y+4,t-3,oak);
            }
            for(int s:{-1,1}) {
                int a=x+s*6;
                post(a,y+2,min(h-9,level(a,y+2)),h-4,timber);
                beam(a,y+2,h-10,x,y+2,h-3,oak);
                beam(a,y+2,h-5,a,y-10,h-4,timber);
            }
        }
        vault(-68,66,9,22,-9,8,false);
        vault(-54,119,9,29,-10,8,true);
        bulk(-138,68,-87,91,-9,9,19,10);
        for(int j=0;j<9;++j) {
            int x=-82+j*10,y=91-j%2*12;
            if(j%3==2)tenement(x,y,7,9,21);
            int z=level(x,y);
            post(x,y,z-5,z+8,timber);post(x,y,z+8,z+10,iron);
            beam(x,y,z+5,x+7,y,z+7,oak);
        }
        // The cemetery is a separate enclosure with a fallen wall,
        // white-barked tree and graves below the giant's watch line.
        bulk(-248,-56,-246,-116,-5,11,14,12);
        bulk(-246,-116,-191,-123,-4,14,13,11);
        oakTree(-238,-95,26,0xa28c65);
        for(int y=-112;y<=-67;y+=7)for(int x=-239;x<=-198;x+=9) {
            int t=int(grain(x,y)%4);
            if(!alley(i,x+t,y))grave(x+t,y,3+t,2-t);
        }
        arch(-206,-85,5,10,12,false,true);
        // Low stone arch to the fire demon yard and a plank crossing
        // above the steep detour back to the tower.
        bulk(174,-49,232,-48,-13,19,23,13);
        bulk(182,-118,184,-46,-11,20,18,14);
        bulk(189,-134,233,-142,-4,17,24,12);
        for(int j=0;j<5;++j) {
            int x=129+j*13;
            pillar(x,62,-18,30,1);
            beam(x,62,7,x+12,63,12,oak,1);
            if(j<3)cages(x,62,5,1,true);
        }
        for(int y=-130;y<-83;y+=9) {
            int z=level(198,y);
            beam(193,y,z+1,202,y+3,z+9,glaze(timber,darker),1);
            beam(202,y+3,z+9,209,y,z+7,iron);
        }
        break;
    }
    case 4: {
        // Scree ledges fall behind the ravine's lip. At the halfway
        // bastion the wall turns to form a court behind the two sentries.
        bulk(-227,-120,-165,-127,8,34,32,12);
        bulk(-165,-127,-158,-88,7,32,31,11);
        bulk(-228,-120,-215,-75,7,34,23,9);
        arch(-193,-87,14,12,13);
        for(int n=0;n<10;++n) {
            int x=-266+n*5,y=-79+n*7;
            ridge(x,y,12,17+n%4*3,4);
            if(n==3||n==7)oakTree(x+7,y-6,21,0x92512e);
        }
        // Collapsed school and the Black Knight's keep. Through broken
        // faces one sees a second corridor rather than a dead-end wall.
        bulk(158,-5,227,1,-2,12,21,11);
        bulk(227,1,227,51,-5,21,18,11);
        bulk(227,51,205,61,-5,18,11,10);
        // Bent limbs shelter the path above the half-flooded posts.
        for(int n=0;n<6;++n) {
            int x=105+13*n,y=n%2?76:119;
            if(!contains(x,y,34)||alley(i,x,y))continue;
            int z=level(x,y),sign=n%2?1:-1;
            oakTree(x,y,21+int(grain(n,5)%14),n%3?0x886138:0x604b31);
            beam(x,y,z+10,x+6,y+sign*10,z+18,timber,1,BlockTree);
            beam(x+6,y+sign*10,z+18,x-2,y+sign*15,z+22,oak,0,BlockTree);
        }
        vault(211,30,12,16,0,19,true);
        tower(193,5,11,26,false);
        for(int x=-71;x<60;x+=28) {
            int y=30+int(grain(x,i)%17);
            int z=level(x,y);
            if(!contains(x,y,30))continue;
            arch(x,y,z-2,14,13,false,x<0);
            if(x< -20)ridge(x-4,y+11,9,12,2);
            if(x>0)beam(x-11,y,z+15,x-16,y-26,z+8,stone,1);
        }
        for(int n=0;n<17;++n) {
            int x=-125+n*13,v=143+int(grain(n,9)%37);
            if(alley(i,x,v))continue;
            if(n%4==1)oakTree(x,v,18,0x955f36);
            else ridge(x,v,6,5+n%3*3,-2);
        }
        break;
    }
    case 5: {
        // Cemetery gates, return to the well, and linked chapel eaves.
        // The crossing is high enough to reveal the flooded giant aisle.
        bulk(-201,301,-208,252,-1,8,17,9);
        bulk(-239,201,-193,172,9,30,34,14);
        bulk(-141,111,-82,108,7,34,29,11);
        vault(-114,115,10,22,5,34,true);
        for(int s:{-1,1}) {
            int x=s*114;
            bulk(x,-138,x,81,-10,73,52,19);
            bulk(x,-138,s*68,-169,4,73,76,13);
            for(int y=-118;y<56;y+=27) {
                int v=level(x,y);
                pillar(x,y,min(-4,v),77-min(-4,v),3);
                beam(s*114,y,62,s*72,y,77,pale,1);
                beam(s*114,y,52,s*72,y,74,stone,2);
                beam(s*110,y,61,s*105,y,87,p.wall,1);
            }
        }
        // A continuous offset crossing between high roof and rafters.
        for(int k=0;k<6;++k) {
            int x=-129+k*37;
            int y=-86+k%3*6;
            post(x,y,min(0,level(x,y)),60,darker);
            beam(x,y,35,x+14,y,54,p.wall,1);
            beam(x+37,y,35,x+14,y,54,p.wall,1);
            box(x,y,56,2,2,5,stone);
        }
        bulk(-191,-61,-142,-110,20,63,59,12);
        bulk(-191,-61,-222,6,21,63,65,12);
        bulk(113,-142,196,-110,2,70,58,18);
        bulk(197,-110,215,-7,4,58,48,14);
        // Diagonal springers follow the chapel ridge above the gallery.
        for(int n=0;n<4;++n) {
            int y=-109+n*11;
            for(int s:{-1,1}) {
                int x=-144+s*14;
                post(x,y,min(32,level(x,y)),54,p.wall);
                beam(x,y,51,-144,y,68,stone,1);
                beam(x,y,54,-144,y,71,pale);
                post(x-s,y+1,41,45,iron);
                light(x-s,y+1,46);
            }
        }
        vault(167,-35,12,28,23,69,true);
        for(int y=68;y<=108;y+=16) {
            for(int x=-86;x<96;x+=24) {
                if((x+y)%3==0)continue;
                pillar(x,y,-14,43,2);
                beam(x,y,21,x+12,y,31,p.wall,1);
                beam(x+24,y,21,x+12,y,31,p.wall,1);
            }
        }
        break;
    }
    case 6: {
        // Drowned store and the perched gallery behind the Old Wolf.
        bulk(-290,39,-289,78,-12,11,14,9);
        bulk(-289,78,-266,78,-12,14,13,8);
        bulk(-290,39,-266,39,-12,11,8,10);
        vault(-277,59,12,16,-9,12,true);
        for(int s:{-1,1}) {
            pillar(-33+s*10,-186,34,31,1);
            beam(-33+s*10,-186,64,-33,-186,71,pale,1);
        }
        bulk(-50,-192,-21,-192,22,69,68,9);
        // Buttress the flooded ascent on the side away from the pools.
        for(int n=0;n<4;++n) {
            int x=97+n*12,y=-148+n*2;
            pillar(x,y,min(-8,level(x,y)),41-n*2,2);
            beam(x,y,17,x-6,y+8,28,stone,1);
            beam(x-6,y+8,28,x+6,y+8,28,p.wall,1);
            post(x-2,y+3,min(-5,level(x-2,y+3)),7,stone);
            light(x-2,y+3,8);
        }
        vault(-35,-181,10,15,44,66,false);
        for(int n=0;n<5;++n) {
            int x=-164+39*n;
            arch(x,93, -9,19,15,false,n%2);
            if(n%2==0)ridge(x,101,9,13,-3);
        }
        for(int n=0;n<3;++n) {
            auto q=brazier(n);
            int x=q.x,y=q.y,z=level(x,y);
            for(int s:{-1,1}) {
                int u=x+s*(14+n);
                bulk(u,y+13,u,y-15,z-10,z+4+n*2,z+13,9);
                beam(u,y-8,z+7,x+6*s,y-18,z+14,p.wall);
            }
        }
        // Watchers' mausoleum roof. Vents shed narrow light on the
        // scarred flags and lift the rafters above the crossed blades.
        for(int y=-84;y<=-12;++y)for(int x=-39;x<=39;++x) {
            int z=39-abs(x)/3;
            if(abs(x)==36)post(x,y,-2,z,stone);
            if(abs(x)<2&&y%21<=-13)continue;
            post(x,y,z,z+3,y%7==0?p.wall:darker);
        }
        break;
    }
    case 7: {
        vault(-242,-167,29,75,-3,58,false);
        vault(-101,-117,19,40,0,46,true);
        vault(-221,15,20,34,-8,16,true);
        vault(-147,35,12,17,-9,12,true);
        vault(-68,83,14,30,0,28,false);
        vault(169,138,20,34,-14,16,false);
        for(int s:{-1,1})for(int k=0;k<6;++k) {
            int x=139+k*11,y=138+18*s;
            post(x,y,-17,13,p.wall);
            beam(x,y,7,x+5,y,12,stone,1);
            beam(x+11,y,7,x+5,y,12,stone,1);
            post(x,y-s,-14,-9,iron);
            light(x,y-s,-8);
        }
        bulk(-184,19,-144,25,-10,13,22,9);
        for(int n=0;n<10;++n) {
            int x=-240+n*11,y=-93+(n%3)*5;
            arch(x,y,-9,6,24,false,n==4);
            beam(x,y,21,x-13,y-18,33,stone,1);
        }
        // Suspended bridge stanchions, sagging ropes and uneven ribs.
        // Leave a full five-tile-wide free bridge for companions.
        for(int y=55;y<=146;++y) {
            int x=44+(y-54)*7/92,z=level(x,y);
            for(int s:{-1,1}) {
                int u=x+s*6;
                int h=7+sq(y-101)/290;
                post(u,y,z-2,z-1,timber);dot(u,y,z+h,oak);
                if(y%5==0)post(u,y,z,z+h,timber);
                if(y==55||y==146)post(u,y,z-12,z+17,iron);
            }
        }
        break;
    }
    case 8: {
        vault(118,170,13,32,1,27,false);
        vault(30,161,13,26,1,27,true);
        for(int n=0;n<4;++n) {
            int y=122+n*15;
            pillar(-82,y,min(-15,level(-82,y)),49,2);
            beam(-82,y,19,-95,y,32,stone,2);
            beam(-95,y,32,-112,y,31,p.wall,1);
            if(n%2)beam(-82,y,12,-91,y-9,27,darker,1);
        }
        vault(-155,164,15,22,11,35,true);
        vault(-111,90,14,28,9,31,false);
        bulk(61,188,71,127,-9,22,20,9);
        bulk(-215,143,-190,81,-7,40,33,10);
        // The returning cliff curls behind the crossbow overlook. Its
        // embrasure opens west, aligned with the great timber shaft.
        bulk(308,-94,312,-176,0,26,40,11);
        bulk(312,-176,251,-189,2,40,37,9);
        for(int n=0;n<7;++n) {
            int x=250+8*n,y=-107+n%2*3;
            pillar(x,y,min(0,level(x,y)),31,1);
            if(n<5)beam(x,y,26,x+8,y,31,stone,1);
        }
        for(int n=0;n<8;++n) {
            int x=-176+n*41,y=110+(n%3)*9;
            if(!contains(x,y,76))continue;
            beam(x,y,level(x,y),x-9,y-3,43,glaze(timber,darker),2);
            beam(x-9,y-3,43,x+23,y-27,65,timber,1);
            beam(x+23,y-27,65,x+56,y-24,72,glaze(timber,iron),2);
            beam(x+12,y-22,59,x+6,y-49,54,oak);
        }
        break;
    }
    case 9: {
        // The upper ward passes over two lanes of blue-lit windows.
        // Only the lower culverts communicate with the channel.
        bulk(-181,82,-121,99,2,32,31,13);
        bulk(-186,77,-214,-32,7,37,33,11);
        bulk(-244,107,-250,22,-18,14,26,13);
        bulk(202,89,199,-8,-4,29,41,15);
        bulk(122,95,70,112,-8,25,36,12);
        vault(116,181,13,35,-24,-1,false);
        vault(142,169,11,17,-22,2,true);
        vault(-184,-56,15,33,3,37,true);
        // Broken line of high gables beyond the narrow west street.
        for(int j=0;j<8;++j) {
            int x=-279+17*j,y=-89-int(grain(j,45)%24);
            if(!contains(x,y,46))continue;
            tenement(x,y,9,11,32+int(grain(x,j)%28),true);
            if(j==1||j==5)monument(x+8,y-15,10,73+j*3,1);
        }
        for(int j=0;j<6;++j) {
            int x=-205+j*21,y=120-7*j;
            if(x>=-101)continue;
            tenement(x,y,10,8,25+j*2,true);
            beam(x+8,y,level(x,y)+13,x+25,y-7,level(x,y)+16,stone,1);
        }
        for(int n=0;n<6;++n) {
            int x=89+19*n,y=-222+(n%3)*11;
            pillar(x,y,8,51,2);
            arch(x+9,y,26,10,22,false,n==3);
            if(n%2==0)monument(x,y-25,9,49+n*7,1);
        }
        break;
    }
    case 10: {
        // The spinning stair lands on an elevated ring. Two buttresses
        // connect it to the upper doorway and the giant's side gallery.
        for(int y=262;y<=313;++y)for(int x=89;x<=144;++x) {
            int d=sq(x-117)+sq(y-289);
            if(d<sq(21)||d>sq(26))continue;
            post(x,y,min(-31,level(x,y)),0,d>sq(25)?p.wall:darker);
            dot(x,y,1,pale);
        }
        // Balustrades around the stair, punctuated by stone flowers.
        for(int d=0;d<42;++d) {
            double t=.1496*d;
            int x=117+int(23*std::cos(t)),y=289+int(23*std::sin(t));
            if(alley(i,x,y))continue;
            post(x,y,1,d%4?3:6,stone);
            dot(x,y,d%4?4:7,pale);
            if(d%4==0)box(x,y,6,1,1,1,p.wall);
        }
        for(int j=0;j<6;++j) {
            int x=165+j*19,y=159-j*16;
            if(!contains(x,y,47))continue;
            tenement(x,y,10,10,34+int(grain(x,j)%31),true);
            if(j==3||j==5)monument(x+10,y-11,11,92-j*4,1);
        }
        bulk(61,223,100,285,-38,24,12,12);
        bulk(52,264,86,304,-40,14,7,11);
        bulk(-165,97,-114,149,2,57,61,13);
        bulk(-175,87,-179,11,2,68,58,10);
        bulk(-179,11,-123,-37,2,58,70,11);
        vault(-136,52,24,28,40,81,true);
        vault(99,6,14,49,2,46,false);
        for(int j=0;j<5;++j) {
            int x=-140+j*23;
            pillar(x,108,5,60,2);
            beam(x,108,59,x+12,108,75,p.wall,1);
            beam(x+23,108,59,x+12,108,75,p.wall,1);
        }
        for(int s:{-1,1}) {
            bulk(s*66,57,s*69,-82,1,57,51,14);
            for(int j=0;j<5;++j) {
                int y=43-j*27;
                beam(91*s,y,18,64*s,y,51,stone,2);
                beam(91*s,y,24,64*s,y,58,pale,1);
            }
        }
        break;
    }
    }
}

// Small vignettes seen from the newly occupied rooms. They belong to
// the room even when an item has been taken or a character has left.
void Plan::earlyDetails() {
    const RGB soot=glaze(iron,p.rock),stone=glaze(p.wall,p.rock);
    auto table=[&](int x,int y,int width,int dz) {
        if(!contains(x,y,width+4))return;
        int z=level(x,y)+dz;
        for(int s:{-1,1})for(int v:{-1,1})
            post(x+width*s,y+v,min(z,level(x+width*s,y+v)),z+1,timber);
        box(x,y,z+2,width,1,1,oak);
        for(int t=1-width;t<width;t+=3) {
            dot(x+t,y,z+3,slate);dot(x+t,y+1,z+3,grain(t,y)%2?bone:brass);
        }
    };
    switch(i) {
    case 3:
        for(int j=0;j<6;++j) {
            int x=-211+14*j,y=202+j%2*6,z=level(x,y);
            if(!contains(x,y,15))continue;
            beam(x,y,z+12,x+7,y+2,z+9,iron);
            post(x+7,y+2,z+5,z+9,iron);
            if(j%3==1)cages(x+7,y+2,z+6,1,true);
            else post(x+7,y+2,z+3,z+5,glaze(timber,bone));
        }
        for(int k=0;k<16;++k) {
            int x=-240+k*3,y=-105+(k%3)*13,z=level(x,y);
            if(alley(i,x,y))continue;
            beam(x,y,z,x-1,y-2,z+6,oak);
            beam(x-3,y-1,z+4,x+2,y-1,z+4,timber);
            if(k%3==0)dot(x-1,y-2,z+6,ash);
        }
        table(-127,136,4,0);table(44,106,3,0);
        break;
    case 4:
        for(int j=0;j<9;++j) {
            int a=-99+int(grain(j,31)%64),b=23+j*7,z=level(a,b);
            if(!contains(a,b,10)||alley(i,a,b))continue;
            post(a,b,z,z+9,timber);
            beam(a-5,b,z+8,a+3,b,z+9,oak);
            beam(a-3,b,z+8,a,b,z+4,iron);
        }
        for(int s:{-1,1}) {
            int x=211+s*9;
            box(x,21,3,1,2,3,soot);
            for(int k=0;k<4;++k)post(x,21+k,6,6+k%2,iron);
            beam(x,22,7,x-s*3,22,4,slate);
        }
        break;
    case 5:
        // Rain channels and guardrails along the narrow upper crossing.
        for(int y=-115;y<=-76;y+=8) {
            beam(-146,y,45,-136,y,64,p.wall,1);
            post(-146,y,35,44,iron);
        }
        for(int n=0;n<18;++n) {
            int x=-80+9*n,y=63+int(grain(n,4)%7);
            int z=level(x,y);
            if(!contains(x,y,15)||alley(i,x,y))continue;
            box(x,y,z,2,1,1,soot);
            box(x,y-1,z+1,2,0,2,timber);
            for(int s:{-1,1})post(x+s*2,y,z,z+2,iron);
        }
        break;
    case 6:
        for(int n=0;n<7;++n) {
            int x=-287+n*3,y=48+n%2*3,z=level(x,y);
            if(!contains(x,y,12)||alley(i,x,y))continue;
            post(x,y,z,z+4,0x354438);
            post(x,y,z+5,z+6,grain(x,y)%2?p.wall:soot);
            beam(x,y,z+5,x+1,y+4,z+7,oak);
        }
        beam(-47,-188,55,-25,-188,61,stone,1);
        post(-41,-187,46,56,p.wall);
        // Fragments of the broken blades lie at the mausoleum walls.
        for(int s:{-1,1})for(int j=0;j<7;++j) {
            int y=-77+9*j,x=34*s;
            beam(x,y,0,x+s,y+1,6+j%4,iron);
            beam(x-1,y,4,x+1,y,4,brass);
        }
        break;
    case 7:
        for(int s:{-1,1})for(int n=0;n<14;++n) {
            int x=-147+s*10,y=21+n*2;
            for(int z=-7;z<=6;z+=4) {
                box(x,y,z,0,1,1,stone);
                dot(x,y,z+1,bone);dot(x,y+1,z+1,ash);
                if(n%3==0)dot(x-s,y,z+1,0xb8ad8f);
            }
        }
        for(int n=0;n<6;++n) {
            int x=-231+n*15,y=-191;
            cages(x,y,34,2,true);
        }
        break;
    case 8:
        for(int n=0;n<7;++n) {
            int x=284+4*n,y=-154+n;
            int z=level(x,y);
            if(!contains(x,y,10)||alley(i,x,y))continue;
            beam(x,y,z,x-7,y+2,z+6,timber);
            dot(x-7,y+2,z+7,iron);
        }
        for(int j=0;j<10;++j) {
            int x=-175+j*8,y=149+j%3;
            int z=level(x,y);
            if(!contains(x,y,15)||alley(i,x,y))continue;
            beam(x,y,z-2,x+6,y-3,z+11,soot,1);
            beam(x+6,y-3,z+11,x-5,y-8,z+13,timber);
        }
        break;
    case 9:
        table(129,147,6,0);
        table(139,164,3,0);
        box(119,148,-14,3,1,4,soot);
        box(119,148,-10,2,0,1,0xd27b36);
        light(119,148,-9);
        for(int j=0;j<6;++j) {
            int y=154+4*j;
            int x=148+j%2;
            post(x,y,-22,-10,stone);
            beam(x,y,-11,x+1,y+3,-8,iron);
        }
        break;
    case 10:
        // Giant blacksmith's dark forge. Sooted flue, abandoned tools
        // and enormous hammered anvil above the western landing.
        box(-149,49,43,4,3,5,timber);
        box(-149,49,48,3,2,3,soot);
        box(-149,49,51,5,2,2,iron);
        beam(-144,49,52,-142,49,53,slate);
        for(int k=0;k<5;++k) {
            int u=-153+k*6;
            post(u,34,43,61,stone);
            beam(u,35,52,u+2,35,46,iron);
            dot(u,34,62,p.edge);
        }
        box(-127,39,44,6,3,4,soot);
        for(int k=0;k<9;++k)box(-127,39,53+k,7-k/2,3,1,stone);
        box(-127,39,62,3,3,23,soot);
        break;
    }
}
