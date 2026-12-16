#pragma once
#include <cstdint>

extern uint8_t jagMemSpace[];

extern uint8_t* jaguarMainRAM;
extern uint8_t* jaguarMainROM;
extern uint8_t* gpuRAM;
extern uint8_t* dspRAM;

enum { UNKNOWN, JAGUAR, DSP, GPU, TOM, JERRY, M68K, BLITTER, OP, DBG };
extern const char* whoName[];

#define GET64(r, a)     (((uint64_t)r[(a)] << 56) | ((uint64_t)r[(a)+1] << 48) | \
                        ((uint64_t)r[(a)+2] << 40) | ((uint64_t)r[(a)+3] << 32) | \
                        ((uint64_t)r[(a)+4] << 24) | ((uint64_t)r[(a)+5] << 16) | \
                        ((uint64_t)r[(a)+6] << 8) | (uint64_t)r[(a)+7])
#define SET32(r, a, v)  r[(a)] = ((v) & 0xFF000000) >> 24, r[(a)+1] = ((v) & 0x00FF0000) >> 16, \
                        r[(a)+2] = ((v) & 0x0000FF00) >> 8, r[(a)+3] = (v) & 0x000000FF
#define GET32(r, a)     ((r[(a)] << 24) | (r[(a)+1] << 16) | (r[(a)+2] << 8) | r[(a)+3])
#define SET16(r, a, v)  r[(a)] = ((v) & 0xFF00) >> 8, r[(a)+1] = (v) & 0xFF
#define GET16(r, a)     ((r[(a)] << 8) | r[(a)+1])
