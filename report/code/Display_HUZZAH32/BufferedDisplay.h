#pragma once

#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <string.h>

// The eight UI colors fit in four bits per pixel. Compose a page in 38,400
// bytes, then send finished scanlines so the panel never shows a construction pass.
enum UiColor : uint8_t { COL_BG, COL_TITLE, COL_TEXT, COL_HI, COL_HI_TEXT, COL_HINT, COL_SOFT, COL_WARN };

// TFT output service. State handlers draw into memory. loop() calls present() once after the
// state decisions so only changed spans are sent over SPI. No screen drawing occurs in an ISR.
class BufferedDisplay : public Adafruit_GFX {
 public:
  explicit BufferedDisplay(Adafruit_ILI9341 &panel) : Adafruit_GFX(320, 240), panel(panel) {
    for (int y = 0; y < HEIGHT; ++y)
      dirtyEnd[y] = WIDTH;  // Paint the physical panel on the first presentation.
  }

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT)
      return;
    uint8_t &pair = pixels[y][x / 2];
    const int shift = (x & 1) * 4;
    const uint8_t next = (pair & ~(15 << shift)) | ((color & 7) << shift);
    if (next == pair)
      return;
    pair = next;
    mark(y, x, x + 1);
  }

  void fillScreen(uint16_t color) override {
    const uint8_t pair = (color & 7) * 0x11;
    for (int y = 0; y < HEIGHT; ++y) {
      int first = 0, end = sizeof(pixels[y]);
      while (first < end && pixels[y][first] == pair) ++first;
      while (first < end && pixels[y][end - 1] == pair) --end;
      if (first < end) {
        memset(&pixels[y][first], pair, end - first);
        mark(y, first * 2, end * 2);
      }
    }
  }

  // Photo pixels live in flash. Expand one row at a time so the regular UI
  // keeps its small buffer and the physical panel holds the full-color image.
  void presentPhoto(const uint8_t (&indices)[240][320], const uint16_t (&colors)[256]) {
    if (photoVisible) return;
    uint16_t line[320];
    panel.startWrite();
    panel.setAddrWindow(0, 0, WIDTH, HEIGHT);
    for (int y = 0; y < HEIGHT; ++y) {
      for (int x = 0; x < WIDTH; ++x)
        line[x] = colors[indices[y][x]];
      panel.writePixels(line, WIDTH);
    }
    panel.endWrite();
    photoVisible = true;
  }

  void present() {
    if (photoVisible) {
      // Every panel pixel was replaced, including areas the menu considers clean.
      for (int y = 0; y < HEIGHT; ++y) mark(y, 0, WIDTH);
      photoVisible = false;
    }
    if (firstRow >= endRow)
      return;
    static const uint16_t palette[] = {
        panel.color565(255, 228, 238), panel.color565(236, 72, 153),
        panel.color565(110, 30, 75),   panel.color565(255, 105, 180),
        0xffff,                                    panel.color565(180, 100, 140),
        panel.color565(255, 182, 213), panel.color565(200, 0, 70)};
    uint16_t line[320];
    panel.startWrite();
    for (int y = firstRow; y < endRow; ++y) {
      const int left = dirtyStart[y], end = dirtyEnd[y];
      if (left >= end)
        continue;
      for (int x = left; x < end; ++x) {
        const int index = (pixels[y][x / 2] >> ((x & 1) * 4)) & 7;
        line[x - left] = palette[index];
      }
      panel.setAddrWindow(left, y, end - left, 1);
      panel.writePixels(line, end - left);
      dirtyStart[y] = WIDTH;
      dirtyEnd[y] = 0;
    }
    panel.endWrite();
    firstRow = HEIGHT;
    endRow = 0;
  }

 private:
  void mark(int y, int first, int end) {
    if (first < dirtyStart[y]) dirtyStart[y] = first;
    if (end > dirtyEnd[y]) dirtyEnd[y] = end;
    if (y < firstRow) firstRow = y;
    if (y >= endRow) endRow = y + 1;
  }
  Adafruit_ILI9341 &panel;
  bool photoVisible = false;
  uint8_t pixels[240][160]{};
  uint16_t dirtyStart[240]{}, dirtyEnd[240]{};
  int firstRow = 0, endRow = 240;
};
