#include "world.h"
namespace quartet {
const char *titles[40] = {"STAR",  "ECHO",  "DUET",  "GO",    "DROP",  "JUMP",  "BEAT",  "DIAL",
                          "DARK",  "SORT",  "CODE",  "SUM",   "PONG",  "SNAKE", "MAZE",  "STACK",
                          "CUPS",  "PAIRS", "DASH",  "TUG",   "HOME",  "REEF",  "SNOW",  "RAIN",
                          "ORBIT", "DISCO", "SUSHI", "TRAIN", "BLOOM", "SPOOK", "BEACH", "MOON",
                          "BOOM",  "CAFE",  "FLOAT", "PIXEL", "PETAL", "SKATE", "CAMP",  "DREAM"};
void Canvas::text(const char *s, int x, int y, int size, Pixel color) {
  static const int letters[] = {025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755,
                                072227, 011152, 055655, 044447, 057755, 057775, 025552, 065644,
                                025573, 065655, 034217, 072222, 055557, 055552, 055775, 055255,
                                055222, 071247, 075557, 026227, 071747, 071717, 055711, 074717,
                                074757, 071111, 075757, 075717};
  x -= (strlen(s) * 4 - 1) * size / 2;
  for (; *s; s++, x += 4 * size) {
    int v = *s >= 'A' && *s <= 'Z'   ? letters[*s - 'A']
            : *s >= '0' && *s <= '9' ? letters[26 + *s - '0']
                                     : 0;
    for (int j = 0; j < 15; j++)
      if (v & (1 << (14 - j)))
        rect(x + j % 3 * size, y + j / 3 * size, size, size, color);
  }
}
static void buddy(Canvas &q, int x, int y, int r, Pixel c, int i, bool happy = false) {
  if (i == 0)
    for (int k = 0; k < 8; k++)
      q.bead(x + .78f * r * cosf(.7854f * k), y + .78f * r * sinf(.7854f * k), r * .36f, c);
  if (i == 1) {
    q.oval(x - r * .2f, y - r, r * .35f, r * .19f, gold);
    q.oval(x + r * .19f, y - r * 1.12f, r * .25f, r * .24f, c);
  }
  if (i == 2)
    for (int s : {-1, 1})
      q.oval(x + s * r * .64f, y - r * .62f, r * .3f, r * .56f, c);
  if (i == 3)
    for (int j = -1; j <= 1; j++)
      q.oval(x + j * r * .6f, y + r * .6f, r * .36f, r * .52f, c);
  q.oval(x, y, r, r * .91f, mix(c, white, 6), c);
  for (int s : {-1, 1}) {
    int xx = x + s * r * .32f;
    if (happy)
      q.arc(xx, y, high(2, r / 6), -r * .14f, 1 + r * .032f, ink);
    else
      q.oval(xx, y - 1, r * .11f, r * .16f, ink);
    q.oval(x + s * r * .54f, y + r * .18f, r * .15f, r * .07f, mix(c, red, 16));
  }
  q.arc(x, y + r * .16f, high(1, r / 8), r * .07f, 1, ink);
}
void World::drawMenu(Canvas &q, int i) const {
  int n = page * 4 + i;
  Pixel c = palette[i];
  char label[24];
  q.rect(0, 0, 128, 128, mix(ink, 0, 11));
  snprintf(label, sizeof label, "%s %d", page < 5 ? "PLAY" : "SHOW", page % 5 + 1);
  q.text(label, 64, 8, 2, c);
  for (int k = 0; k < 5; k++)
    q.bead(44 + k * 10, 24, 2, k == page % 5 ? white : 0x4229);
  float t = now * .005f + i;
  buddy(q, 64, 54 + 3 * sinf(t), 19, c, i, cosf(t) > .5f);
  q.star(24, 51 + 7 * sinf(t), 5, gold);
  q.star(104, 48 - 6 * sinf(t), 4, white);
  q.text(titles[n], 64, 80, 4, white);
  if (n < 20) {
    snprintf(label, sizeof label, "BEST %02d", best[n + 1]);
    q.text(label, 64, 109, 2, c);
  } else
    q.text("PIN", 64, 109, 2, c);
}
void World::drawGame(Canvas &q, int i) const {
  int dt = now - start, age = now - g.mark, offset = i * 128;
  int lane = g.target == i;
  Pixel c = palette[i], green = palette[1], blue = rgb(0x54baff), dim = rgb(0x3b3554);
  bool tap = touched[i] && now - touched[i] < 220;
  int bob = 3 * sinf(now * .006f + i);
  char str[32];
  q.rect(0, 0, 128, 128, 0x0802);
  auto top = [&](const char *msg) {
    q.rect(0, 0, 128, 18, 0x0802);
    q.text(msg, 64, 5, 2, white);
  };
  auto hint = [&](const char *msg, Pixel col) { q.text(msg, 64, 111, 2, col); };
  auto pet = [&](int y, bool active) {
    buddy(q, 64, y + bob, 26, active ? c : mix(c, ink, 19), i, tap);
  };
  auto bar = [&](int n, int total) {
    q.rect(12, 99, 104, 4, dim);
    q.rect(12, 99, low(104, high(0, 104 * n / total)), 4, gold);
  };
  auto num = [&](int v, Pixel color) {
    snprintf(str, sizeof str, "%d", v);
    q.text(str, 64, 38, 8, color);
  };
  if (i == 3) {
    snprintf(str, sizeof str, "PTS %02d", score);
    top(str);
  } else
    top(titles[mode - 1]);
  switch (mode) {
  case CHORD: {
    bool on = g.mask >> i & 1;
    pet(58, on);
    if (on)
      q.star(103, 35, 10, gold);
    bar(g.period + 550 - dt, g.period + 550);
    hint(on ? (held >> i & 1 ? "HOLD" : "PRESS") : "", gold);
    break;
  }
  case GO: {
    bool go = dt >= g.period;
    q.bead(64, 60, 37, go ? green : red);
    q.text(go ? "GO" : "WAIT", 64, 50, 4, ink);
    hint(go ? "TAP" : "", white);
    break;
  }
  case RAIN: {
    int y = 14 + dt * 90 / g.period;
    q.oval(64, 99, 32, 9, dim);
    q.oval(64, 97, 26, 5, ink);
    if (lane) {
      for (int k = 3; k > 0; k--)
        q.bead(64, y - k * 9, 5 - k, mix(gold, ink, k * 7));
      q.star(64, y, 15, gold);
      q.star(64, y, 7, white);
      hint(dt * 100 >= g.period * 70 ? "CATCH" : "WAIT", gold);
    } else
      buddy(q, 64, 66 + bob, 18, c, i);
    break;
  }
  case LEAP: {
    q.rect(0, 101, 128, 3, dim);
    int y = 82 - (lane && g.jump ? int(47 * sinf((now - g.jump) * .004553f)) : 0);
    buddy(q, 64, y, 17, c, i, tap);
    if (lane) {
      int x = 257 - dt * 260 / g.period;
      for (int j = 0; j < 23; j++)
        q.rect(x - j / 2, 78 + j, j + 1, 1, red);
      hint(dt * 100 >= g.period * 40 && dt * 100 <= g.period * 60 ? "JUMP" : "READY", gold);
    }
    break;
  }
  case BEAT: {
    int y = 90 - (g.period - age) * 85 / g.period;
    q.rect(0, 89, 128, 3, dim);
    q.bead(64, 90, 13, c);
    q.bead(64, 90, 10, ink);
    if (lane) {
      q.bead(64, y, 9, gold);
      q.bead(62, y - 2, 3, white);
    }
    if (tap)
      q.star(64, 65, 15, c);
    hint(lane ? "TAP ON RING" : "", white);
    break;
  }
  case STOP:
    for (int j = 0; j < 24; j++) {
      float a = j * .261799f;
      int x = 64 + sinf(a) * 39, y = 61 - cosf(a) * 39;
      q.bead(x, y, j == g.pos ? 6 : 4, abs(j - g.target) <= 1 ? green : dim);
      if (j == g.pos)
        q.bead(x, y, 4, white);
    }
    buddy(q, 64, 61, 18, c, i, tap);
    hint("HIT GREEN", green);
    break;
  case LIGHTS: {
    bool on = g.mask >> i & 1;
    q.bead(64, 58, 36, on ? 0x72e3 : ink);
    q.bead(64, 58, 28, on ? gold : dim);
    if (on)
      q.star(64, 58, 18, white);
    hint("ALL OFF", white);
    break;
  }
  case SORT:
  case SUM:
    if (mode == SUM) {
      snprintf(str, sizeof str, "MAKE %d", g.target);
      top(str);
    }
    q.rect(20, 24, 88, 71, g.pick == i ? gold : c);
    q.rect(24, 28, 80, 63, ink);
    num(g.card[i] + (mode == SORT), white);
    hint(g.pick == i ? "PICKED" : mode == SORT ? "SWAP" : "ADD TWO", c);
    break;
  case VAULT: {
    bool ok = g.mask >> i & 1;
    num(g.card[i], ok ? green : white);
    hint(ok ? "LOCKED" : g.card[i] < g.secret[i] ? "HIGHER" : "LOWER", ok ? green : gold);
    break;
  }
  case PONG:
    q.rect(0, 15, 128, 3, c);
    q.rect(g.pad - 56 - offset, 108, 112, 8, c);
    q.bead(g.px - offset, g.py, 6, gold);
    q.bead(g.px - offset - 1, g.py - 1, 2, white);
    break;
  case SNAKE:
  case MAZE: {
    const char *arrows[] = {"LEFT", "UP", "DOWN", "RIGHT"};
    for (int k = 0; k < 24; k++) {
      int j = k % 4 + i * 4 + 16 * (k / 4), x = k % 4 * 32, y = 17 + k / 4 * 15;
      if (mode == SNAKE) {
        q.rect(x + 1, y + 1, 30, 13, ink);
        if (g.food == j)
          q.heart(x + 16, y + 6, 6, red);
        for (int m = 0; m < g.count; m++)
          if (g.trail[m] == j) {
            q.rect(x + 2, y + 1, 28, 13, m ? green : gold);
            if (!m) {
              q.bead(x + 11, y + 6, 2, ink);
              q.bead(x + 21, y + 6, 2, ink);
            }
          }
      } else {
        int wall = g.walls[j];
        if (wall & 1)
          q.rect(x, y, 2, 15, blue);
        if (wall & 2)
          q.rect(x, y, 32, 2, blue);
        if (wall & 4)
          q.rect(x, y + 13, 32, 2, blue);
        if (wall & 8)
          q.rect(x + 30, y, 2, 15, blue);
        if (j == 95)
          q.star(x + 16, y + 7, 7, gold);
        if (j == g.pos)
          q.bead(x + 16, y + 7, 5, green);
      }
    }
    hint(arrows[i], tap ? white : c);
    break;
  }
  case STACK: {
    for (int j = 0; j < g.count; j++)
      q.rect(g.lo[j] - offset, 111 - 8 * j, g.hi[j] - g.lo[j], 7, palette[j % 4]);
    int w = g.hi[g.count - 1] - g.lo[g.count - 1];
    q.rect(g.pos - offset, 111 - 8 * g.count, w, 7, gold);
    break;
  }
  case CUPS: {
    bool moving = g.step && g.step <= 3 + low(score, 5);
    for (int j = 0; j < 4; j++) {
      int x = 64 + j * 128 - offset, y = 66;
      if (moving && (j == g.pick || j == g.pick + 1)) {
        float f = clamp(age * 1.f / g.period, 0, 1);
        int s = j == g.pick ? 1 : -1;
        x += s * 128 * f;
        y += s * 25 * sinf(3.14159f * f);
      }
      q.oval(x, y + 15, 32, 7, 0x6ab5);
      q.rect(x - 27, y - 15, 54, 30, 0x8cbf);
      q.oval(x, y - 15, 27, 6, 0xc65f);
      q.star(x, y, 10, white);
    }
    if ((!g.step || g.stage) && i == g.pos)
      q.bead(64, 96, 9, gold);
    hint(!g.step ? "LOOK" : moving ? "FOLLOW" : "FIND", gold);
    break;
  }
  case PAIRS: {
    int j = 4 * g.bank + i;
    bool shown = (g.mask >> j & 1) || g.pick == j || g.tries == j + 1;
    if (shown)
      buddy(q, 64, 60, 26, palette[g.card[j]], g.card[j], (g.mask >> j) & 1);
    else {
      q.rect(37, 29, 54, 61, dim);
      q.star(64, 60, 14, white);
    }
    hint(g.bank ? "B  TURN" : "A  TURN", c);
    break;
  }
  case RACE: {
    q.rect(0, 57, 128, 2, dim);
    q.rect(0, 94, 128, 2, dim);
    buddy(q, 16 + g.pos - offset, 40, 14, green, 1);
    buddy(q, 16 + 480 * dt / high(3800, 8000 - score * 280) - offset, 76, 14, red, 2);
    if (lane)
      hint("TAP", gold);
    break;
  }
  case TUG:
    q.rect(0, 62, 128, 5, 0xdd89);
    q.rect(g.pos - offset - 3, 42, 7, 39, red);
    buddy(q, 64, 63 + bob, 24, i < 2 ? green : palette[3], i, tap);
    hint(i < 2 ? "TEAM A" : "TEAM B", c);
    break;
  default:
    break;
  }
  if (g.stage) {
    Pixel v = g.stage > 0 ? green : red;
    q.rect(0, 0, 128, 18, v);
    if (mode == TUG)
      q.text(g.target ? "B WINS" : "A WINS", 64, 4, 2, ink);
    else {
      snprintf(str, sizeof str, g.stage > 0 ? "YES %02d" : "MISS", score);
      q.text(str, 64, 4, 2, ink);
    }
  }
}
} // namespace quartet
