#pragma once
#include <stdio.h>
#include <initializer_list>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
namespace quartet {
using U = uint32_t;
using Pixel = uint16_t;
inline int low(int a, int b) { return a < b ? a : b; }
inline int high(int a, int b) { return a > b ? a : b; }
inline float clamp(float a, float b, float c) { return a < b ? b : a > c ? c : a; }
inline Pixel rgb(U c) { return (c >> 8 & 0xf800) | (c >> 5 & 0x7e0) | (c >> 3 & 31); }
inline Pixel mix(Pixel a, Pixel b, int w) {
  U x = (a | (U(a) << 16)) & 0x7e0f81f, y = (b | (U(b) << 16)) & 0x7e0f81f;
  U z = (x + (((y - x) * w) >> 5)) & 0x7e0f81f;
  return z | (z >> 16);
}
const Pixel ink = rgb(0x19142b), white = rgb(0xfffbea), gold = rgb(0xffdb47), red = rgb(0xff4759);
const Pixel palette[] = {rgb(0xff751a), rgb(0x4de7bc), rgb(0xbb95ff), rgb(0xff799e)};
struct Canvas {
  alignas(4) Pixel data[128 * 128];
  void dot(int x, int y, Pixel c, int w = 32) {
    if (unsigned(x) < 128 && unsigned(y) < 128) {
      Pixel &p = data[y * 128 + x];
      p = w == 32 ? c : mix(p, c, w);
    }
  }
  void line(int x, int y, int end, Pixel c) {
    if (unsigned(y) >= 128)
      return;
    for (int i = high(0, x); i <= low(end, 127); i++)
      data[y * 128 + i] = c;
  }
  void oval(float x, float y, float a, float b, Pixel c, Pixel shade = 0) {
    if (b <= 0 || a <= 0 || x + a < 0 || x - a >= 128 || y + b < 0 || y - b >= 128)
      return;
    float inv = 1 / b;
    for (int j = high(0, int(y - b)); j <= low(127, int(y + b)); j++) {
      float h = (j - y) * inv;
      if (h * h >= 1)
        continue;
      float dx = a * sqrtf(1 - h * h);
      int l = int(x - dx), r = int(x + dx);
      l -= l > x - dx;
      r += r < x + dx;
      // Keep the soft light anchored to the panel while the bot breathes.
      int weight = shade && b >= 21 ? low(31, high(1, 16 + (j - 68) * 15 / 37)) : int(16 + 15 * h);
      Pixel v = shade ? mix(c, shade, weight) : c;
      line(l + 1, j, r - 1, v);
      dot(l, j, v, int(32 * (l + 1 - x + dx)));
      dot(r, j, v, int(32 * (x + dx - r + 1)));
    }
  }
  void bead(float x, float y, float r, Pixel c) { oval(x, y, r, r, c); }
  void stroke(float x, float y, float xx, float yy, float r, Pixel c) {
    // Rasterize the body once, then round only the two ends.
    float dx = xx - x, dy = yy - y;
    if (fabsf(dx) + fabsf(dy) < 5) {
      bead(x, y, r, c);
      bead(xx, yy, r, c);
      bead((x + xx) * .5f, (y + yy) * .5f, r, c);
      return;
    }
    float len = sqrtf(dx * dx + dy * dy);
    if (fabsf(dy) >= fabsf(dx)) {
      float step = dx / dy, half = r * len / fabsf(dy);
      int lo = low(y, yy), hi = high(y, yy);
      for (int j = lo; j <= hi; j++) {
        float center = x + step * (j - y);
        line(int(center - half + .5f), j, int(center + half - .5f), c);
      }
    } else {
      float step = dy / dx, half = r * len / fabsf(dx);
      int lo = low(x, xx), hi = high(x, xx);
      for (int j = lo; j <= hi; j++) {
        float center = y + step * (j - x);
        int stop = int(center + half - .5f);
        for (int k = int(center - half + .5f); k <= stop; k++)
          dot(j, k, c);
      }
    }
    bead(x, y, r, c);
    bead(xx, yy, r, c);
  }
  void arc(float x, float y, float w, float h, float r, Pixel c) {
    const float inv = 1 / w;
    for (int j = -int(w); j <= w; j++) {
      float t = j * inv;
      bead(x + j, y + h * (1 - t * t), r, c);
    }
  }
  void star(int x, int y, int r, Pixel c) {
    for (int j = -r; j <= r; j++) {
      int d = r - abs(j);
      d = (d * d + r / 2) / r;
      line(x - d, y + j, x + d, c);
    }
  }
  void heart(float x, float y, int r, Pixel c) {
    bead(x - r * .4f, y, r * .6f, c);
    bead(x + r * .4f, y, r * .6f, c);
    for (int j = 0; j < r; j++)
      line(x - r + j + 1, y + j, x + r - j - 1, c);
  }
  void rect(int x, int y, int w, int h, Pixel c) {
    for (int j = high(0, y); j < low(128, y + h); j++)
      line(x, j, x + w - 1, c);
  }
  void text(const char *s, int x, int y, int size, Pixel color);
  void number(int n, int y, Pixel c) {
    const int digits[] = {0x7b6f, 0x2492, 0x73e7, 0x73cf, 0x5bc9,
                          0x79cf, 0x79ef, 0x7249, 0x7bef, 0x7bcf};
    for (int k = 0; k < 2; k++, n /= 10)
      for (int j = 0; j < 15; j++)
        if (digits[n % 10] & (1 << (14 - j)))
          for (int m = 0; m < 2; m++)
            line(65 - k * 8 + j % 3 * 2, y + j / 3 * 2 + m, 66 - k * 8 + j % 3 * 2, c);
  }
};
struct Spring {
  float x = 0, v = 0;
  void step(float target, float dt) {
    v += ((target - x) * 180 - 17 * v) * dt;
    x += v * dt;
  }
};
enum Mode {
  HOME,
  CATCH,
  ECHO,
  CHORD,
  GO,
  RAIN,
  LEAP,
  BEAT,
  STOP,
  LIGHTS,
  SORT,
  VAULT,
  SUM,
  PONG,
  SNAKE,
  MAZE,
  STACK,
  CUPS,
  PAIRS,
  RACE,
  TUG,
  MENU
};
enum Scene {
  STAR,
  REEF,
  SNOW,
  RAINY,
  SPACE,
  DISCO,
  SUSHI,
  TRAIN,
  GARDEN,
  HALLOW,
  BEACH,
  MOON,
  FIREWORK,
  CAFE,
  BALLOON,
  ARCADE,
  SAKURA,
  SKATE,
  CAMP,
  DREAM
};
extern const char *titles[40];
struct Game {
  int target = 0, mask = 0, stage = 0, step = 0, period = 0, tries = 0, pick = -1, bank = 0;
  int card[8] = {}, secret[4] = {}, pos = 0, dx = 1, dy = 1, px = 0, py = 0, pad = 256;
  int trail[96] = {}, count = 0, food = 0, walls[96] = {};
  int lo[12] = {}, hi[12] = {};
  U mark = 0, jump = 0, flash = 0;
};
inline int first(int mask) { return mask ? __builtin_ctz(unsigned(mask)) : -1; }
inline int wrap(int n, int base) { return (n % base + base) % base; }

struct World {
  U now = 0, last = 0, entered = 0, interaction = 0, pass = 0, start = 0, celebrate = 0, miss = 0,
    beat = 0;
  U touched[4] = {}, wrong[4] = {}, seed = 249181;
  Spring gaze[4], bounce[4], pointer;
  int owner = 0, prev = 0, dir = 1, score = 0, rate = 1, held = 0, seq[16] = {}, length = 1,
      index = 0;
  Mode mode = HOME;
  Game g;
  int page = 0, scene = 0;
  U sceneTime = 0;
  bool autoPlay = true, dirty = false;
  uint8_t best[21] = {};
  void record() {
    if (mode > HOME && mode < MENU && score > best[mode]) {
      dirty = true;
      best[mode] = low(score, 99);
    }
  }
  void round();
  void play(int down, int turn);
  void drawGame(Canvas &, int) const;
  void backdrop(Canvas &, int, bool) const;
  void props(Canvas &, int, int, int, bool) const;
  void drawMenu(Canvas &, int) const;
  void result(bool good, int key);
  void snack();
  void sceneStart(int n, bool cycle) {
    change(HOME);
    autoPlay = cycle;
    scene = n;
    sceneTime = now;
  }
  bool showing = true;
  U random() {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
  }
  int cadence = 775;
  int tempo() const { return cadence; }
  int window() const { return high(420, 1640 - 190 * rate - score * 34); }
  void send(int to) {
    prev = owner;
    owner = to;
    pass = now;
  }
  void next() {
    send((owner + 1 + random() % 3) % 4);
    start = now;
  }
  void teach(int n) {
    cadence = 900 - 125 * rate;
    length = n;
    index = 0;
    showing = true;
    start = now;
    beat = now;
    if (n == 1)
      seq[0] = random() % 4;
    else
      seq[n - 1] = (seq[n - 2] + 1 + random() % 3) % 4;
  }
  void change(Mode m) {
    mode = m;
    entered = interaction = now;
    score = 0;
    celebrate = miss = 0;
    memset(wrong, 0, sizeof wrong);
    memset(touched, 0, sizeof touched);
    if (m == ECHO)
      teach(1);
    else if (m > CATCH && m < MENU)
      round();
    else if (m != MENU)
      next();
  }
  int lit() const {
    if (mode == CATCH)
      return owner;
    if (mode != ECHO || !showing || now - start < 850)
      return -1;
    int t = now - start - 850;
    return t / tempo() < length && t % tempo() < tempo() * 2 / 3 ? seq[t / tempo()] : -1;
  }
  void tick(U ms, int keys, int down, int turn, bool click, bool home) {
    now = ms;
    float dt = clamp((now - last) * .001f, 0, .06f);
    last = now;
    held = keys;
    if (keys || down || turn || click || home)
      interaction = now;
    if (home) {
      sceneStart(0, true);
      page = 0;
      return;
    }
    if (click) {
      if (mode == MENU)
        sceneStart(0, true);
      else
        change(MENU);
      return;
    }
    if (mode == MENU) {
      page = wrap(page + turn, 10);
      if (down) {
        int choice = page * 4 + first(down);
        if (choice < 20)
          change(Mode(choice + 1));
        else
          sceneStart(choice - 20, false);
      } else if (now - interaction > 30000)
        sceneStart(0, true);
      return;
    }
    if (mode == HOME && autoPlay && now - sceneTime >= 18000) {
      scene = (scene + 1) % 20;
      sceneTime = now;
    }
    if (mode != HOME && now - interaction > 90000) {
      sceneStart(0, true);
      return;
    }
    if (mode > ECHO) {
      for (int i = 0; i < 4; i++)
        if (down & (1 << i))
          touched[i] = now;
      play(down, turn);
      record();
      return;
    }

    if (turn) {
      if (mode == HOME) {
        dir = turn > 0 ? 1 : -1;
        send((owner + turn % 4 + 4) % 4);
      } else
        rate = low(4, high(0, rate + turn));
    }
    if (mode == HOME && now - pass > 2550 && !held && now - interaction <= 420000) {
      if (owner == 3 || owner == 0)
        dir = owner ? -1 : 1;
      send(owner + dir);
    }
    if (mode == CATCH && !down && now - start >= U(window())) {
      wrong[owner] = miss = now;
      score = 0;
      next();
    }
    if (mode == ECHO && showing && now - start >= 850u + length * tempo()) {
      showing = false;
      index = 0;
      beat = now;
    }
    for (int i = 0; i < 4; i++)
      if (down & (1 << i)) {
        touched[i] = now;
        bounce[i].v = -204;
        if (mode == HOME) {
          send(i);
          if (((keys | down) & ((keys | down) - 1)) != 0)
            celebrate = now;
        } else if (mode == CATCH) {
          if (i == owner) {
            score = low(score + 1, 99);
            if (score % 5 == 0)
              celebrate = now;
            next();
          } else {
            wrong[i] = miss = now;
            score = 0;
          }
          break;
        } else if (!showing) {
          if (i != seq[index]) {
            wrong[i] = miss = now;
            score = 0;
            teach(1);
          } else if (++index == length) {
            celebrate = now;
            score = length;
            teach(length == 16 ? 1 : length + 1);
          }
          break;
        }
      }
    record();
    pointer.step((float)owner, dt);
    for (int i = 0; i < 4; i++) {
      bool pressed = (keys >> i) & 1;
      float at = mode == HOME ? pointer.x : lit() < 0 ? float(i) : float(lit());
      gaze[i].step(clamp((at - i) * 10, -11, 11) + 2 * sinf(now * .002f + i), dt);
      bounce[i].step(pressed ? 8 : 0, dt);
    }
  }
  void render(Canvas &q, int i) const;
};
} // namespace quartet
