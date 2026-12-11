#pragma once
// 2.2.11 (FEEDBACK 17, the player: "lanterns and glowing things still feel pretty gray rather than
// illuminating"). How the frame's point lights light the world after dark.
//
// Alpha's vertex shader adds each point light as (1 - d^2/r^2)^2 x incidence x colour to the lighting,
// multiplies that by the surface colour and caps the whole at 1.2. Most Nova lamps take their colour
// from the plant or object (the ward lamp's .68/.48/.28, a candle's .73/.42/.14), so on grey stone at
// night a lamp at half its radius returned about .2/.12/.04: a dim grey-brown smudge, never a pool of
// light. Only ten of the sixteen lights a chunk is given ever reached the shader.
//
// Now, scaled by how dark the place is (0 by day in open air, 1 at night or below ground):
// - shape(): every light gets a little more saturated, warm lights a little warmer, brighter and
//   wider (2.2.16 values in shape() below; 2.2.11 had x1.75 brightness and x1.30 radius);
// - response(): the shader adds a share of the point light straight on top as glow (so a dark wall
//   or path takes the lamp's hue rather than staying grey) and raises the lighting cap a little.
// By day (d = 0) both are exactly Alpha's. Interface models always get Alpha's (zero constant).
// NOVA_DISABLE=lamp_glow restores the old light for comparison.
#include <algorithm>

namespace cube {
namespace lamp_glow {

// 0 at day in open air, 1 at full night or in a cavern; daylight is the render's 1-at-noon curve
// (about .72 at 18:00, .33 at 20:00, .04 at 22:00).
inline float darkness(float daylight,bool cavern,bool underwater)
{
    if(cavern)return 1.f;
    float t=(.60f-daylight)/.45f;
    t=(std::min)(1.f,(std::max)(0.f,t));
    const float d=t*t*(3.f-2.f*t);
    return underwater?(std::max)(d,.6f):d;
}

// Shapes one light in place (rgb, radius).
// 2.2.16 (the player: "campfires are WAY too bright, there's one in an inn and the entire building is
// glowing orange"; "lanterns are also way too bright"): 2.2.11's x1.75 brightness, x1.30 radius and
// x1.35 saturation stacked on top of the lamps' own (already strong) colours and radii, and the shader
// glow (.22) and cap (+.55) let every wall inside a lamp's reach turn the lamp's colour. Now a lamp
// gets x1.25 at most, x1.08 the radius and x1.12 the saturation, a light gentle warm shift, and its
// brightest channel is held to 1.15 so a hot fire cannot paint a room a flat orange.
inline void shape(float *rgb,float &radius,float dark)
{
    if(dark<=0.f || radius<=0.f)return;
    const float luma=.30f*rgb[0]+.55f*rgb[1]+.15f*rgb[2];
    if(luma<=0.f)return;
    const float chroma=1.f+.12f*dark;
    const bool warm=rgb[0]>=rgb[2];
    const float warmth[3]={1.f+.04f*dark,1.f,1.f-.06f*dark};
    // 2.2.17 (the player: "Campfires and most light sources are still too bright, and the shadows they cast are
    // really hard to see"): x1.12 at most (was x1.25), the brightest channel held to 1.0 (was 1.15).
    const float gain=1.f+.12f*dark;
    float peak=0.f;
    for(int i=0;i<3;++i) {
        float c=luma+(rgb[i]-luma)*chroma;
        if(warm)c*=warmth[i];
        rgb[i]=(std::max)(0.f,c)*gain;
        peak=(std::max)(peak,rgb[i]);
    }
    if(peak>1.f) for(int i=0;i<3;++i) rgb[i]*=1.f/peak;
    radius*=1.f+.04f*dark;
}

// The vertex shader's lampResponse constant (c76): x the share of point light added unweighted by
// the surface colour, y the extra lighting cap over Alpha's 1.2. Zero gives Alpha's light.
// 2.2.16: glow .22 -> .08, extra cap .55 -> .20 (see shape()). 2.2.17: glow .05, extra cap .10, so a lit
// wall keeps its own colour and a fire's shadow stays dark beside it.
inline void response(float dark,float *out)
{
    out[0]=.05f*dark;
    out[1]=.10f*dark;
    out[2]=0.f;
    out[3]=0.f;
}

}
}
