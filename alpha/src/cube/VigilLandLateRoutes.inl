// Branch chambers follow the same floor solver as the through route.
// A ring rejoins a known landing, a cul-de-sac terminates in a room,
// and a drop has a longer stair back. Keep the far road joins unmodified.
switch(i) {
case 11:
    // Shivergate. Half-open cells opposite the hanging cages lead to a
    // second long gallery. A low drain passes the giant on the far side.
    line(Crypt,4,{{-259,206,15},{-292,174,20},{-291,138,22},{-253,137,22},{A,23}});
    line(Stone,4,{{-214,40,14},{-216,3,12},{-210,-45,13},{-164,-53,11},{-123,-72,10}});
    line(Span,3,{{-216,3,12},{-163,1,11},{-131,2,10}});
    line(Crypt,4,{{-114,85,8},{-158,111,9},{-161,130,13},{-181,158,29}});
    line(Crypt,4,{{-23,15},{8,8,-4},{38,24,-13},{76,22,-15},{100,39,-14},{87,68,-9}});
    line(Stone,4,{{137,95,-13},{142,46,-12},{164,44,-10},{181,10,-8}});
    line(Crypt,4,{{64,-62,-4},{76,-102,-10},{101,-131,-10},{B,-8}});
    line(Stone,3,{{N,-6},{237,-139,-6},{254,-121,-6},{D,-6}});
    break;
case 12:
    // Bell landing and crumbled roof. A covered ambulatory around the
    // submerged chapel returns above the toxic approach.
    line(Ruin,4,{{-228,-173,11},{-232,-123,18},{-218,-94,18},{-185,-85,11},{-165,-64,3}});
    line(Risers,4,{{-189,-127,21},{-170,-110,22},{-144,-128,22},{-151,-160,23}});
    line(Silt,4,{{-111,69,-12},{-95,111,-11},{-99,146,-10},{-106,178,-10}});
    line(Stone,4,{{-21,177,-8},{-31,141,-3},{2,110,5},{56,109,6},{77,134,8},{N,4}});
    line(Stone,4,{{77,134,8},{104,102,13},{132,103,13},{130,147,9}});
    line(Hall,4,{{57,63,4},{44,21,5},{26,15,2},{19,48}});
    break;
case 13:
    // The receiving yard, statue court, and transepts are reached from
    // either side. Keep the return behind Elsa beyond the rear stairs.
    line(Stone,5,{{87,244,14},{56,244,16},{38,213,20},{44,173,23},{87,166,28},{125,133,32}});
    line(Stone,5,{{118,198,23},{132,177,29},{176,159,31}});
    line(Risers,4,{{87,166,28},{72,127,24},{82,83,21},{76,38,18}});
    line(Hall,4,{{-8,53,4},{-28,39,3},{-23,11},{N}});
    line(Hall,4,{{30,67,13},{30,35,7},{25,9},{N}});
    line(Risers,4,{{2,-105,5},{-25,-125,13},{-31,-167,25},{F,23}});
    line(Wall,4,{{-137,-190,23},{-176,-220,18},{-217,-211,11},{-247,-171,5}});
    break;
case 14:
    // The banner ward is wrapped around a stair, with an unlit store
    // below the drakes. Climb back up behind the gatehouse to the roofs.
    line(Wall,4,{{C},{-13,287,9},{-21,250,22},{-54,228,34},{-86,221,37}});
    line(Hall,4,{{-108,274,19},{-132,258,26},{-137,225,36},{-141,196,36}});
    line(Stone,5,{{-207,157,32},{-188,115,25},{-171,84,15},{-198,76,4}});
    line(Hall,4,{{-174,23},{-149,-11,1},{-105,-7,10},{-91,20,19}});
    line(Stone,4,{{-93,97,38},{-74,132,39},{-41,142,38},{-7,141,38}});
    line(Hall,5,{{50,182,27},{57,145,27},{92,125,26},{127,143,22}});
    line(Hall,4,{{118,74,13},{135,47,8},{112,16,7},{78,50,8}});
    line(Wall,4,{{19,-126,12},{44,-169,13},{80,-168,12},{113,-149,11}});
    break;
case 15:
    // Single recessed entry followed by a wax room, low stacks, middle
    // balcony and open roof circuit around the dormer of the high stair.
    line(Hall,4,{{71,277,-12},{103,245,-13},{99,198,-15},{67,177,-17},{33,174,-19}});
    line(Hall,4,{{34,230,-18},{2,239,-17},{-29,226,-16},{-13,200,-18}});
    line(Stone,4,{{-88,191,-13},{-52,166,-12},{-17,167,-15},{-13,200,-18}});
    line(Hall,4,{{-103,232,-4},{-138,268,1},{-183,263,8},{-181,231,9}});
    line(Stone,4,{{F,15},{-217,124,20},{-177,101,22},{-123,135,16}});
    line(Risers,4,{{-87,98,29},{-119,76,33},{-111,45,40},{-76,67,41}});
    line(Roof,4,{{105,128,45},{127,100,43},{173,107,41},{169,153,44}});
    line(Roof,4,{{218,117,36},{245,77,34},{238,32,32},{B,28}});
    line(Stone,4,{{185,-36,29},{139,-28,23},{109,-62,14},{148,-99,14}});
    break;
case 16:
    // The upper promenade gives sight down into the orchard before
    // turning across the back of the hoist to the flooded beds.
    line(Wall,4,{{C},{273,-130,8},{252,-104,12},{F,17}});
    line(Stone,4,{{116,-136,12},{91,-116,4},{62,-129,-8},{9,-188,-18}});
    line(Stone,4,{{-53,-185,-18},{-31,-147,-17},{-61,-126,-16},{-110,-146,-18}});
    line(Silt,5,{{-108,-76,-19},{-70,-62,-20},{-82,-17,-20},{-96,49,-19}});
    line(Risers,4,{{184,-41,3},{152,-25,-1},{115,-36,-6},{75,2,-8},{62,62,-12},{28,92,-14}});
    line(Grave,4,{{-193,-42,-16},{-216,-92,-12},{-264,-69,-8},{-244,0,-12}});
    break;
case 17:
    // There is a fork at the crystal basin and a tucked-away crypt by
    // the cliff. Leave the dark shrine at the far side of the champion.
    line(Silt,5,{{228,188,-9},{206,125,-11},{166,108,-12},{126,133,-14},{81,170,-12}});
    line(Grave,4,{{-95,157,-1},{-112,207,7},{-158,234,17},{-194,196,24},{-181,146,23}});
    line(Earth,4,{{-149,63,31},{-169,35,33},{-137,13,31},{-113,28,30},{-98,66,29}});
    line(Stone,4,{{18,-133,15},{-18,-145,13},{-18,-171,13}});
    line(Hall,4,{{-63,-203,13},{-80,-232,14},{-55,-265,16},{-36,-240,13}});
    break;
case 18:
    // Pillared stair and low colonnade on opposite sides of the entry
    // platform. Both wyvern approaches still have distinct terminations.
    line(Stone,5,{{148,263,13},{126,212,21},{73,206,23},{47,193,26}});
    line(Wall,4,{{-33,137,26},{-79,160,26},{-123,159,23},{-99,116,21}});
    line(Stone,5,{{123,141,24},{132,112,23},{157,95,23},{177,81,24}});
    line(Risers,4,{{B,24},{213,21,20},{187,37,19},{144,31,14}});
    line(Stone,4,{{-115,-104,18},{-106,-142,20},{A,23}});
    line(Hall,5,{{-170,-131,23},{-191,-158,22},{-177,-202,29},{-116,-246,35}});
    break;
case 19:
    // Fold the western side around the bell cloister. The narrow
    // eastern climb terminates in an outdoor memorial above the storm.
    line(Wall,4,{{6,246,15},{-29,202,18},{-75,193,23},{-109,209,27}});
    line(Stone,4,{{-109,209,27},{-163,208,29},{-182,154,41},{B,43}});
    line(Stone,4,{{-130,126,42},{-133,84,41},{-159,63,41},{-148,26,37}});
    line(Hall,4,{{79,76,7},{117,105,14},{158,95,22},{166,52,25},{163,-5,27}});
    line(Risers,4,{{142,-73,38},{161,-113,42},{163,-151,51},{F,61}});
    break;
case 20:
    // A charred shrine balcony, then two ribs of buried masonry on
    // the incline. Neither intrudes on the fire or the final stand.
    line(Ruin,4,{{-160,229,14},{-151,265,19},{-111,271,21},{-90,244,23},{-54,223,24}});
    line(Ash,6,{{-76,143,18},{-13,160,20},{23,144,16}});
    line(Ash,6,{{117,78,12},{82,48,11},{30,43,6},{3,77,5}});
    break;
case 21:
    // Powder and overturned trees conceal a tower stair and an attic
    // route looking down on the lower settlement. Rejoin by the library.
    line(Snow,5,{{198,225,28},{246,206,22},{256,161,18},{222,137,29},{201,157,28}});
    line(Risers,4,{{F,38},{185,64,49},{172,44,56},{139,46,45},{119,61,34},{92,67,29}});
    line(Snow,4,{{100,248,6},{58,265,6},{16,252,8},{-12,217,6},{V}});
    line(Roof,4,{{-167,51,10},{-137,15,19},{-112,22,25},{-66,51,21}});
    line(Roof,3,{{-109,81,16},{-90,108,20},{-56,116,23},{-35,84,25}});
    line(Stone,4,{{20,59,17},{57,56,18},{73,25,17},{N,12}});
    line(Snow,4,{{-83,-85,18},{-113,-120,23},{-99,-171,27},{-65,-207,24}});
    break;
case 22:
    // The upper root has a second branch. Its tip curls into the ice
    // cavern where the buried ladder meets the lower river.
    line(Root,4,{{N,15},{210,44,19},{166,53,24},{133,125,28}});
    line(Root,3,{{B,37},{113,218,38},{81,236,37},{50,204,29},{72,197,30}});
    line(Ice,5,{{-75,87},{-111,104,2},{-134,61,4},{-105,24,2},{-76,-10}});
    line(Ice,5,{{121,22},{153,3,2},{175,-43,3},{155,-75,2},{107,-82}});
    line(Ice,6,{{25,-141},{-6,-166,2},{-52,-156,2},{-43,-111}});
    break;
case 23:
    // Switchbacks in the woods. The wheel opens off a fly-ridden crypt
    // with a lower arcade and a separate stair to the upper gallery.
    line(Snow,4,{{-197,253,8},{-231,208,11},{-221,165,17},{-188,164,22},{-161,196,25}});
    line(Earth,4,{{-108,214,25},{-126,250,24},{-82,263,26},{-34,232,29},{A,28}});
    line(Stone,5,{{138,184,32},{176,146,26},{D,17}});
    line(Crypt,4,{{162,37,3},{139,84,-1},{116,93,-7},{69,65,-9}});
    line(Stone,4,{{4,121,-8},{-21,93,-6},{-47,96,-2},{-78,76,-3}});
    line(Hall,4,{{90,-25,11},{118,-43,13},{115,-85,18},{81,-86,19}});
    line(Grave,4,{{-110,21,8},{-126,58,8},{-168,37,13},{-181,-20,11}});
    break;
case 24:
    // A street has tipped on its side. The broken floor is the inclined
    // way out of the library, the neighboring roof gives a second line.
    line(Ruin,5,{{-160,200,61},{-187,164,54},{-210,168,46},{-215,140,43},{-174,119,35}});
    // The exposed landing extends behind the dogleg. Keep the rubble bank
    // beyond the turn so the camera can follow both ascending and descending.
    strokes.push_back({{-210,168,46},{-208,179,46},6,Stone});
    line(Stone,4,{{-174,119,35},{-165,78,28},{N,25}});
    line(Roof,4,{{-237,-47,13},{-258,-83,19},{-216,-117,22},{-170,-116,19},{-160,-75,9}});
    line(Hall,4,{{-160,-75,9},{-135,-50,9},{-130,-22,8},{-95,-18,5},{-83,-54,3}});
    line(Ruin,4,{{-54,57,14},{-18,82,12},{22,63,6},{45,20,-2},{55,-17,-9}});
    line(Ash,5,{{97,-87,-9},{135,-58,-19},{173,-43,-23},{209,-21,-24},{240,-49,-23}});
    break;
case 25:
    // Skirt the fallen mill on timber or go round its broken axle.
    // The island through the muck leads to a stair along the outer root.
    line(Wood,4,{{-252,-71,5},{-256,-21,6},{-255,18,1},{-222,44,-5}});
    line(Ruin,4,{{-209,-25,6},{-166,-34,8},{-142,-3,5},{-158,41,1},{-182,83,-8}});
    line(Silt,5,{{-81,87,-5},{-41,118,-7},{-2,121,-7},{48,153,-10}});
    line(Silt,5,{{48,153,-10},{88,181,-9},{123,160,-6},{A,-3}});
    line(Root,4,{{231,76,26},{245,24,29},{210,-29,33},{157,-35,39},{127,4,41}});
    break;
case 26:
    // One exposed arrow run with deep shelter bays and a way along the
    // foundation. Only the inner stairs then descend to the drowned city.
    line(Grave,5,{{C,51},{-269,233,52},{-248,185,52},{-210,171,46},{-188,207,46}});
    line(Wall,3,{{-188,207,46},{-174,183,44},{-100,172,43},{-68,169,43},{-59,190,44}});
    line(Stone,4,{{49,149,28},{66,117,27},{48,99,20},{12,64,7}});
    line(Grave,4,{{-91,51,13},{-95,94,15},{-136,85,21},{-150,39,23},{-138,4,26}});
    line(Hall,4,{{-139,-72,26},{-169,-25,26},{-138,4,26}});
    line(Silt,5,{{15,-108,-9},{49,-150,-10},{108,-149,-10},{161,-120,-9},{F,-8}});
    line(Stone,4,{{192,43,-10},{228,39,-8},{251,4,-6},{231,-39,-4},{F,-8}});
    line(Hall,4,{{241,-138,-2},{203,-155,4},{184,-188,8},{224,-222,14}});
    break;
case 27:
    // The cemetery spurs return before the broken bridge. Keep the
    // ruined roadway itself the sole through approach to the church.
    line(Wall,4,{{162,236,10},{134,205,10},{128,171,14},{87,164,17},{57,202,14}});
    line(Stone,4,{{-19,218,15},{-38,177,18},{-75,154,21},{V,24}});
    line(Crypt,4,{{B,23},{-239,91,17},{-222,57,16},{-191,64,16}});
    line(Grave,4,{{-106,63,10},{-113,30,6},{-75,17,3},{-55,39,2},{-37,61,4}});
    line(Stone,4,{{N,23},{118,32,29},{146,66,33}});
    line(Hall,5,{{-108,-148,30},{-151,-138,34},{F,41}});
    line(Stone,4,{{-193,-259,36},{-219,-223,40},{-200,-185,42},{F,41}});
    break;
case 28:
    // The wall by the cage is hollow. Pass the upper tombs or spiral
    // into the lamp niche, then follow a buried ambulatory below it.
    line(Stone,4,{{-273,111,26},{-241,139,31},{-198,126,29},{-187,88,28},{-224,99,30}});
    line(Crypt,4,{{-191,41,19},{-164,16,14},{-178,-10,6},{-217,-21,5}});
    line(Crypt,4,{{B,-9},{-219,-91,-8},{-247,-52,-4},{-217,-21,5}});
    line(Stone,4,{{-117,44,-14},{-131,93,-14},{-98,113,-14},{-76,87,-14}});
    line(Crypt,4,{{48,168,-12},{63,208,-11},{103,212,-7},{F,-4}});
    break;
case 29:
    // Only the doorway and a crumbled garden remain recognizable.
    // The two lower folds curl around the extent of the dune sea.
    line(Stone,4,{{C},{-101,259,9},{-91,223,14},{-48,217,15},{-14,251,12}});
    line(Ruin,5,{{-14,251,12},{5,216,11},{55,211,10}});
    line(Ash,6,{{121,188,18},{171,167,23},{186,119,20},{F,23}});
    line(Ash,7,{{-61,131,13},{-120,171,12},{-167,135,9},{-188,72,7},{-138,4,4}});
    break;
}
