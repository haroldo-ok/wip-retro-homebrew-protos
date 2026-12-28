#pragma once
#include "assets.h"
static inline s16 isin(u16 a){return sintab[a>>6];}
#define icos(a) isin((u16)((a)+16384))
static inline s16 mulq(s16 a,s16 b){return (s16)(((s32)a*b*2)>>16);}
