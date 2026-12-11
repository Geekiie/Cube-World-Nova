#pragma once
namespace cube::lantern_hanger {
// Generated plant metadata. The attachment is measured from the lantern's base
// column to the underside of the first structural block above it.
constexpr unsigned Shift=24, Mask=31u<<Shift;
inline void set(unsigned &flags,int rise) { flags=(flags&~Mask)|(unsigned(rise)<<Shift); }
inline int rise(unsigned flags) { return int((flags&Mask)>>Shift); }
}
