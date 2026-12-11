#pragma once
#include <algorithm>
#include <cmath>

namespace cube { namespace fieldsound {
// The pan (-1 left .. +1 right) of an emitter at (dx, dy) from the listener,
// for the camera yaw m_cameraRotation[2]. The camera is Rz(yaw)·Ry·Rx(pitch):
// at yaw 0 it looks along -Y (cameraDirection = Rz·Rx·(0,0,1), and the build-mode
// W key moves along Rz·(0,-1,0)). Its view x axis is Rz·(1,0,0), but every scene
// projection is built with a negative aspect (setPerspective(fov, -w/h, ...)),
// which mirrors view +x to the left of the screen. The world is right-handed
// (X east, Y north, Z up), so the screen's right is Rz·(-1,0,0) =
// (-cos yaw, -sin yaw); the D key in build mode moves the same way.
// 2.2.14: the sign was +, which put every positional sound in the wrong ear.
// Subtract fixed world positions before converting them to float so adjacent
// blocks remain distinct far from zero.
inline float bearing(float dx,float dy,float yawDegrees) {
    const float yaw=yawDegrees*.01745329252f;
    const float right=-(dx*std::cos(yaw)+dy*std::sin(yaw));
    const float horizontal=std::sqrt(dx*dx+dy*dy);
    return (std::max)(-.90f,(std::min)(.90f,right/(std::max)(7.f,horizontal)));
}
inline void balance(float *levels,unsigned inputs,float pan) {
    // The matrix has one row per output speaker. Keep all surround sends.
    // Moving a stereo source across the listener also carries some of the
    // opposite input so an instrument recorded on one side remains audible.
    const float amount=std::abs(pan);
    const float quiet=std::sqrt((std::max)(0.f,1.f-amount));
    const unsigned quietRow=pan>0.f?0:inputs,favoredRow=pan>0.f?inputs:0;
    for(unsigned i=0;i<inputs;++i) {
        const float opposite=levels[quietRow+i];
        if(inputs==2)levels[favoredRow+i]+=(opposite-levels[favoredRow+i])*.45f*amount;
        levels[quietRow+i]=opposite*quiet;
    }
}
} }
