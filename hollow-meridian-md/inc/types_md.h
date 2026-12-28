#pragma once
#ifdef HOST_BUILD
#include <stdint.h>
#include <stdbool.h>
typedef uint8_t u8;typedef int8_t s8;typedef uint16_t u16;typedef int16_t s16;typedef uint32_t u32;typedef int32_t s32;
#else
#include <genesis.h>
#endif
