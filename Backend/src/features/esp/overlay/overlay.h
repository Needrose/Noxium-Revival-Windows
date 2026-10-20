#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct {
    char name[128];
    float x;
    float y;
    float w;
    float h;
    float hp;
    float maxHp;
    float sw;
    float sh;
} DrawFrame;

#ifdef __cplusplus
extern "C" {
#endif

size_t readFrames(uintptr_t base, DrawFrame* out, size_t max); // cpp to objc

#ifdef __cplusplus
}
#endif
