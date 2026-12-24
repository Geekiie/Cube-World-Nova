// Bounce through openings, off the water table and along ash-covered
// stairs. Coordinates are in district space. Heights follow the physical
// floor when the two approaches to the same landing have different grades.
// These are light sources only. The scene never grows new signs or props.
if(i>=11) {
    const int localX=int(m_cameraPosition[0])-s.x(),localY=int(m_cameraPosition[1])-s.y();
    auto spill=[&](int x,int y,int above,int radius,unsigned rgb) {
        if(std::abs(x-localX)>131||std::abs(y-localY)>131)return;
        const int floor=vigil::ground(s.x()+x,s.y()+y)-s.z;
        glow(x,y,floor+above,float(radius),
             {float((rgb>>16)&255)/255.f,float((rgb>>8)&255)/255.f,float(rgb&255)/255.f});
    };
    switch(i) {
    case 11:
        // Light from the outer gallery dies away a flight below the bars.
        spill(-259,203,7,23,0x526b85);
        spill(-351,236,6,25,0x495370);
        spill(-163,7,6,29,0x486077);
        spill(-135,39,5,27,0x526575);
        spill(181,16,7,27,0x4c5f70);
        spill(87,-183,6,29,0x484e66);
        spill(352,-198,5,28,0x4d5974);
        spill(79,27,5,18,0x3f5872);
        spill(-282,141,4,19,0x985637);
        spill(-191,151,4,17,0x925538);
        spill(-211,55,6,22,0x495777);
        spill(-206,-36,4,20,0xa35833);
        spill(-176,-103,5,26,0x7c523c);
        spill(-151,110,5,21,0x456184);
        spill(-112,81,4,20,0x995b34);
        spill(-62,93,6,27,0x495d74);
        spill(-45,101,3,17,0x845434);
        spill(35,24,5,17,0x7f4a30);
        spill(94,49,5,25,0x50807b);
        spill(81,-109,4,18,0xb67343);
        spill(175,-119,6,22,0x445f77);
        spill(234,-135,4,21,0xb26533);
        spill(255,-117,5,19,0x405770);
        break;
    case 12:
        spill(-194,-133,4,21,0xbc7046);
        spill(-102,104,3,23,0x4f593b);
        spill(56,115,8,25,0x4c5e73);
        spill(1,16,6,27,0xbf7441);
        for(int side:{-1,1})glow(31*side,-41,7,23,{.62f,.30f*flicker,.15f});
        break;
    case 13:
        for(int side:{-1,1}) {
            glow(30*side,-33,9,34,{.60f,.35f*flicker,.15f});
            glow(34*side,-70,6,24,{.74f,.29f*flicker,.13f});
        }
        spill(102,190,10,34,0x664633);
        spill(-25,-122,8,25,0x90623e);
        break;
    case 14:
        spill(173,-357,7,27,0xac693a);
        spill(-152,101,6,21,0x965736);
        spill(85,50,9,27,0x755849);
        spill(88,-173,6,22,0x7a4c2e);
        break;
    case 15:
        spill(173,356,7,24,0x9e673e);
        spill(77,267,9,24,0x8a5837);
        spill(-19,190,7,24,0x78553d);
        spill(-18,162,5,19,0x86603d);
        spill(-131,261,6,22,0xb2723a);
        spill(-181,239,9,26,0x51617e);
        spill(-113,79,5,22,0x91643c);
        spill(155,117,9,24,0x99714d);
        spill(225,82,11,33,0x6a789a);
        spill(143,-39,7,24,0x916045);
        break;
    case 16:
        spill(164,-21,4,19,0x3a6752);
        spill(70,7,9,25,0x576879);
        spill(-217,-84,5,21,0x884937);
        spill(-108,-144,4,22,0x4f6b70);
        break;
    case 17:
        spill(357,153,7,30,0x4f5d86);
        // A few pockets of silver moonlight among the headstones.
        spill(-11,181,10,35,0x697790);
        spill(-164,187,8,38,0x485970);
        spill(-199,200,6,24,0x645449);
        spill(-168,34,6,29,0x605768);
        spill(-98,59,7,27,0x546787);
        spill(196,123,8,36,0x5f6d8f);
        spill(27,-139,7,29,0x515d7b);
        spill(-27,-177,5,19,0x835339);
        spill(-66,-209,5,21,0x815535);
        spill(-62,-254,8,28,0x526580);
        for(int side:{-1,1})glow(23*side,-62,3,18,{.85f,.46f*flicker,.19f});
        break;
    case 18:spill(-168,-150,6,23,0x80492c);break;
    case 19:
        spill(-140,41,7,24,0x98663b);
        spill(125,101,7,26,0x976138);
        spill(170,-105,6,23,0x7d654b);
        spill(202,-122,10,28,0x617282);
        break;
    case 20:
        spill(-142,269,6,26,0x84513e);
        spill(-173,221,8,21,0x87402a);
        spill(-79,149,5,23,0x7a3429);
        break;
    case 21:spill(-38,-15,7,22,0x805038);break;
    case 22:spill(198,44,5,21,0x5e7399);break;
    case 23:
        // Reflected lamplight on the near half of the Painter's landing.
        glow(25,131,22,14,{.35f,.24f,.16f});
        spill(160,42,5,20,0x975335);
        spill(116,88,5,22,0xb96136);
        spill(73,40,6,21,0x9c5b36);
        spill(-160,30,8,22,0x594b50);
        if(vigil::phase(m_world.m_vigil->viewPhases,23)<2)
            glow(9,-52,14,35,{.33f,.39f,.48f});
        break;
    case 24:
        spill(-212,159,7,29,0x72655f);
        spill(-169,86,8,21,0x826053);
        spill(-91,-21,5,18,0xa96333);
        spill(55,19,7,26,0x726760);
        break;
    case 25:
        spill(-252,11,6,25,0xb26232);
        spill(110,151,7,24,0x576145);
        spill(39,42,8,30,0x734941);
        break;
    case 26:
        spill(-170,-23,6,19,0x9d5e38);
        spill(187,46,9,26,0x666d56);
        spill(30,-109,8,30,0x6a6956);
        spill(222,-164,6,25,0x926035);
        break;
    case 27:
        spill(357,154,5,25,0xad6b3b);
        spill(-231,89,5,20,0xb56733);
        spill(-130,41,7,22,0x77604c);
        spill(-152,-132,8,22,0x996138);
        glow(24,-42,14,40,{.46f,.50f,.46f});
        glow(-23,-59,17,38,{.38f,.41f,.38f});
        break;
    case 28:
        spill(-357,154,6,26,0x796055);
        // The candlelit approach turns into reflected water. Stagger the
        // pools of colour so dark columns still break the long sightline.
        spill(-270,110,5,25,0xb96b3b);
        spill(-241,138,5,21,0x95572f);
        spill(-193,91,6,25,0x525e87);
        spill(-167,22,6,20,0x586e95);
        spill(-247,-46,5,25,0x88553c);
        spill(-221,-82,7,28,0x465d97);
        spill(-122,45,8,28,0x556d97);
        spill(-98,109,7,27,0x4a628e);
        spill(65,211,6,29,0x506894);
        spill(150,163,7,26,0x596b93);
        spill(-20,25,7,27,0x4884a6);
        for(int side:{-1,1}) {
            glow(side*26,-47,11,41,{.14f,.27f,.46f});
            glow(side*15,-85,7,38,{.13f,.35f,.52f});
        }
        break;
    case 29:
        spill(-95,253,12,28,0x988971);
        spill(-10,243,9,26,0x65564c);
        break;
    }
}
