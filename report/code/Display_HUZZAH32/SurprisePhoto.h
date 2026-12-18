#pragma once
#include <stdint.h>

// Archive artwork for the Surprise menu. The original personal photograph
// is replaced with a plain teal frame. Both arrays retain their dimensions.
namespace SurprisePhoto {
constexpr int WIDTH = 320;
constexpr int HEIGHT = 240;
static const uint16_t palette[256] = {0x046F};
static const uint8_t pixels[HEIGHT][WIDTH] = {};
}  // namespace SurprisePhoto
