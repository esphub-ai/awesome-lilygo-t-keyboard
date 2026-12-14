#pragma once
#include "world.h"

namespace quartet {
struct Band {
  int left, top, right, bottom;
  int area() const { return (right - left) * (bottom - top); }
};
struct Updates {
  // At most 13 nested cuts (64 pairs x 128 lines). Reserve room
  // for outstanding siblings even when the split budget runs out.
  static constexpr int maxBands = 160;
  Band band[maxBands];
  int count = 0;
  Pixel *buf = nullptr;
  // At 20 MHz, one window setup takes about 75 us, or 94 RGB565 pixels.
  // Allow smaller cuts first, then merge across the partition boundaries.
  static constexpr int overhead = 96, splitCost = 40;
  using Bits = uint64_t;
  Bits rows[128];

  // Split a dirty region along its long edge, trimming empty rows and
  // columns on both sides. Compare the split against one larger transfer.
  __attribute__((noinline)) int split(int left, int top, int right, int bottom) {
    Bits mask = (~Bits(0) << left) & (~Bits(0) >> (64 - right));
    while (top < bottom && !(rows[top] & mask))
      top++;
    if (top == bottom)
      return 0;
    while (!(rows[bottom - 1] & mask))
      bottom--;
    Bits used = 0;
    for (int y = top; y < bottom; y++)
      used |= rows[y];
    used &= mask;
    left = __builtin_ctzll(used);
    right = 64 - __builtin_clzll(used);
    int w = right - left, h = bottom - top;
    int cost = 2 * w * h + splitCost;
    if (2 * w * h > splitCost && count < maxBands - 36) {
      int saved = count;
      int a, b;
      if (2 * w >= h) {
        int mid = (left + right) / 2;
        a = split(left, top, mid, bottom);
        b = split(mid, top, right, bottom);
      } else {
        int mid = (top + bottom) / 2;
        a = split(left, top, right, mid);
        b = split(left, mid, right, bottom);
      }
      if (a + b < cost)
        return a + b;
      count = saved;
    }
    band[count++] = {2 * left, top, 2 * right, bottom};
    return cost;
  }
  void diff(const Pixel *pixels, Pixel *last) {
    using Pair = uint32_t __attribute__((may_alias));
    const auto *p = reinterpret_cast<const Pair *>(pixels);
    const auto *q = reinterpret_cast<const Pair *>(last);
    for (int y = 0; y < 128; y++) {
      unsigned halves[2];
      for (int half = 0; half < 2; half++) {
        unsigned bits = 0;
        for (int j = 0; j < 32; j += 4) {
          unsigned diff = (p[0] != q[0]) | ((p[1] != q[1]) << 1) | ((p[2] != q[2]) << 2) |
                          ((p[3] != q[3]) << 3);
          bits |= diff << j;
          p += 4;
          q += 4;
        }
        halves[half] = bits;
      }
      rows[y] = halves[0] | (Bits(halves[1]) << 32);
    }
    split(0, 0, 64, 128);
    // Only join rectangles if extra pixels cost less than a window setup.
    // Overlaps are safe because every copy uses the same source frame.
    for (int i = 0; i < count; i++) {
      auto &a = band[i];
      int pick = -1, best = overhead;
      Band result{};
      for (int j = i + 1; j < count; j++) {
        auto b = band[j];
        Band r = {low(a.left, b.left), low(a.top, b.top), high(a.right, b.right),
                  high(a.bottom, b.bottom)};
        int more = r.area() - a.area() - b.area();
        if (more < best) {
          best = more;
          result = r;
          pick = j;
        }
      }
      if (pick >= 0) {
        a = result;
        band[pick] = band[--count];
        i--;
      }
    }
    // Count repeated pixels too, so even overlapping windows fit the DMA buffer.
    int total = 0;
    for (int i = 0; i < count; i++)
      total += band[i].area() + overhead;
    if (total >= 16384 + overhead) {
      count = 1;
      band[0] = {0, 0, 128, 128};
    }
  }
  void plan(const Pixel *pixels, Pixel *last, bool force, bool flip) {
    count = 0;
    if (force || !last)
      band[count++] = {0, 0, 128, 128};
    else
      diff(pixels, last);
    Pixel *d = buf;
    for (int b = 0; b < count; b++) {
      Band &a = band[b];
      int n = a.area();
      Pixel *out = flip ? d + n : d;
      for (int y = a.top; y < a.bottom; y++) {
        int from = y * 128 + a.left;
        const Pixel *p = pixels + from;
        int width = a.right - a.left;
        for (int j = 0; j < width; j += 2) {
          U v;
          memcpy(&v, p + j, 4);
          if (last)
            memcpy(last + from + j, &v, 4);
          if (flip) {
            out -= 2;
            v = __builtin_bswap32(v);
            memcpy(out, &v, 4);
          } else {
            v = ((v & 0xff00ffu) << 8) | ((v >> 8) & 0xff00ffu);
            memcpy(out, &v, 4);
            out += 2;
          }
        }
      }
      if (flip)
        a = {128 - a.right, 128 - a.bottom, 128 - a.left, 128 - a.top};
      d += n;
    }
  }
};
} // namespace quartet
