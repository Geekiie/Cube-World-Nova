#pragma once
namespace cube { namespace field_sound {
enum Voice { Stone=0x7230, Brass, Pool, Root, Cinder, Paper, Reed, Rime, Sand, Bark,
             Cork, Ratchet, BrokenThread, WingNet, Ladle, Bowl, IceFace, Wake, Last };
inline const char *file(int id) {
    constexpr const char *files[]={
        "field-split-flint.wav","field-turning-brass.wav","field-displaced-water.wav","field-root-tear.wav",
        "field-kiln-chips.wav","field-vellum-flurry.wav","field-rush-snap.wav","field-snow-crust.wav",
        "field-sand-scuff.wav","field-split-bark.wav","angling-cork-dip.wav","angling-cane-ratchet.wav",
        "angling-waxed-line-break.wav","angling-net-fold.wav","camp-ladle-and-rim.wav","camp-bowl-on-mat.wav",
        "angling-ice-face.wav","angling-deep-bow-wash.wav"};
    static_assert(sizeof(files)/sizeof(files[0])==Last-Stone);
    return id>=Stone && id<Last?files[id-Stone]:nullptr;
}
} }
