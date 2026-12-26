// Rogue - Footwork, concealment and knives
case 820: // Intercept - a runner smashing into the line
    p.line(1,6,6,6,'a').line(2,9,5,9,'c').line(1,12,3,12,'b')
     .poly({{2,14},{6,7},{9,6},{11,8},{8,9},{10,13},{8,13},{6,10}},'a')
     .disk(9,4,2,'b').line(9,4,11,4,'w').line(6,7,9,6,'c')
     .path({{13,2},{12,6},{14,7},{12,9},{13,13}},'y');
    break;
case 821: // Sneak - hood, mask, watchful eyes
    p.poly({{1,11},{3,5},{7,1},{12,3},{14,6},{12,6},{14,12},{8,14}},'a')
     .path({{2,10},{4,5},{8,2},{11,3}},'c')
     .poly({{4,8},{8,5},{12,7},{11,11},{8,13},{5,11}},'k')
     .line(5,8,7,9,'y').line(10,9,11,8,'y').line(6,11,10,11,'b');
    break;
case 822: // Gouge - curved tip and white impact
    p.poly({{1,13},{8,4},{10,5},{9,9},{6,11},{4,14}},'n')
     .path({{2,13},{8,5},{10,5}},'w').line(3,9,7,13,'y')
     .path({{9,1},{10,3},{13,2},{12,5},{14,7},{11,7}},'r').diamond(11,4,1,'w');
    break;
case 823: // Shadowstep - three fading silhouettes
    p.disk(3,6,1,'b').box(1,8,4,11,'b').disk(7,5,2,'a')
     .poly({{4,12},{6,7},{9,7},{10,12}},'a').line(2,13,8,13,'b')
     .disk(12,4,2,'c').poly({{7,14},{10,7},{13,6},{14,12},{12,10}},'c')
     .line(11,4,14,4,'k').dot(13,4,'w').line(4,9,10,8,'w');
    break;
case 824: // Silent Step - lightweight boot with a feather
    p.poly({{7,2},{11,3},{9,8},{14,9},{14,11},{5,11}},'a')
     .path({{5,9},{8,9},{10,10},{14,10}},'c')
     .poly({{1,3},{5,5},{6,8},{3,7}},'w').line(1,7,4,9,'n')
     .line(7,13,12,13,'b').dot(4,13,'b');
    break;
case 825: // Open Wound - torn edges and dripping blood
    p.poly({{1,8},{5,3},{13,1},{8,6},{4,7}},'b')
     .poly({{2,10},{7,7},{14,3},{11,8},{6,9}},'r')
     .path({{3,8},{8,5},{13,2}},'c').line(10,8,10,12,'r')
     .disk(10,13,1,'r').dot(10,12,'w').line(5,11,5,13,'a');
    break;
case 826: // Crawl - prone scouting beneath a low passage
    p.path({{1,5},{5,4},{10,4},{14,5}},'n')
     .poly({{1,12},{3,8},{7,7},{10,9},{8,11},{5,10}},'a')
     .disk(12,8,2,'b').line(12,8,14,8,'w')
     .path({{7,9},{10,12},{14,12}},'c').line(2,13,7,13,'b');
    break;
case 827: // Fan of Knives - three separate blades, gold pivots
    p.poly({{1,3},{5,6},{6,10},{3,8}},'n').line(1,3,5,9,'w')
     .poly({{8,1},{10,6},{8,10},{6,6}},'c').line(8,1,8,8,'w')
     .poly({{14,3},{13,8},{10,10},{11,6}},'n').line(14,3,11,9,'w')
     .path({{4,9},{8,14},{12,9}},'a').box(6,10,10,11,'y').dot(8,13,'w');
    break;
case 828: // Lunge - extended rapier, reaching across a speed trail
    p.poly({{4,8},{14,2},{11,6},{5,10}},'n').line(5,8,14,2,'w')
     .line(1,12,5,9,'o').path({{2,7},{4,9},{7,11},{8,10}},'y')
     .line(1,4,7,4,'a').line(2,2,5,2,'c').line(6,13,12,10,'a');
    break;
case 829: // Backstab - a blade behind one shoulder
    p.disk(10,4,3,'b').box(11,4,14,5,'a')
     .poly({{6,14},{7,8},{11,7},{14,10},{14,14}},'a')
     .path({{11,8},{13,9},{14,12}},'c').poly({{1,5},{4,5},{9,11},{5,10}},'n')
     .line(1,5,8,10,'w').line(2,9,5,5,'y').diamond(9,11,1,'r');
    break;
case 830: // Smoke Bomb - copper fuse in expanding smoke
    p.disk(5,5,3,'a').disk(10,4,3,'n').disk(12,7,2,'c')
     .path({{5,4},{8,2},{11,2}},'w').path({{6,8},{7,5},{9,5}},'o')
     .diamond(10,5,1,'y').disk(6,11,3,'k').box(4,8,7,9,'n')
     .path({{4,12},{4,10},{6,10}},'c');
    break;
case 831: // Hemorrhage - a large drop with a pulse crossing it
    p.poly({{8,1},{13,9},{12,12},{9,14},{6,14},{3,12},{3,9}},'a')
     .path({{4,11},{5,13},{9,13}},'b')
     .path({{1,9},{5,9},{7,6},{9,11},{11,8},{14,8}},'w').dot(7,4,'c');
    break;
case 832: // Tumble - backward roll
    p.path({{2,9},{3,5},{6,2},{10,2},{13,5},{14,9},{12,12},{9,14}},'a')
     .poly({{1,6},{2,11},{6,8}},'c').disk(10,7,2,'c')
     .path({{10,10},{7,10},{6,7},{8,5},{6,4}},'n')
     .line(5,7,6,10,'w').line(7,11,10,11,'a');
    break;
case 833: // Poisoned Fans - a folding fan with venom on its teeth
    p.poly({{2,5},{6,3},{11,3},{14,6},{8,13}},'b')
     .path({{1,3},{7,12},{5,1},{8,11},{11,1},{9,11},{14,4}},'g')
     .line(2,6,8,13,'n').line(13,7,8,13,'c')
     .disk(8,12,2,'o').dot(8,12,'y').line(13,9,13,11,'g');
    break;
case 834: // Blinding Gouge - eye behind a flare
    p.poly({{1,8},{5,4},{10,4},{14,8},{11,11},{5,12}},'n')
     .disk(7,8,3,'a').disk(7,8,1,'k').line(2,13,13,2,'r')
     .diamond(11,4,2,'y').line(11,1,11,7,'w').line(8,4,14,4,'w');
    break;
case 835: // Deep Shadows - a crescent over layered cloaks
    p.disk(6,6,5,'c').disk(8,4,4,'.').diamond(12,3,1,'y')
     .poly({{2,14},{6,7},{10,14}},'b').poly({{6,14},{10,6},{14,14}},'a')
     .path({{8,11},{10,8},{12,11}},'k').dot(10,10,'w');
    break;
case 836: // Cutthroat Tempo - split hourglass
    p.box(3,2,12,3,'y').box(3,12,12,13,'y')
     .poly({{4,4},{11,4},{8,8},{11,11},{4,11},{7,8}},'a')
     .line(6,5,9,5,'c').line(6,10,9,10,'c')
     .poly({{1,11},{14,4},{11,8}},'n').line(1,11,14,4,'w');
    break;
case 837: // Night Blade - moon and upturned knife
    p.disk(5,5,4,'y').disk(7,3,3,'.').dot(11,1,'c')
     .poly({{4,11},{9,9},{14,3},{13,8},{10,11},{5,13}},'a')
     .path({{6,12},{10,11},{13,8},{14,3}},'w')
     .line(4,10,6,14,'n').line(1,14,4,12,'o');
    break;
case 838: // Quicksilver - mercury wing
    p.poly({{4,9},{9,4},{14,2},{12,6},{9,7},{13,7},{10,9},{7,10},{4,13}},'n')
     .path({{4,10},{9,5},{14,2}},'w').disk(5,11,3,'c')
     .line(4,10,6,9,'w').line(1,6,5,6,'a').dot(2,3,'a').line(9,12,12,11,'c');
    break;

// Rogue - Venom and assassination
case 840: // Camouflage - vanish behind a hanging leaf
    p.poly({{2,11},{2,5},{5,2},{10,3},{12,8},{9,13},{6,14}},'b')
     .path({{3,6},{6,3},{9,4}},'c').line(4,8,6,8,'w')
     .poly({{5,12},{8,6},{14,2},{13,10},{10,13}},'g').line(6,13,12,6,'k')
     .dot(2,13,'a').line(1,9,3,9,'a');
    break;
case 841: // Poisoned Blades - crossed acid edges
    p.poly({{1,2},{5,3},{12,12},{9,11}},'a').line(1,2,10,11,'w')
     .poly({{14,1},{12,6},{5,11},{6,7}},'n').line(14,1,6,9,'g')
     .line(3,8,7,12,'y').line(9,12,12,9,'y').line(2,13,4,11,'o').line(11,11,13,13,'o')
     .line(12,5,12,7,'g').dot(8,4,'g');
    break;
case 842: // Lingering Shade - unraveling cloak
    p.poly({{4,7},{8,2},{12,3},{14,8},{11,12},{7,14},{8,11},{3,12},{6,8}},'a')
     .poly({{7,6},{10,4},{13,6},{11,9}},'k').line(10,6,11,6,'w')
     .line(1,6,5,6,'b').line(2,9,7,8,'c').line(1,13,4,13,'b').dot(3,3,'c');
    break;
case 843: // Assassinate - four inward blade strikes
    p.disk(8,8,4,'b').diamond(8,8,2,'r').dot(8,8,'w')
     .poly({{1,1},{5,2},{7,7},{3,5}},'n').poly({{14,1},{13,5},{9,7},{11,2}},'c')
     .poly({{1,14},{3,11},{7,9},{5,13}},'c').poly({{14,14},{11,13},{9,9},{13,11}},'n')
     .line(1,1,6,6,'w').line(10,10,14,14,'w');
    break;
case 844: // Toxic Cloud - broken flask below vapor
    p.disk(4,5,3,'g').disk(8,4,3,'g').disk(12,6,2,'g').path({{4,4},{8,2},{10,3}},'w')
     .dot(7,8,'g').path({{4,9},{2,13},{6,13},{7,11},{9,13},{13,13},{11,9}},'n')
     .line(4,12,6,12,'g').line(10,12,11,12,'g').dot(13,2,'c');
    break;
case 845: // Mark for Death - crosshair around a skull
    p.ring(8,8,5,'r').line(8,1,8,5,'c').line(8,11,8,14,'c').line(1,8,5,8,'c').line(11,8,14,8,'c')
     .disk(8,7,3,'w').box(6,8,10,10,'n').box(6,7,7,8,'k').box(9,7,10,8,'k').dot(8,10,'k');
    break;
case 846: // Death Blow - descending executioner blade
    p.line(8,1,8,4,'o').box(4,3,12,4,'y').poly({{6,5},{10,5},{10,9},{8,13},{6,9}},'n')
     .line(8,5,8,11,'w').path({{2,10},{5,12},{3,13},{8,14},{13,13},{11,12},{14,9}},'r');
    break;
case 847: // Ambush Strike - thrust from the brush
    p.poly({{1,13},{2,6},{5,9},{6,4},{8,9},{11,8},{8,13}},'g')
     .poly({{4,9},{8,6},{14,5},{10,8},{5,10}},'n').line(4,9,14,5,'w')
     .line(4,7,6,11,'y').line(2,4,7,2,'a').dot(10,2,'c');
    break;
case 848: // Miasma - skull in a leaking cloud
    p.disk(4,8,3,'g').disk(8,6,4,'g').disk(12,8,2,'g')
     .path({{1,12},{5,12},{7,14},{11,13}},'b').line(11,9,11,12,'g')
     .disk(8,7,3,'b').box(7,9,9,11,'b').line(6,7,7,8,'y').line(10,7,9,8,'y')
     .dot(2,4,'g').dot(13,3,'g');
    break;
case 849: // Silent Kill - blade before masked lips
    p.poly({{1,7},{4,2},{10,2},{13,7},{11,12},{6,14},{2,11}},'b')
     .path({{3,5},{7,3},{11,5}},'a').line(4,6,6,7,'c').line(9,7,11,6,'c')
     .line(5,10,10,10,'k').poly({{8,6},{9,11},{8,14},{7,12}},'w')
     .line(12,10,14,8,'n');
    break;
case 850: // Venom - dripping fangs
    p.poly({{1,3},{6,5},{5,12},{3,9}},'w').poly({{9,5},{14,3},{12,9},{10,11}},'n')
     .path({{2,2},{7,4},{13,2}},'r').line(11,9,11,12,'g').disk(11,13,1,'g')
     .diamond(5,13,1,'g').dot(11,13,'w');
    break;
case 851: // Deathmark - winged red X
    p.poly({{1,3},{6,6},{6,11},{2,8}},'n').poly({{14,3},{9,6},{9,11},{13,8}},'n')
     .line(1,6,4,8,'k').line(14,6,11,8,'k')
     .line(5,2,10,13,'a').line(4,2,9,13,'r').line(10,2,5,13,'r').line(11,2,6,13,'c')
     .diamond(8,8,1,'w');
    break;
case 852: // Plague Blade - serpent wound around a short sword
    p.poly({{8,1},{10,5},{8,12},{6,5}},'n').line(8,1,8,10,'w')
     .box(4,11,12,12,'y').box(7,13,9,14,'o')
     .path({{3,11},{4,8},{10,9},{12,7},{5,5},{5,3}},'g')
     .line(6,6,11,8,'g').disk(5,3,1,'g').dot(5,3,'k');
    break;

// Rogue - Throwing stars and shadow arts
case 860: // Shuriken - four swept points
    p.poly({{8,1},{10,6},{14,8},{9,10},{7,14},{5,9},{1,7},{6,5}},'n')
     .path({{1,7},{6,5},{8,1},{8,6}},'w').path({{7,14},{9,9},{14,8}},'c')
     .disk(8,8,2,'a').dot(8,8,'k');
    break;
case 861: // Kunai Volley - blades with ring handles
    p.poly({{5,11},{8,5},{14,1},{11,7}},'n').line(5,11,14,1,'w').ring(4,12,2,'y')
     .path({{2,9},{4,4},{8,2},{5,6},{2,9}},'c').path({{7,14},{11,10},{14,9},{12,12},{7,14}},'a');
    break;
case 862: // Star Storm - wheeling constellation
    p.path({{1,9},{3,4},{8,2},{11,3}},'a').path({{14,7},{12,11},{7,14},{4,13}},'c')
     .diamond(6,8,3,'n').line(6,4,6,12,'w').line(2,8,10,8,'w')
     .diamond(12,4,2,'y').dot(12,4,'k').diamond(11,11,1,'w');
    break;
case 863: // Shadow Bind - a shadow nailed to the ground
    p.poly({{1,11},{5,9},{11,9},{14,12},{8,14},{3,13}},'b')
     .line(3,11,12,12,'a').poly({{5,2},{10,4},{6,12}},'n').line(6,11,8,3,'w')
     .line(4,2,11,4,'y').line(10,7,13,5,'c');
    break;
case 864: // Flicker - double flash
    p.poly({{7,1},{2,8},{5,8},{3,14},{10,6},{7,6}},'a')
     .poly({{13,2},{8,9},{11,9},{9,14},{14,7},{12,7}},'c')
     .line(4,8,7,4,'w').dot(2,3,'t').dot(13,12,'w');
    break;
case 865: // Shadow Leap - jumper arcing from an eruption
    p.path({{2,9},{3,5},{7,2},{11,2}},'c').disk(12,4,2,'w')
     .path({{6,6},{10,5},{12,7},{9,9}},'a').line(10,6,13,8,'c')
     .poly({{1,12},{4,12},{2,8},{6,11},{8,9},{7,13},{11,14},{2,14}},'b').diamond(5,12,1,'w');
    break;
case 866: // Kunai Rain - downward darts
    p.line(4,2,2,7,'a').line(10,1,8,6,'c').line(14,4,12,9,'a')
     .poly({{1,7},{5,6},{2,12}},'n').poly({{6,6},{10,6},{7,14}},'w')
     .poly({{11,9},{14,8},{11,13}},'n').line(5,9,6,5,'y').dot(9,3,'w');
    break;
case 867: // Blade Storm - curved cutting edges
    p.poly({{1,8},{3,4},{8,1},{13,4},{7,4},{5,7}},'n')
     .poly({{14,7},{12,11},{7,14},{2,11},{8,11},{10,8}},'c')
     .path({{2,6},{6,2},{9,2}},'w').path({{13,9},{10,12},{7,13}},'w')
     .diamond(8,7,2,'a').dot(8,7,'w');
    break;
case 868: // Pinning Needles - two pins in a target
    p.disk(9,10,4,'o').ring(9,10,3,'y').disk(9,10,1,'r')
     .line(1,4,9,10,'w').line(5,1,10,10,'c').box(1,3,3,5,'n').box(4,1,6,3,'a');
    break;
case 869: // Shadow Grip - claw closes inward
    p.poly({{2,7},{4,10},{10,9},{14,5},{12,11},{8,14},{4,12}},'a')
     .path({{4,10},{2,6},{4,3},{5,5}},'c').path({{7,10},{6,4},{8,2},{9,4}},'w')
     .path({{10,10},{11,5},{13,3},{14,5}},'c').line(6,11,9,11,'b');
    break;
case 870: // Tempest - spiraling funnel
    p.poly({{1,3},{14,3},{12,6},{6,14},{6,10}},'a')
     .path({{2,3},{7,2},{13,3},{10,5},{4,5}},'w')
     .line(3,8,13,6,'n').line(5,11,11,9,'c').line(6,14,9,12,'w').dot(2,10,'c');
    break;
case 871: // Counter Stance - parry and riposte
    p.poly({{1,4},{5,5},{10,12},{7,13}},'n').line(1,4,9,12,'w')
     .poly({{13,2},{13,7},{5,14},{4,12}},'a').line(4,13,13,3,'c')
     .path({{2,7},{6,3},{5,1}},'y').diamond(9,8,1,'w');
    break;
case 872: // Shadow Dance - twin masks
    p.poly({{1,4},{5,2},{9,6},{5,12},{2,9}},'a').path({{2,5},{4,7},{6,6}},'w')
     .poly({{6,8},{12,4},{14,6},{12,12},{8,14}},'n')
     .path({{7,9},{10,10},{13,7}},'k').dot(10,12,'b').dot(12,2,'y');
    break;
case 873: // Thousand Cuts - repeated cuts shedding mana
    p.poly({{1,10},{5,3},{8,1},{4,9}},'a').poly({{3,13},{9,4},{12,2},{6,12}},'w')
     .poly({{7,14},{13,6},{14,5},{10,12}},'c').diamond(13,12,2,'t').dot(13,11,'w').dot(2,4,'n');
    break;

// Runekeeper - Etched wards and chains
case 880: // Mana Shield. A suspended drop between two rising wards.
    p.poly({{7,0},{10,5},{10,7},{8,9},{6,9},{4,7},{4,5}},'a')
     .poly({{7,3},{9,6},{7,8},{5,6}},'b').line(6,5,7,4,'w')
     .path({{0,3},{1,9},{4,12},{7,14},{11,12},{14,9},{15,3}},'a')
     .path({{0,3},{3,6},{3,9},{6,12}},'c')
     .path({{15,3},{12,6},{12,9},{9,12}},'t')
     .line(1,6,2,9,'w').line(14,6,13,9,'b').diamond(7,12,1,'w');
    break;
case 881: // Rune Blade
    p.poly({{4,11},{7,5},{14,1},{12,7},{6,12}},'n').line(5,10,14,1,'w')
     .path({{6,9},{9,9},{9,6},{12,5}},'b').dot(10,6,'t')
     .line(2,8,7,13,'y').line(1,14,4,11,'o');
    break;
case 882: // Rune Ward - hexagonal seal
    p.poly({{2,5},{8,1},{14,5},{14,10},{8,14},{2,10}},'b')
     .path({{3,5},{8,2},{13,5},{13,10},{8,13},{3,10},{3,5}},'c')
     .path({{5,6},{8,8},{11,6},{8,4},{8,11}},'y').dot(8,8,'w');
    break;
case 883: // Repulsion - opposing push fronts
    p.diamond(8,8,3,'b').diamond(8,8,1,'w')
     .path({{5,3},{1,8},{5,13}},'c').path({{10,3},{14,8},{10,13}},'a')
     .line(2,8,4,8,'w').line(11,8,13,8,'w').dot(8,2,'y').dot(8,14,'y');
    break;
case 884: // Runic Chains
    p.ring(4,11,3,'n').ring(8,7,3,'a').ring(11,4,3,'c')
     .line(3,12,7,8,'w').line(8,7,12,3,'w').diamond(3,3,2,'t').diamond(12,12,1,'y');
    break;
case 885: // Resonance - tuning fork
    p.path({{5,2},{5,8},{8,10},{11,8},{11,2}},'n')
     .path({{6,2},{6,7},{8,9},{10,7},{10,2}},'w').box(7,10,9,14,'y')
     .path({{3,2},{1,5},{3,8}},'c').path({{13,2},{14,5},{13,8}},'a');
    break;
case 886: // Rune Trap - glyph on a low tile
    p.poly({{1,10},{8,6},{14,10},{14,12},{8,14},{1,12}},'b')
     .path({{1,10},{8,7},{14,10},{8,13},{1,10}},'c')
     .path({{5,10},{8,11},{11,10},{8,4},{5,10}},'y').line(8,1,8,5,'w')
     .line(2,3,4,5,'a').line(12,5,14,3,'a');
    break;
case 887: // Sigil Shield - quartered tower shield
    p.poly({{3,1},{12,1},{13,9},{8,14},{2,9}},'n').box(4,3,11,9,'a')
     .poly({{4,8},{11,8},{8,12}},'b').line(8,2,8,12,'y').line(3,6,12,6,'y')
     .diamond(8,6,2,'b').diamond(8,6,1,'w');
    break;
case 888: // Sigil of Power - halo with healing cross and flares
    p.ring(8,8,5,'c').path({{3,11},{8,2},{13,11},{3,11}},'a')
     .box(7,6,9,10,'g').line(5,8,11,8,'w').line(8,5,8,11,'w')
     .diamond(8,2,1,'y').diamond(3,11,1,'y').diamond(13,11,1,'y');
    break;
case 889: // Binding Script - a scroll secured in light
    p.box(3,3,11,13,'o').box(4,4,10,12,'y').box(2,2,12,3,'n').box(2,12,12,13,'n')
     .path({{5,5},{8,7},{6,9},{9,10}},'k').ring(11,8,3,'a').line(9,10,13,6,'w');
    break;
case 890: // Twin Glyphs
    p.poly({{1,6},{5,1},{9,6},{5,11}},'a').poly({{7,10},{11,5},{14,10},{11,14}},'b')
     .path({{2,6},{5,3},{7,6},{5,9},{4,6}},'w').path({{8,10},{11,7},{13,10},{11,12},{10,10}},'y');
    break;
case 891: // Charged Glyphs - bolt through a crystal
    p.poly({{3,4},{8,1},{12,5},{11,11},{6,14},{2,9}},'a').path({{3,5},{4,9},{7,13}},'b')
     .poly({{10,1},{5,8},{8,8},{6,14},{13,6},{9,6}},'w').line(10,8,13,6,'y');
    break;
case 892: // Runemaster - twin engraved book pages
    p.poly({{1,3},{7,5},{14,3},{14,12},{8,14},{1,12}},'o')
     .poly({{2,2},{7,4},{7,12},{2,10}},'n').poly({{8,4},{13,2},{13,10},{8,12}},'c')
     .path({{3,5},{5,8},{6,6}},'b').path({{9,6},{12,4},{10,9}},'b')
     .line(8,10,8,14,'y');
    break;
case 893: // Living Rune - growth from a rune stone
    p.poly({{4,8},{8,5},{12,8},{13,14},{3,14}},'n').path({{5,9},{8,11},{11,9},{8,7},{8,13}},'b')
     .poly({{8,6},{9,2},{14,1},{12,5}},'g').poly({{1,2},{5,2},{8,6},{3,5}},'g')
     .line(8,7,11,4,'c').dot(4,3,'w');
    break;

// Runekeeper - Stone and roots
case 900: // Smash - hammer and impact star
    p.line(2,3,10,10,'o').line(2,2,10,9,'y')
     .poly({{5,8},{10,3},{14,7},{9,12}},'a').line(6,8,10,4,'c').line(10,11,14,7,'n')
     .path({{2,10},{6,13},{5,11},{9,14},{14,11}},'w');
    break;
case 901: // Earthen Grasp - three stone fingers curl in
    p.poly({{1,12},{3,10},{3,6},{6,8},{10,8},{13,6},{12,11},{14,14},{2,14}},'b')
     .path({{2,10},{1,6},{3,4},{5,6}},'c').path({{7,9},{6,4},{8,2},{10,4}},'n')
     .path({{10,10},{11,6},{14,4},{14,7}},'a').line(5,11,10,11,'y');
    break;
case 902: // Quake Steps - heavy heel and a fissure
    p.box(3,2,8,6,'o').poly({{3,5},{8,5},{10,7},{13,7},{13,10},{3,10}},'a')
     .line(4,6,8,6,'c').line(3,10,13,10,'n')
     .path({{1,12},{6,11},{8,12},{7,14},{11,12},{14,13}},'y')
     .line(11,5,13,3,'w');
    break;
case 903: // Bulwark - braced gate
    p.box(2,4,13,13,'a').box(1,2,4,6,'n').box(6,2,9,6,'n').box(11,2,14,6,'n')
     .box(5,9,10,13,'b').line(1,7,14,7,'c').line(4,12,11,9,'o').line(4,9,11,12,'y');
    break;
case 904: // Stoneskin - fractured stone face
    p.poly({{2,6},{5,2},{11,2},{14,6},{12,12},{8,14},{3,11}},'a')
     .poly({{8,3},{11,3},{13,6},{11,11},{8,13}},'b').path({{5,3},{7,5},{6,7},{8,8},{7,12}},'n')
     .line(3,7,5,8,'y').line(10,8,12,7,'y').line(5,11,10,11,'k');
    break;
case 905: // Stoneward - armored shoulder rushing forward
    p.poly({{3,10},{6,4},{11,3},{14,7},{13,11},{9,13},{4,12}},'a')
     .path({{5,9},{8,5},{12,5},{13,8}},'c').path({{8,7},{11,8},{9,11},{8,7}},'b')
     .line(1,5,5,5,'n').line(1,8,6,8,'y').line(2,13,6,12,'n');
    break;
case 906: // Grave Hold - standing marker clasped by roots
    p.poly({{4,12},{4,4},{6,2},{10,2},{12,4},{12,12}},'n')
     .line(8,4,8,10,'b').line(6,6,10,6,'b')
     .path({{1,8},{3,12},{8,13},{13,11},{14,7}},'o')
     .path({{1,14},{5,12},{4,8},{8,11},{11,9},{14,14}},'a').dot(8,6,'w');
    break;
case 907: // Bastion Rune - push ring around a monolith
    p.poly({{5,10},{6,3},{8,1},{10,3},{11,10},{8,12}},'a')
     .line(6,5,8,2,'c').path({{7,6},{9,5},{8,9}},'y')
     .path({{4,7},{1,9},{4,12},{8,14},{12,12},{14,9},{12,7}},'t')
     .line(1,9,4,9,'w').line(12,9,14,9,'w');
    break;
case 908: // Boulder Fist - four separate knuckles
    p.box(3,5,12,11,'b').box(4,11,10,14,'o')
     .box(2,4,4,8,'n').box(5,2,7,7,'c').box(8,3,10,7,'a').box(11,4,13,8,'n')
     .line(4,5,4,8,'b').line(10,4,10,7,'b').box(6,8,12,10,'a')
     .line(7,8,11,8,'c').line(5,12,10,12,'y');
    break;
case 909: // Mountain's Patience - snowcap rising in the sun
    p.disk(11,5,3,'y').poly({{1,13},{7,2},{14,13}},'a')
     .poly({{7,3},{8,8},{13,13},{7,13}},'b')
     .poly({{4,8},{7,2},{10,8},{8,7},{7,9},{6,7}},'w').line(2,13,13,13,'n');
    break;
case 910: // Rooted - trunk, leaves and spreading roots
    p.box(6,4,9,10,'o').disk(5,5,3,'g').disk(9,4,3,'g').disk(12,6,2,'g')
     .path({{3,14},{6,10},{2,11},{1,13}},'a').path({{8,14},{8,9},{12,11},{14,14}},'o')
     .path({{3,5},{6,7},{8,8},{11,5}},'y').line(4,3,7,2,'c');
    break;
case 911: // Avalanche - rockslide
    p.poly({{1,12},{14,3},{14,13},{1,14}},'b').line(1,11,13,3,'w')
     .poly({{7,2},{10,1},{12,3},{9,6},{6,5}},'n').disk(6,8,2,'a')
     .diamond(3,11,2,'c').line(8,11,11,8,'n').dot(11,12,'y').dot(3,4,'c');
    break;
case 912: // Stone Warden - heavy helm with a gem
    p.poly({{2,6},{5,2},{10,2},{14,6},{12,13},{9,14},{8,11},{5,14},{3,12}},'a')
     .poly({{4,7},{12,7},{10,12},{8,10},{5,12}},'k').line(4,8,6,9,'t').line(9,9,11,8,'t')
     .box(7,3,8,11,'n').diamond(8,5,2,'y').dot(8,5,'w');
    break;

// Runekeeper - Stars and restorative magic
case 920: // Healing Stream - curling rivulet
    p.poly({{1,11},{4,8},{9,8},{12,5},{14,6},{12,10},{6,11},{4,14}},'a')
     .path({{1,13},{5,9},{9,9},{13,6}},'t').line(8,13,13,11,'c')
     .box(3,3,9,5,'g').box(5,1,7,7,'g').line(4,4,8,4,'w').line(6,2,6,6,'w');
    break;
case 921: // Foresight - eye and rays
    p.poly({{1,8},{5,5},{10,5},{14,8},{10,11},{5,11}},'w')
     .disk(8,8,3,'a').disk(8,8,1,'k').dot(7,7,'w')
     .line(8,1,8,3,'y').line(3,2,5,4,'c').line(11,4,13,2,'c').line(6,13,10,13,'b');
    break;
case 922: // Teleport - linked portals
    p.path({{3,3},{1,6},{1,10},{3,13},{5,10},{5,6},{3,3}},'a')
     .path({{12,2},{10,5},{10,10},{12,13},{14,10},{14,5},{12,2}},'c')
     .line(4,8,12,8,'w').path({{8,5},{11,8},{8,11}},'t').dot(7,2,'y');
    break;
case 923: // Guiding Rune - linked souls
    p.diamond(4,5,3,'a').diamond(4,5,1,'w')
     .path({{6,4},{11,4},{11,8}},'y').path({{5,7},{5,12},{8,12}},'c')
     .box(8,10,14,12,'g').box(10,8,12,14,'g').dot(11,11,'w');
    break;
case 924: // Insight - star above an open palm
    p.diamond(8,5,3,'y').line(8,1,8,9,'w').line(4,5,12,5,'w')
     .poly({{1,8},{4,9},{6,11},{11,10},{14,8},{12,12},{7,14},{2,12}},'a')
     .path({{3,9},{6,12},{11,11},{14,8}},'c');
    break;
case 925: // Mending Rune - healing staves within a droplet
    p.poly({{8,1},{13,8},{13,11},{10,14},{6,14},{3,11},{3,8}},'a')
     .path({{4,10},{5,7},{8,3}},'c').box(7,6,9,12,'g').box(5,8,11,10,'g')
     .line(6,9,10,9,'w').line(8,7,8,11,'w');
    break;
case 926: // Far Step - streaking footprints
    p.poly({{1,9},{5,8},{7,11},{4,13},{1,12}},'a').diamond(6,14,1,'n')
     .poly({{8,3},{11,1},{14,3},{13,6},{9,6}},'c').diamond(10,8,1,'w')
     .line(2,5,6,2,'t').line(8,13,14,8,'y').dot(13,12,'c');
    break;
case 927: // Starfall - four descending stars
    p.line(6,2,3,7,'a').line(10,1,7,6,'n').line(14,3,11,8,'c').line(10,8,7,12,'a')
     .diamond(3,8,2,'y').diamond(8,5,2,'w').diamond(12,9,2,'y').diamond(7,12,2,'w')
     .dot(3,8,'w').dot(12,9,'w');
    break;
case 928: // Clear Waters - reflective pool and sparkle
    p.poly({{1,10},{4,8},{11,8},{14,10},{11,13},{4,13}},'b')
     .path({{2,11},{5,9},{11,9},{13,11},{9,12},{5,11}},'t')
     .diamond(7,5,2,'c').line(7,1,7,9,'w').line(4,5,10,5,'w').diamond(12,3,1,'y');
    break;
case 929: // Renewal - flower within a return arrow
    p.path({{3,10},{2,6},{5,3},{10,2},{14,6},{13,10},{10,13},{6,13}},'a')
     .poly({{1,11},{6,10},{3,7}},'t').line(3,5,6,2,'c')
     .line(8,7,8,12,'g').line(8,11,11,9,'g').disk(8,7,2,'w').dot(8,7,'y');
    break;
case 930: // Comet Shower - two long luminous tails
    p.poly({{2,11},{4,6},{12,1},{7,8}},'a').line(4,9,11,2,'c')
     .disk(4,10,3,'y').disk(4,10,1,'w')
     .poly({{8,13},{10,8},{14,5},{13,10}},'t').diamond(10,12,2,'w').dot(3,3,'n');
    break;
case 931: // Prophet - a veiled head beneath a halo
    p.path({{2,5},{3,3},{8,1},{13,3},{14,5}},'y').diamond(8,3,1,'w')
     .poly({{1,14},{4,8},{8,4},{12,8},{14,14}},'a')
     .poly({{5,9},{8,6},{11,9},{8,13}},'b').line(6,9,10,9,'t').dot(8,8,'w')
     .line(3,13,5,10,'c').line(10,11,12,13,'c');
    break;
case 932: // Fate Weaver - shuttle between interlaced threads
    p.path({{2,2},{6,4},{10,11},{14,13}},'a').path({{1,12},{5,10},{11,4},{14,3}},'c')
     .path({{3,1},{2,6},{7,11},{12,12},{14,9}},'t').path({{12,1},{13,6},{9,10},{4,14}},'y')
     .diamond(8,7,3,'b').diamond(8,7,1,'w');
    break;
