// Native payload for the animation.pose event in the Nova Lantern Vale engine pack.
#pragma once
#include <d3d9.h>
#include "plasma/Matrix.h"

namespace cube {
class Sprite;
struct NovaPoseFrame {
    using Vec = plasma::Vector<3, float>;
    using Matrix = plasma::Matrix<float>;
    IDirect3DDevice9 *device;
    const Matrix &view, &projection;
    double originX, originY;  // Add to absolute block coordinates before converting to float.
    Vec &bodyRotation, &headRotation, &bodyOffset;
    Vec &leftOffset, &rightOffset, &leftRotation, &rightRotation;
    // Optional completion callback. Matrices then contain the transforms actually used to draw.
    void (*afterDraw)(NovaPoseFrame &, Sprite *, const Matrix &, Sprite *, const Matrix &, const Matrix &) = nullptr;
};
}
