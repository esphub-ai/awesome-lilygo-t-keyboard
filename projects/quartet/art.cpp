#include "world.h"
namespace quartet {
void World::render(Canvas &q, int i) const {
  memset(q.data, 0, sizeof q.data);
  if (mode == MENU) {
    drawMenu(q, i);
    return;
  }
  if (mode > ECHO) {
    drawGame(q, i);
    return;
  }
  const float t = (now % 600000) * .001f, phase = t * (2.2f + i * .37f) + i * 2.3f;
  const bool game = mode != HOME, hit = lit() == i;
  bool rest = !game && now - interaction > 420000;
  bool heldDown = (held >> i) & 1;
  bool sad = wrong[i] && now - wrong[i] < 440;
  bool pet = heldDown || (touched[i] && now - touched[i] < 680);
  bool party = celebrate && now - celebrate < 820;
  bool wink = pet && !heldDown && now - touched[i] < 300;
  bool catchStar = !game && owner == i && now - pass > 410 && now - pass < 920;
  bool joy = party || pet || catchStar;
  Pixel c = palette[i];
  if (game && !hit && !pet && !party)
    c = mix(c, ink, 15);
  if (sad)
    c = red;
  float u = clamp((now - pass) * .0023f, 0, 1);
  float position = prev + (owner - prev) * (u * u * (3 - 2 * u));
  float y = 69 + 3 * sinf(phase) + bounce[i].x + (rest ? 8 : 0) - (hit ? 2 : 0) -
            (party ? 10 * fabsf(sinf(9 * t + i)) : 0);
  float x = 64 + 2.6f * cosf(.7f * phase) + .36f * gaze[i].x;
  float squish = bounce[i].x * .61f + 1.6f * sinf(phase + .4f);
  float a = 40 + squish - (game ? 4 : 0), b = 37 - squish - (game ? 7 : 0);
  if (!game && !rest && scene) {
    backdrop(q, i, pet);
    switch (scene) {
    case DISCO:
      y -= fabsf(sinf(t * 6 + i)) * 13;
      x += 6 * cosf(t * 6);
      break;
    case SKATE:
      x += 10 * sinf(phase);
      y -= 8;
      break;
    case REEF:
    case SPACE:
    case BALLOON:
    case DREAM:
      y += 7 * cosf(phase);
      break;
    case TRAIN:
      y += 2 * sinf(15 * t);
      break;
    case SUSHI:
    case CAFE:
    case CAMP:
      y -= 6;
      break;
    }
  }
  // The idle cast perform a different travelling gag every few seconds.
  if (!game && !rest && !pet) {
    int f = wrap(int((now - sceneTime) % 9000) - i * 280, 9000);
    if (f < 820) {
      float wave = sinf(f * .00383121f);
      if (scene == TRAIN || scene == SKATE || scene == DISCO || scene == GARDEN || scene == STAR)
        y -= 14 * wave;
      else
        x += 8 * wave;
      joy = true;
    }
    if ((scene == DREAM || scene == CAMP) && f >= 3400 && f < 6500)
      rest = true;
  }
  if (!rest && (game || !scene)) {
    for (int k = 0; k < 6; k++) {
      float ph = t * 1.2f + k * 2.4f + i;
      int px = 64 + (k % 2 ? 1 : -1) * (49 + 5 * sinf(ph)), py = 25 + k * 15 + 6 * cosf(ph);
      if (k == i)
        q.star(px, py, 4, mix(white, c, 12));
      else
        q.bead(px, py, 1.6f + .7f * cosf(ph), mix(c, 0, 10));
    }
  }
  q.oval(64, 113, 25 + squish, 2.4f, mix(c, 0, 23));
  if (i == 0) { // Tangerine, a wobbly sun
    for (int j = 0; j < 8; j++) {
      float angle = j * .785398f + .29f * sinf(t * 1.5f);
      q.bead(x + (a - 14) * cosf(angle), y + (b - 14) * sinf(angle),
             (game ? 16 : 19) + 2 * sinf(phase + j * 2), c);
    }
    q.oval(x, y, a - 2, b - 2, c);
  } else if (i == 1) { // Pip, a sprouted bean
    float tip = x + 5 * sinf(phase);
    q.stroke(x, y - b + 5, tip, y - b - 6, 2.4f, c);
    q.oval(tip - 7, y - b - 7, 9, 5, rgb(0xbafa70), c);
    q.oval(tip + 6, y - b - 10, 7, 6, rgb(0xecffa2), c);
    q.oval(x, y, a, b, mix(c, white, 9), c);
    q.oval(x - 21, y - 20, 5, 2.8f, white);
  } else if (i == 2) { // Miso, a cat with independently twitching ears
    for (int s : {-1, 1}) {
      float twitch = 5 * powf(.5f + .5f * sinf(phase + s), 8);
      for (int j = 0; j < 24; j++) {
        q.oval(x + s * (28 - j * .28f), y - b - 4 + j + twitch, 4 + j * .61f, 4, c);
        if (j > 5 && j < 17)
          q.oval(x + s * (28 - j * .28f), y - b - 6 + j + twitch, 1 + (j - 5) * .45f, 2,
                 rgb(0xffbdd9));
      }
    }
    q.oval(x, y + 2, a + 2, b - 3, c, rgb(0xa57dfa));
  } else { // Mochi, a floating jellyfish
    for (int j = -2; j <= 2; j++) {
      float px = x + j * 15;
      q.oval(px, y + b - 13 + 4 * sinf(phase + j * 1.4f), 10, 15, c);
    }
    q.oval(x, y - 3, a + 1, b + 1, mix(c, white, 10), c);
    q.oval(x - 16, y - 27, 6, 3, white);
    q.bead(x - 6, y - 30, 2, white);
  }
  float ex = x + gaze[i].x, ey = y - 3 + (rest ? 6 : 0) + (hit ? -5 : 0) + 1.8f * sinf(phase * .7f);
  float blink = clamp(fabsf(float(int((now + i * 759) % (2770 + i * 317)) - 850)) / 83, 0, 1);
  for (int s : {-1, 1}) {
    float px = ex + s * (i == 2 ? 14 : 12);
    q.oval(ex + s * 21, ey + 10, 6, 3, mix(c, rgb(0xff4159), joy ? 25 : 14));
    if (sad)
      q.stroke(px - s * 4, ey + 2, px + s * 4, ey - 3, 2.6f, ink);
    else if (rest)
      q.arc(px, ey, 5, 2, 2, ink);
    else if (heldDown && !game)
      q.heart(px, ey - 1, 7, rgb(0xb2084d));
    else if (joy && !(wink && s == 1))
      q.arc(px, ey + 1, 6, -4, 2.6f, ink);
    else if (hit)
      q.star(px, ey, 10, ink);
    else if (i == 2 && !joy)
      q.stroke(px - s * 4, ey + blink, px + s * 4, ey - blink, 2.8f, ink);
    else {
      q.oval(px, ey, 4.4f, 1.3f + blink * (i == 3 ? 7 : 5.5f), ink);
      if (blink > .8f)
        q.bead(px + 1, ey - 2, 1.4f, white);
    }
  }
  if (sad)
    q.arc(ex, ey + 12, 4, -2, 1.5f, ink);
  else if (rest || hit || catchStar)
    q.oval(ex, ey + 10, 3, 3 + 1.4f * cosf(phase), ink);
  else if (i == 2) {
    for (int s : {-1, 1})
      q.arc(ex + s * 3, ey + 7, 3, 2, 1.4f, ink);
  } else if (joy) {
    q.oval(ex, ey + 10, 6, 5, ink);
    q.oval(ex, ey + 12, 4, 2, rgb(0xff7783));
  } else
    q.arc(ex, ey + 7, 4, 2, 1.5f, ink);
  if (!game && now - interaction <= 420000 && scene)
    props(q, i, x, y, pet);
  if (rest) {
    for (int h = 0; h < 2; h++) {
      int xx = 85 + h * 11, yy = 28 + 4 * cosf(phase) - h * 10;
      q.stroke(xx, yy, xx + 6, yy, 1, c);
      q.stroke(xx + 6, yy, xx, yy + 6, 1, c);
      q.stroke(xx, yy + 6, xx + 6, yy + 6, 1, c);
    }
  } else if (!game) {
    int sx = 64 + (position - i) * 128 + 12 * sinf(t * 2),
        sy = 17 - 6 * sinf(u * 3.14159f) + 3 * cosf(t * 3);
    if (pet)
      q.heart(64, 15, 9, red);
    else if (abs(sx - 64) < 80) {
      q.star(sx, sy, 11, gold);
      q.star(sx, sy, 6, white);
    }
  } else {
    if (hit) {
      q.star(64, 15, 13, gold);
      q.star(64, 15, 7, white);
      for (int j = 0; j < 4; j++) {
        q.line(10, 5 + j, 117, gold);
        for (int k = 10; k < 118; k++) {
          q.dot(5 + j, k, gold);
          q.dot(122 - j, k, gold);
        }
      }
    } else if (mode == CATCH)
      q.number(score, 10, white);
    else if (showing) {
      q.oval(64, 14, 13, 7, white);
      q.bead(64, 14, 5, ink);
      q.bead(65, 13, 1.7f, white);
    } else {
      for (int j = 0; j <= 9; j++)
        q.line(60, 6 + j, 60 + low(j, 9 - j) * 2, 0x67fa);
    }
    if (mode == CATCH) {
      int end = 16 + 96 * (1 - clamp(float(now - start) / window(), 0, 1));
      for (int j = 116; j < 120; j++) {
        q.line(16, j, 112, ink);
        q.line(16, j, end, end < 43 ? red : gold);
      }
    } else {
      for (int j = 0; j < length; j++)
        q.bead(64 + (2 * j - length + 1) * 3, 117, 2.2f,
               j < index ? white
               : showing ? gold
                         : 0x630c);
    }
  }
  if (party) {
    float f = (now - celebrate) / 820.f;
    for (int k = 0; k < 13; k++) {
      float angle = 6.2832f * k / 13 + i;
      q.star(64 + (36 + 39 * f) * cosf(angle), 64 + (36 + 39 * f) * sinf(angle) + 30 * f * f, 4,
             palette[k % 4]);
    }
  }
}
} // namespace quartet
