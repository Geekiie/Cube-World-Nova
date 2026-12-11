#pragma once
#include "cube/Fixed.h"
#include "plasma/Matrix.h"
#include <vector>

namespace cube {
class Sprite;
// The last visible body, in the local floating-point frame in which the meshes were submitted.
struct BodyVoxelPose {
    using Matrix=plasma::Matrix<float>;
    using Color=plasma::Vector<4,float>;
    struct Part { Sprite *sprite; Matrix transform; Color material; };
    std::vector<Part> parts;
    Fixed originX=0, originY=0;

    // Only the main object's color pass and its equipped/attached body pieces enter a scope.
    // Trails, screen widgets, shadows, depth-only draws and combat effects do not participate.
    struct Capture {
        Capture(BodyVoxelPose *pose,Fixed x,Fixed y,Color tint):body(pose),material(tint),previous(active) {
            if(body){body->originX=x;body->originY=y;active=this;}
        }
        ~Capture(){active=previous;}
        BodyVoxelPose *body;
        Matrix transform;
        Color material;
        Capture *previous;
        static inline thread_local Capture *active=nullptr;
    };
};
}
