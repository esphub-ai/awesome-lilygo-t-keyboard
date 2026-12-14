#include "world.h"
namespace quartet {
const int flipMask[] = {3, 7, 14, 12};
const int delta[] = {-1, -16, 16, 1};
static bool valid(int a, int d) {
  return d == 0 ? a % 16 != 0 : d == 3 ? a % 16 != 15 : d == 1 ? a >= 16 : a < 80;
}
void World::snack() {
  int rank = random() % (96 - g.count);
  for (int j = 0; j < 96; j++) {
    bool free = true;
    for (int k = 0; k < g.count; k++)
      if (g.trail[k] == j)
        free = false;
    if (free && !rank--) {
      g.food = j;
      return;
    }
  }
}
void World::round() {
  g = Game{};
  start = g.mark = now;
  g.target = random() % 4;
  g.period = high(980, 2100 - 35 * score);
  switch (mode) {
  case CHORD:
    g.mask = 1 << g.target;
    g.mask |= 1 << ((g.target + 1 + random() % 3) % 4);
    break;
  case GO:
    g.period = 1400 + random() % 3200;
    break;
  case BEAT:
    g.period = high(520, 1000 - score * 12);
    g.mark = now;
    break;
  case STOP:
    g.period = high(1050, 2600 - score * 45);
    g.target = 3 + random() % 19;
    break;
  case LIGHTS:
    g.mask = 1 + random() % 15;
    break;
  case SORT:
  case PAIRS: {
    int n = mode == SORT ? 4 : 8;
    for (int j = 0; j < n; j++) {
      g.card[j] = j % 4;
      int k = random() % (j + 1);
      int a = g.card[k];
      g.card[k] = g.card[j];
      g.card[j] = a;
    }
    if (n == 4 && g.card[0] == 0 && g.card[1] == 1 && g.card[2] == 2) {
      g.card[0] = 3;
      g.card[3] = 0;
    }
    break;
  }
  case VAULT:
    for (int j = 0; j < 4; j++) {
      g.secret[j] = random() % 5;
      g.card[j] = (g.secret[j] + 1 + random() % 4) % 5;
    }
    break;
  case SUM: {
    for (int j = 0; j < 4; j++)
      g.card[j] = 1 + random() % 9;
    int k = (g.target + 1 + random() % 3) % 4;
    g.target = g.card[k] + g.card[g.target];
    break;
  }
  case PONG:
    g.px = 256;
    g.py = 25;
    g.dx = (random() & 1) ? 3 : -3;
    g.dy = 2;
    break;
  case SNAKE:
    g.trail[0] = 8 + 16 * 3;
    g.trail[1] = 55;
    g.trail[2] = 54;
    g.count = 3;
    g.dx = g.dy = 3;
    snack();
    break;
  case MAZE: {
    bool visited[96] = {true};
    int stack[96] = {};
    int top = 0;
    for (int &v : g.walls)
      v = 15;
    while (top >= 0) {
      int a = stack[top], opts = 0;
      for (int d = 0; d < 4; d++)
        if (valid(a, d) && !visited[a + delta[d]])
          opts |= 1 << d;
      if (!opts) {
        top--;
        continue;
      }
      int d = random() % 4;
      while (!(opts & (1 << d)))
        d = (d + 1) % 4;
      int b = a + delta[d];
      g.walls[a] ^= 1 << d;
      g.walls[b] ^= 1 << (3 - d);
      visited[b] = true;
      stack[++top] = b;
    }
    break;
  }
  case STACK:
    g.lo[0] = 168;
    g.hi[0] = 344;
    g.count = 1;
    break;
  case CUPS:
    g.pos = g.target;
    g.period = high(360, 740 - score * 22);
    break;
  case RACE:
    g.target = 0;
    break;
  case TUG:
    g.pos = 256;
    break;
  default:
    break;
  }
}
void World::result(bool good, int key) {
  if (good) {
    score = low(99, score + 1);
    celebrate = now;
  } else {
    score = 0;
    miss = now;
    if (key >= 0 && key < 4)
      wrong[key] = now;
  }
  g.flash = now;
  g.stage = good ? 1 : -1;
}
void World::play(int down, int turn) {
  int key = first(down), dt = now - start, age = now - g.mark;
  if (g.stage) {
    if (now - g.flash >= 750)
      round();
    return;
  }
  switch (mode) {
  case CHORD:
    if ((down | held) & ~g.mask)
      result(false, key);
    else if ((held | down) == g.mask)
      result(true, key);
    else if (dt > g.period + 550)
      result(false, -1);
    break;
  case GO:
    if (down)
      result(dt >= g.period && dt < g.period + high(420, 950 - 20 * score), key);
    else if (dt >= g.period + high(420, 950 - 20 * score))
      result(false, -1);
    break;
  case RAIN:
    if (down)
      result(down == (1 << g.target) && dt * 100 >= g.period * 70 && dt <= g.period, key);
    else if (dt > g.period)
      result(false, -1);
    break;
  case LEAP:
    if ((down >> g.target & 1) && !g.jump)
      g.jump = now;
    if (g.jump && now - g.jump > 690)
      g.jump = 0;
    if (dt * 100 >= g.period * 65 && dt * 100 <= g.period * 82 &&
        (!g.jump || now - g.jump < 70 || now - g.jump > 615))
      result(false, g.target);
    else if (dt >= g.period)
      result(true, g.target);
    break;
  case BEAT: {
    int error = abs(age - g.period);
    if (down) {
      if (key == g.target && error < 165) {
        score = low(99, score + 1);
        g.mark += g.period;
        g.target = (g.target + 1 + random() % 3) % 4;
        g.period = high(520, 1000 - score * 12);
      } else
        result(false, key);
    } else if (age > g.period + 165)
      result(false, -1);
    break;
  }
  case STOP: {
    g.pos = (dt % g.period) * 24 / g.period;
    int diff = abs(g.pos - g.target);
    if (down)
      result(diff <= 1, key);
    break;
  }
  case LIGHTS:
    if (down) {
      g.mask ^= flipMask[key];
      if (!g.mask)
        result(true, key);
    }
    break;
  case SORT:
    if (down) {
      if (g.pick < 0)
        g.pick = key;
      else {
        int a = g.card[key];
        g.card[key] = g.card[g.pick];
        g.card[g.pick] = a;
        g.pick = -1;
        if (!g.card[0] && g.card[1] == 1 && g.card[2] == 2)
          result(true, key);
      }
    }
    break;
  case VAULT:
    if (down) {
      for (int j = 0; j < 4; j++)
        if ((down >> j & 1) && !(g.mask >> j & 1))
          g.card[j] = (g.card[j] + 1) % 5;
      g.mask = 0;
      for (int j = 0; j < 4; j++)
        if (g.card[j] == g.secret[j])
          g.mask |= 1 << j;
      if (g.mask == 15)
        result(true, key);
    }
    break;
  case SUM:
    if (down) {
      if (key == g.pick)
        g.pick = -1;
      else if (g.pick == -1)
        g.pick = key;
      else
        result(g.card[key] + g.card[g.pick] == g.target, key);
    }
    break;
  case PONG: {
    if (down)
      g.pad = 64 + key * 128;
    g.pad = low(456, high(56, g.pad + turn * 24));
    for (int j = 0; j < 12 && now - g.mark >= U(high(15, 32 - score)); j++) {
      g.mark += high(15, 32 - score);
      g.px += g.dx;
      g.py += g.dy;
      if (g.px <= 6 || g.px >= 506)
        g.dx = -g.dx;
      if (g.py <= 21)
        g.dy = 2;
      if (g.py >= 102) {
        if (abs(g.px - g.pad) > 60) {
          result(false, -1);
          break;
        }
        g.dy = -2;
        score = low(99, score + 1);
      }
    }
    break;
  }
  case SNAKE: {
    if (down && key != 3 - g.dx)
      g.dy = key;
    if (age < (g.tries ? high(195, 460 - score * 10) : 1400))
      break;
    g.tries = 1;
    g.mark = now;
    g.dx = g.dy;
    int a = g.trail[0], x = wrap(a % 16 + delta[g.dx], 16), y = wrap(a / 16 + delta[g.dx] / 16, 6),
        b = y * 16 + x;
    for (int j = 0; j < g.count - 1; j++)
      if (g.trail[j] == b) {
        result(false, -1);
        return;
      }
    if (b == g.food) {
      g.count++;
      score++;
      if (g.count == 96) {
        result(true, -1);
        return;
      }
    }
    for (int j = g.count - 1; j > 0; j--)
      g.trail[j] = g.trail[j - 1];
    g.trail[0] = b;
    if (b == g.food)
      snack();
    break;
  }
  case MAZE: {
    int move = down ? key : first(held);
    if (move >= 0 && (down || age >= 220)) {
      g.mark = now;
      if (!(g.walls[g.pos] & (1 << move)))
        g.pos += delta[move];
      if (g.pos == 95)
        result(true, key);
    }
    break;
  }
  case STACK: {
    int n = g.count, w = g.hi[n - 1] - g.lo[n - 1], span = 512 - w;
    int v = (int64_t(age) * (170 + n * 27) / 1000) % (span * 2);
    g.pos = span - abs(v - span);
    if (down) {
      g.lo[n] = high(g.pos, g.lo[n - 1]);
      g.hi[n] = low(g.pos + w, g.hi[n - 1]);
      if (g.lo[n] >= g.hi[n]) {
        result(false, key);
        break;
      }
      if (n == 11) {
        result(true, key);
        break;
      }
      score = low(99, score + 1);
      g.count++;
      g.mark = now;
      g.pos = 0;
    }
    break;
  }
  case CUPS: {
    if (dt < 1250)
      break;
    if (!g.step) {
      g.step = 1;
      g.mark = now;
      g.pick = low(g.pos, 2);
    } else if (g.step <= 3 + low(score, 5) && age >= g.period) {
      if (g.pos == g.pick)
        g.pos++;
      else if (g.pos == g.pick + 1)
        g.pos--;
      g.step++;
      g.mark = now;
      g.pick = random() % 3;
    } else if (g.step > 3 + low(score, 5) && down)
      result(key == g.pos, key);
    break;
  }
  case PAIRS: {
    if (g.tries) {
      if (age < 800)
        break;
      g.tries = 0;
      g.pick = -1;
    }
    if (turn % 2)
      g.bank ^= 1;
    if (!down)
      break;
    int a = key + 4 * g.bank;
    if ((g.mask >> a & 1) || a == g.pick)
      break;
    if (g.pick < 0)
      g.pick = a;
    else if (g.card[a] == g.card[g.pick]) {
      g.mask |= 1 << a | 1 << g.pick;
      g.pick = -1;
      if (g.mask == 255)
        result(true, key);
    } else {
      g.tries = a + 1;
      g.mark = now;
    }
    break;
  }
  case RACE:
    if (down && key == g.target) {
      g.target = 3 - g.target;
      g.pos += 20;
    }
    if (g.pos >= 480 || dt >= high(3800, 8000 - score * 280))
      result(g.pos >= 480, key);
    break;
  case TUG:
    if (down & 3)
      g.pos -= 16;
    if (down & 12)
      g.pos += 16;
    if (g.pos <= 48 || g.pos >= 464) {
      g.target = g.pos <= 48 ? 0 : 3;
      result(true, key);
    }
    break;
  default:
    break;
  }
}
} // namespace quartet
