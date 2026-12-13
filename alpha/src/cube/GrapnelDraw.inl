void drawCliffHook(Creature &traveler,SpriteManager &sprites,Sprite *unit,CubeShader *shader,
                   const plasma::Matrix<float> &view,const plasma::Matrix<float> &projection,
                   const Fixed &originX,const Fixed &originY,const plasma::Vector<4,float> &tint)
{
    const auto &state=traveler.m_journey;
    auto &rig=traveler.m_animationState;
    const auto &equipment=traveler.m_entityData.equipment.special;
    if(!state.hookViewMs || traveler.m_entityData.hp<=0 || !rig.m_hasSpriteUpdate || !rig.m_handsSprite ||
       equipment.category!=ItemCategorySpecial || equipment.id!=journey::Hook)return;
    Sprite *hook=sprites.itemSprite(&equipment);
    if(!hook || !unit)return;
    using V=plasma::Vector<3,float>;
    const V hand=rig.m_rightHandMatrix*V(rig.m_handsSprite->sizeX()*.5f,rig.m_handsSprite->sizeY()*.5f,
                                       rig.m_handsSprite->sizeZ()*.54f);
    const auto &q=state.visibleHook;
    const V anchorPoint(float(q[0]+originX),float(q[1]+originY),float(q[2]));
    const float age=float(state.poseLength-state.poseMs);
    const float flight=(std::clamp)(age/110.f,0.f,1.f);
    const V seat=hand+(anchorPoint-hand)*flight;
    V outward=hand-seat;
    const float span=outward.length();
    if(span<.83f || span>42.f)return;
    outward*=1.f/span;
    const float yaw=std::atan2(-outward[0],outward[1])*57.29578f;
    const float tilt=std::atan2(outward[2],std::hypot(outward[0],outward[1]))*57.29578f;
    // The latch ray left .12 blocks of clearance. Its toes rest at the
    // actual face. Model voxel (8.5,8.5,17) lies in the iron eye.
    plasma::Matrix<float> fitting;fitting.identity();fitting.translate(seat-outward*.12f);
    fitting.rotateZ(yaw);fitting.rotateX(tilt-90.f);
    fitting.scale(.043f,.043f,.043f);fitting.translate(-8.5f,-8.5f,-1.f);
    shader->setMatrices(fitting,view,projection);shader->setMaterialColor(tint);hook->draw();
    const V eye=fitting*V(8.5f,8.5f,17.f);
    const V line=eye-hand;
    plasma::Matrix<float> cord;cord.identity();cord.translate(hand);
    cord.rotateZ(std::atan2(-line[0],line[1])*57.29578f);
    cord.rotateX(std::atan2(line[2],std::hypot(line[0],line[1]))*57.29578f);
    cord.scale(.053f,line.length(),.053f);cord.translate(-.5f,0.f,-.5f);
    shader->setMatrices(cord,view,projection);
    shader->setMaterialColor(plasma::Vector<4,float>(.72f,.57f,.35f,1)*tint);unit->draw();
    shader->setMaterialColor(tint);
}
