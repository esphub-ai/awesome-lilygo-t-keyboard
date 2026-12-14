#include "world.h"
namespace quartet {
const Pixel mint = rgb(0x6affca), sky = rgb(0x5bd1ff), pink = rgb(0xffb3d2), sand = rgb(0xffcd82);
static void stars(Canvas &q, int id, float t, Pixel c) {
  for (int j = 0; j < 15; j++) {
    int x = (j * 57 + id * 31) % 126, y = (j * j * 13 + id * 43) % 112;
    q.star(x, y, 2 + int(1.3f * sinf(j + t * 2)), c);
  }
}
static void moon(Canvas &q, int x, int y, int r, Pixel c) {
  q.bead(x, y, r, c);
  q.bead(x - r * .42f, y - r * .3f, r * .23f, mix(c, ink, 4));
  q.bead(x + r * .2f, y + r * .4f, r * .14f, mix(c, ink, 4));
}
static void bloom(Canvas &q, int x, int y, int size, Pixel c) {
  for (int j = 0; j < 5; j++)
    q.bead(x + size * cosf(j * 1.257f), y + size * sinf(j * 1.257f), size * .68f, c);
  q.bead(x, y, size * .6f, gold);
}
void World::backdrop(Canvas &q, int i, bool pet) const {
  const U ms = now % 600000;
  const float t = ms * .001f;
  const Pixel bg[] = {0,      0x0130, 0x1110, 0x18ec, 0x0806, 0x1005, 0x38c7,
                      0x25ff, 0x02ce, 0x1806, 0x451f, 0x1028, 0x0804, 0x292a,
                      0x553f, 0x1007, 0x518f, 0x212b, 0x1008, 0x20cb};
  q.rect(0, 0, 128, 128, bg[scene]);
  int off = i * 128;
  switch (scene) {
  case REEF:
    for (int j = 0; j < 4; j++)
      q.oval(10 + j * 36, 0, 23, 10 + 5 * sinf(t + j), 0x0255);
    for (int j = 0; j < 3; j++) {
      int x = wrap(ms / 15 + j * 151, 574) - 30 - off, y = 25 + 34 * j + 6 * sinf(t + j);
      q.oval(x, y, 12, 6, gold);
      q.oval(x - 12, y, 4, 7, red);
      q.bead(x + 6, y, 1.7f, ink);
    }
    for (int j = 0; j < 8; j++)
      q.oval(j * 18, 128, 7, 13 + 6 * cosf(t + j), j % 2 ? mint : 0x2694);
    break;
  case SNOW:
  case SKATE:
    stars(q, i, t, sky);
    for (int j = 0; j < 4; j++) {
      int x = wrap(j * 44 - int(ms / 55), 176) - 20;
      for (int k = 0; k < 62; k++)
        q.line(x - k / 2, 44 + k, x + k / 2, k < 14 ? white : 0x3af3);
    }
    q.rect(0, 104, 128, 24, scene == SKATE ? sky : white);
    break;
  case RAINY:
    for (int j = 0; j < 5; j++)
      q.bead(j * 32, 1, 17 + 5 * sinf(t + j), 0x4333);
    for (int j = 0; j < 27; j++) {
      int y = (ms / 6 + j * 43) % 140;
      q.stroke((j * 47) % 128, y, (j * 47) % 128 - 3, y + 8, 1, sky);
    }
    q.oval(64, 116, 56, 7, 0x3bfb);
    break;
  case SPACE:
  case MOON:
    stars(q, i, t, white);
    if (scene == SPACE) {
      int x = int(ms / 24) % 600 - 40 - off;
      q.oval(x, 29, 31, 7, pink);
      moon(q, x, 29, 19, gold);
      q.arc(x, 29, 31, 7, 2, pink);
    } else {
      moon(q, 22 + i * 26, 26, 23, 0xff35);
      q.oval(64, 143, 112, 39, 0x84b6);
      q.oval(89, 118, 18, 4, 0x52af);
      q.oval(22, 113, 10, 3, 0x52af);
    }
    break;
  case DISCO:
    for (int j = 0; j < 12; j++) {
      int h = 34 + 28 * sinf(t * 7 + j * .83f + i);
      for (int k = 0; k < h; k += 6)
        q.rect(j * 11, 123 - k, 9, 4, mix(palette[(j + i) % 4], ink, k / 3));
    }
    for (int j = 0; j < 4; j++)
      q.stroke(64, 0, 64 + 80 * sinf(t * 2 + j), 52, 2, mix(palette[j], ink, 14));
    break;
  case SUSHI:
  case CAFE:
    for (int j = 0; j < 8; j++)
      q.rect(j * 16, 0, 14, 128, scene == SUSHI ? 0x5949 : 0x49c9);
    for (int j = 0; j < 3; j++) {
      int x = 16 + j * 48;
      q.rect(x, 0, 2, 19, ink);
      q.oval(x, 17 + 2 * sinf(t + j), 11, 14, scene == SUSHI ? red : sand);
    }
    q.rect(0, 94, 128, 34, 0xa365);
    q.rect(0, 97, 128, 3, sand);
    break;
  case TRAIN:
  case BALLOON:
  case BEACH:
    for (int j = 0; j < 3; j++) {
      int x = wrap(j * 68 - int(ms / (scene == TRAIN ? 14 : 70)), 204) - 40;
      q.oval(x, 22 + j * 8, 22, 7, white);
      q.bead(x + 4, 18 + j * 8, 9, white);
    }
    if (scene == BEACH) {
      q.rect(0, 69, 128, 59, 0x05f8);
      q.rect(0, 103, 128, 25, sand);
      for (int j = 0; j < 8; j++)
        q.oval(j * 18, 98 + 3 * sinf(j + t * 2), 12, 5, white);
    } else if (scene == TRAIN) {
      for (int j = 0; j < 5; j++) {
        int x = wrap(j * 39 - int(ms / 5), 195) - 25;
        q.rect(x, 50 + (j % 3) * 8, 33, 50, 0x3270);
        for (int k = 0; k < 3; k++)
          q.rect(x + k * 9 + 3, 75, 5, 9, gold);
      }
      for (int j = 0; j < 2; j++)
        q.rect(j * 120, 0, 8, 128, ink);
      q.rect(0, 103, 128, 25, 0x920b);
    } else
      for (int j = 0; j < 2; j++) {
        int x = 17 + j * 92, y = 114 - int((ms / 39 + 67 * j + 23 * i) % 141);
        q.stroke(x, y, x + 4, y + 30, 1, white);
        q.oval(x, y, 13, 16, palette[(i + j + 1) % 4]);
      }
    break;
  case GARDEN:
  case SAKURA:
    if (scene == SAKURA) {
      // Identical canopy across all four panels. Only petals move.
      static Pixel canopy[46 * 128];
      static bool cached = false;
      if (cached)
        memcpy(q.data, canopy, sizeof(canopy));
      else {
        q.stroke(0, 41, 97, 0, 4, ink);
        q.stroke(128, 33, 90, 0, 3, ink);
        for (int j = 0; j < 9; j++)
          bloom(q, j * 15, 14 + 10 * sinf(j * 2), 7, pink);
        memcpy(canopy, q.data, sizeof(canopy));
        cached = true;
      }
    }
    q.rect(0, 102, 128, 26, 0x352c);
    for (int j = 0; j < 7; j++) {
      int x = 6 + 19 * j + 3 * cosf(t + j), y = 107 - 11 * cosf(j + i);
      q.stroke(x, y, x + 2, 128, 2, 0x1390);
      bloom(q, x, y, pet ? 7 : 4, scene == GARDEN ? palette[j % 4] : pink);
    }
    break;
  case HALLOW:
    moon(q, 92, 26, 21, gold);
    for (int j = 0; j < 5; j++) {
      int x = wrap(ms / 19 + j * 112, 560) - 24 - off, y = 16 + 10 * sinf(t + j);
      q.arc(x - 6, y, 6, 5 * sinf(t * 9), 2, 0);
      q.arc(x + 6, y, 6, 5 * sinf(t * 9), 2, 0);
    }
    for (int j = 0; j < 9; j++)
      q.oval(16 * j, 128, 10, 22 + 11 * sinf(j * 3), 0);
    break;
  case FIREWORK:
  case CAMP:
  case DREAM:
    stars(q, i, t, scene == DREAM ? pink : white);
    if (scene == CAMP) {
      for (int j = 0; j < 7; j++) {
        int x = j * 22;
        for (int k = 0; k < 47; k++)
          q.line(x - k / 3, 64 + k, x + k / 3, 0x0228);
      }
    } else if (scene == DREAM) {
      moon(q, 99, 23, 19, gold);
      q.bead(91, 18, 17, bg[scene]);
      for (int j = 0; j < 6; j++)
        q.bead(25 * j, 131, 26 + 5 * sinf(j + t), 0xb4fe);
    }
    break;
  case ARCADE:
    for (int j = 0; j < 7; j++)
      q.rect(0, 80 + j * j, 128, 1, 0x5935);
    for (int j = -5; j <= 5; j++)
      q.stroke(64 + 9 * j, 80, 64 + 22 * j, 127, 1, 0x5935);
    for (int j = 0; j < 9; j++)
      q.rect(j * 14, 12, 12, 6, palette[(j + ms / 180) % 4]);
    break;
  }
}
void World::props(Canvas &q, int i, int x, int y, bool pet) const {
  U ms = now % 600000;
  float t = ms * .001f;
  switch (scene) {
  case REEF:
    for (int j = 0; j < (pet ? 15 : 6); j++) {
      int h = 128 - (ms / 24 + 23 * j) % 145, xx = (j % 2 ? 109 : 15) + 7 * sinf(j + h * .04f);
      q.bead(xx, h, 5, sky);
      q.bead(xx, h, 4, 0x0251);
      q.bead(xx - 2, h - 2, 1, white);
    }
    break;
  case SNOW:
  case SAKURA:
    for (int j = 0; j < (pet ? 50 : 18); j++) {
      int h = (ms / 27 + 17 * j) % 135, xx = (j * 47) % 128 + 8 * cosf(j + h * .04f);
      q.oval(xx, h, scene == SNOW ? 1.8f : 3.5f, 1.8f, scene == SNOW ? white : pink);
    }
    if (scene == SNOW) {
      q.rect(x - 32, y + 22, 64, 10, red);
      q.rect(x + 13, y + 25, 10, 24, red);
    }
    break;
  case RAINY:
    q.stroke(x + 34, y - 34, x + 34, y + 18, 2, sand);
    q.oval(x, y - 39, 51, 10, pet ? mint : gold);
    for (int j = -2; j <= 2; j++)
      q.oval(x + j * 19, y - 35, 10, 6, j % 2 ? sand : gold);
    if (pet)
      q.arc(64, 115, 42, -5, 2, white);
    break;
  case SPACE:
  case MOON:
    for (int j = 0; j < 55; j++) {
      float a = j * .11424f;
      q.bead(x + 49 * cosf(a), y + 46 * sinf(a), 2.9f, pet ? gold : sky);
    }
    q.arc(x - 21, y - 39, 8, -4, 1.8f, white);
    q.rect(x - 20, y + 37, 40, 7, 0xcedb);
    if (scene == MOON) {
      q.rect(7, 40, 2, 67, white);
      q.rect(8, 40, 17, 12, pet ? gold : red);
    }
    break;
  case DISCO:
  case BEACH:
    for (int s : {-1, 1}) {
      q.oval(x + s * 15, y - 3, 14, 10, ink);
      q.stroke(x + s * 15 - 4, y, x + s * 15 + 2, y - 6, 1, white);
    }
    q.rect(x - 6, y - 6, 12, 3, ink);
    if (scene == BEACH) {
      q.oval(x, y + 30, 52, 11, red);
      for (int j = -1; j <= 1; j++)
        q.oval(x + j * 34, y + 30, 7, 10, white);
    } else
      q.text(pet ? "YEAH" : "DJ", 64, 105, 3, white);
    break;
  case SUSHI: {
    q.oval(64, 110, 58, 12, white);
    q.oval(64, 107, 50, 9, sky);
    q.oval(x, y + 30, 40, 12, white);
    q.oval(x, y + 22, 44, 10, pet ? gold : 0xf329);
    for (int j = -2; j < 3; j++)
      q.stroke(x + j * 14 - 4, y + 27, x + j * 14 + 3, y + 17, 1.4f, 0xff32);
    q.rect(x - 7, y + 13, 14, 29, ink);
    break;
  }
  case TRAIN:
    q.oval(x, y - 31, 36, 10, ink);
    q.rect(x - 30, y - 42, 60, 12, ink);
    q.bead(x, y - 36, 5, gold);
    q.text(pet ? "GO GO" : "EXPRESS", 64, 112, 2, white);
    break;
  case GARDEN:
    for (int j = 0; j < (pet ? 5 : 1); j++) {
      int bx = 64 + 47 * sinf(t * 1.8f + j), by = 36 + 12 * cosf(t * 3 + j);
      for (int s : {-1, 1})
        q.oval(bx + s * 6, by, 6, 4 + 4 * fabsf(sinf(10 * t)), pink);
      q.oval(bx, by, 2, 6, ink);
    }
    break;
  case HALLOW:
    for (int j = 0; j < 31; j++)
      q.line(x - j, y - 58 + j, x + j, 0x502c);
    q.oval(x, y - 29, 45, 5, 0x3011);
    q.rect(x - 21, y - 36, 42, 5, gold);
    if (pet)
      q.text("BOO", 64, 102, 4, gold);
    break;
  case FIREWORK: {
    for (int k = 0; k < 2; k++) {
      float f = pet ? clamp((now - touched[i]) / 700.f, 0, 1)
                    : ((ms + 380 * i + 760 * k) % 1520) / 1520.f;
      for (int j = 0; j < 20; j++) {
        float a = j * .31416f;
        q.bead(25 + 77 * k + 58 * f * cosf(a), 30 + 54 * f * sinf(a) + 34 * f * f, 2.7f - 2 * f,
               palette[(j + i) % 4]);
      }
    }
    break;
  }
  case CAFE:
    q.oval(100, 99, 15, 13, white);
    q.oval(100, 99, 10, 8, 0x5126);
    q.oval(64, 110, 33, 11, white);
    q.rect(31, 88, 66, 22, white);
    q.oval(64, 88, 33, 8, sand);
    q.heart(64, 87, 6, pet ? red : white);
    for (int j = 0; j < 3; j++)
      q.oval(107 + 5 * cosf(t * 4 + j), 78 - (ms / 37 + j * 10) % 32, 3, 5, 0xde9b);
    break;
  case BALLOON:
    q.stroke(24, 63, 37, 107, 1.5f, white);
    q.stroke(104, 63, 91, 107, 1.5f, white);
    q.rect(37, 96, 54, 22, 0xb324);
    q.rect(32, 94, 64, 6, sand);
    for (int j = 0; j < 5; j++)
      q.rect(41 + j * 10, 102, 5, 13, 0xfdaa);
    if (pet)
      q.star(64, 107, 9, gold);
    break;
  case ARCADE:
    for (int j = 0; j < 5; j++)
      q.rect(22 + j * 17, 94, 14, 9, pet ? white : palette[(j + i) % 4]);
    q.rect(43, 109, 42, 6, sky);
    q.bead(64 + 42 * sinf(t * 4), 89 - 7 * fabsf(cosf(t * 4)), 4, gold);
    break;
  case SKATE:
    q.rect(x - 40, y + 34, 80, 7, pet ? gold : red);
    for (int s : {-1, 1}) {
      q.bead(x + s * 25, y + 45, 7, ink);
      q.bead(x + s * 25, y + 45, 3, white);
    }
    for (int j = 0; j < 4; j++)
      q.rect((ms / 4 + 41 * j) % 128, 115 + j * 3, 11, 1, white);
    break;
  case CAMP:
    for (int j = -1; j <= 1; j++)
      q.oval(64 + j * 11, 108, 10, 14 + (pet ? 12 : 0) + 5 * sinf(t * 11 + j), red);
    q.oval(64, 110, 10, 11 + (pet ? 11 : 0), gold);
    q.stroke(8, 115, 50, 93, 2, sand);
    q.oval(50, 93, 8, 6, white);
    break;
  case DREAM:
    for (int j = 0; j < 5; j++)
      q.bead(j * 32, 126, 19 + 4 * sinf(t + j), pet ? pink : white);
    break;
  }
}
} // namespace quartet
