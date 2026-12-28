#pragma once
#include <stdint.h>
typedef uint8_t u8;typedef int8_t s8;typedef uint16_t u16;typedef int16_t s16;typedef uint32_t u32;typedef int32_t s32;typedef volatile u8 vu8;typedef volatile u16 vu16;typedef volatile u32 vu32;
#define UNCACHED(p) ((void*)((u32)(p)|0x20000000))
#define ALIGN16 __attribute__((aligned(16)))
