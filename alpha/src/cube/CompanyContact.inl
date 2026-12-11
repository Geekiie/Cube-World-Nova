void companyContact(World &world,Creature &first,Creature &answer,Creature &target,Art result,
                    ServerUpdates &out) {
    const Point chest=target.m_entityData.position+Point(0,0,target.m_entityData.appearance.size[2]*.1f);
    Vec approach=airForward(Vec(answer.m_entityData.position-first.m_entityData.position));
    if(result==Fusion) {
        FordSurface field;
        const Point sole=travelSole(target);
        if(fordSurface(world,sole,2.f,field) && std::abs(float(sole[2]-field.position[2]))<2.f) {
            if(field.material==BlockWater) {
                fordCue(out,WaterWing,field.position,approach,.81f,Tint(.58f,.82f,.94f,1));
            } else {
                fordCue(out,plateType(field.material),field.position,approach+Vec(0,0,.52f),.65f,field.tint);
                chips(out,field.position,approach*1.4f+Vec(0,0,2.8f),field.tint,.13f,5,ParticleLitCube);
            }
        }
        noise(out,chest,SoundSwirl,.76f);
    } else {
        // Two marks approach the same actual body from the participants' sides.
        // Ranged partners keep their projectile reach. No artificial blade spans the gap.
        for(auto *friendActor:{&first,&answer}) {
            Vec face(friendActor->sightPosition()-chest);
            if(face.squaredLength()<.01f)face=Vec(0,1,0);else face.normalize();
            Point touch=chest+Point(Vec(face[0]*target.m_entityData.appearance.size[0]*.40f,
                                    face[1]*target.m_entityData.appearance.size[1]*.40f,
                                    face[2]*target.m_entityData.appearance.size[2]*.40f));
            const bool second=friendActor==&answer;
            fordCue(out,BladeFlash,touch,second?-face:approach,second?.71f:.45f,
                    second?Tint(1,.84f,.47f,1):Tint(.63f,.83f,.91f,1),second?18.f:0.f);
        }
        if(result==FollowUp) {
            chips(out,chest,Vec(approach[0],approach[1],4.f),Tint(.75f,.83f,.87f,1),.085f,4,ParticleLitCube);
        }
        noise(out,chest,result==Finisher?SoundSmashHit2:SoundHitArrowCritical,result==Finisher?.80f:1.07f);
    }
}
