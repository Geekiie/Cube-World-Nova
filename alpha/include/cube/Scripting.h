#pragma once
// The legacy interface script engine (abstr::Machine and cube::System)
// stores pointers and handles in 32-bit values. Disable it on x64.
#ifndef CUBE_SCRIPTING
#ifdef _WIN64
#define CUBE_SCRIPTING 0
#else
#define CUBE_SCRIPTING 1
#endif
#endif
