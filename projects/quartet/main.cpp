#include "patches.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "eh_agent.h"
#include "esp_heap_caps.h"
#include "esp_random.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
using namespace quartet;
namespace {
constexpr gpio_num_t dc = GPIO_NUM_39, rst = GPIO_NUM_38, bl = GPIO_NUM_1;
constexpr gpio_num_t A = GPIO_NUM_4, B = GPIO_NUM_5;
i2c_master_dev_handle_t keyboard;
nvs_handle_t prefs;
U micros() { return esp_timer_get_time(); }
U millis() { return esp_timer_get_time() / 1000; }
void sleepMs(int ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

void initKeyboard() {
  i2c_master_bus_config_t cfg{};
  cfg.i2c_port = I2C_NUM_0;
  cfg.sda_io_num = GPIO_NUM_42;
  cfg.scl_io_num = GPIO_NUM_2;
  cfg.clk_source = I2C_CLK_SRC_DEFAULT;
  cfg.glitch_ignore_cnt = 7;
  cfg.flags.enable_internal_pullup = true;
  i2c_master_bus_handle_t bus;
  ESP_ERROR_CHECK(i2c_new_master_bus(&cfg, &bus));
  i2c_device_config_t stm{};
  stm.dev_addr_length = I2C_ADDR_BIT_LEN_7;
  stm.device_address = 1;
  stm.scl_speed_hz = 400000;
  ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &stm, &keyboard));
}

bool reg(uint8_t address, uint8_t value) {
  uint8_t data[] = {address, value};
  return i2c_master_transmit(keyboard, data, sizeof data, 20) == ESP_OK;
}
int readByte(uint8_t address) {
  // The STM32 expects a STOP after the register index.
  uint8_t value;
  if (i2c_master_transmit(keyboard, &address, 1, 20) != ESP_OK ||
      i2c_master_receive(keyboard, &value, 1, 20) != ESP_OK)
    return -1;
  return value;
}

void backlight(int duty) {
  ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty));
  ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

void initBacklight() {
  ledc_timer_config_t timer{};
  timer.speed_mode = LEDC_LOW_SPEED_MODE;
  timer.duty_resolution = LEDC_TIMER_8_BIT;
  timer.timer_num = LEDC_TIMER_0;
  timer.freq_hz = 12000;
  timer.clk_cfg = LEDC_AUTO_CLK;
  ESP_ERROR_CHECK(ledc_timer_config(&timer));
  ledc_channel_config_t channel{};
  channel.gpio_num = bl;
  channel.speed_mode = timer.speed_mode;
  channel.channel = LEDC_CHANNEL_0;
  channel.timer_sel = timer.timer_num;
  channel.duty = 45;
  ESP_ERROR_CHECK(ledc_channel_config(&channel));
}
spi_device_handle_t lcd;
World world;
Canvas canvas;
Pixel *history[4];
Updates patches;
bool repaint[4] = {true, true, true, true};

bool flip = false;
bool selectPanel(int mask, int ms) {
  for (int j = 0; j < 2; j++) {
    if (!reg(1, mask))
      return false;
    sleepMs(ms);
  }
  return true;
}
void leds(int hue, int strength) {
  reg(3, 2);
  reg(5, hue >> 8);
  reg(6, hue);
  reg(7, 84);
  reg(4, strength);
  reg(8, 128);
  reg(8, 63);
  reg(9, 255);
  reg(8, 64);
  reg(8, 64);
}
void spi(const void *buf, int count, int level) {
  gpio_set_level(dc, level);
  spi_transaction_t tr = {};
  tr.length = count * 8;
  if (count <= 4) {
    tr.flags = SPI_TRANS_USE_TXDATA;
    memcpy(tr.tx_data, buf, count);
  } else
    tr.tx_buffer = buf;
  ESP_ERROR_CHECK(spi_device_polling_transmit(lcd, &tr));
}
void cmd(uint8_t op, std::initializer_list<uint8_t> data = {}) {
  spi(&op, 1, 0);
  if (data.size())
    spi(data.begin(), data.size(), 1);
}
void initPanels() {
  spi_bus_config_t bus = {};
  bus.mosi_io_num = 40;
  bus.sclk_io_num = 41;
  bus.miso_io_num = bus.quadwp_io_num = bus.quadhd_io_num = -1;
  bus.max_transfer_sz = 32768;
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
  spi_device_interface_config_t dev = {};
  dev.clock_speed_hz = 20000000;
  dev.spics_io_num = -1;
  dev.queue_size = 1;
  ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev, &lcd));
  gpio_set_level(rst, 0);
  sleepMs(30);
  gpio_set_level(rst, 1);
  sleepMs(150);
  while (!selectPanel(31, 10)) {
    sleepMs(500);
  }
  cmd(1);
  sleepMs(150);
  // GC9107 register values from LovyanGFX Panel_GC9A01.hpp (see bundled license).
  cmd(0xfe);
  sleepMs(5);
  cmd(0xef);
  sleepMs(5);
  cmd(0xb0, {0xc0});
  cmd(0xb2, {0x2f});
  cmd(0xb3, {3});
  cmd(0xb6, {0x19});
  cmd(0xb7, {1});
  cmd(0xac, {0xcb});
  cmd(0xab, {0xe});
  cmd(0xb4, {4});
  cmd(0xa8, {0x19});
  cmd(0xb8, {8});
  cmd(0xe8, {0x24});
  cmd(0xe9, {0x48});
  cmd(0xea, {0x22});
  cmd(0xc6, {0x30});
  cmd(0xc7, {0x18});
  cmd(0xf0, {1, 43, 35, 60, 183, 18, 23, 96, 0, 6, 12, 23, 18, 31});
  cmd(0xf1, {5, 46, 45, 68, 214, 21, 23, 160, 2, 13, 13, 26, 24, 31});
  cmd(0x11);
  sleepMs(120);
  cmd(0x3a, {0x55});
  cmd(0x36, {8});
  cmd(0x20);
  cmd(0x29);
  sleepMs(30);
}
// A task tick is not aligned to the I2C write. Sleep for whole ticks
// and finish the final fraction against the microsecond clock.
void waitForPanel(U start, U guard) {
  for (;;) {
    U elapsed = micros() - start;
    if (elapsed >= guard)
      return;
    U left = guard - elapsed;
    if (left < 1100) {
      esp_rom_delay_us(left);
      return;
    }
    sleepMs(1);
  }
}
// Keep the board's original double CS latch and panel timings. Compose
// inside the first guard interval and pack changed tiles in the second.
void paint(int i, bool boot = false) {
  int panel = flip ? 3 - i : i;
  int mask = 16 >> panel;
  const U guard = boot ? 10000 : 3000;
  if (!reg(1, mask)) {
    repaint[panel] = true;
    return;
  }
  U start = micros();
  world.render(canvas, i);
  auto old = history[panel];
  if (!repaint[panel] && old && !memcmp(old, canvas.data, sizeof canvas.data))
    return;
  waitForPanel(start, guard);
  if (!reg(1, mask)) {
    repaint[panel] = true;
    return;
  }
  start = micros();
  patches.plan(canvas.data, old, repaint[panel], flip);
  waitForPanel(start, guard);
  Pixel *p = patches.buf;
  int lastL = -1, lastR = -1, lastT = -1, lastB = -1;
  for (int n = 0; n < patches.count; n++) {
    const auto &a = patches.band[n];
    if (lastL != a.left || lastR != a.right) {
      cmd(0x2a, {0, uint8_t(a.left), 0, uint8_t(a.right - 1)});
      lastL = a.left;
      lastR = a.right;
    }
    if (lastT != a.top || lastB != a.bottom) {
      cmd(0x2b, {0, uint8_t(32 + a.top), 0, uint8_t(31 + a.bottom)});
      lastT = a.top;
      lastB = a.bottom;
    }
    cmd(0x2c);
    spi(p, a.area() * 2, 1);
    p += a.area();
  }
  repaint[panel] = false;
}

portMUX_TYPE dialLock = portMUX_INITIALIZER_UNLOCKED;
int pendingSteps = 0;
uint8_t prior;
void rotate(void *) {
  static int partial = 0;
  uint8_t v = gpio_get_level(A) * 2 + gpio_get_level(B);
  if ((prior ^ v) == 3)
    partial = 0;
  else if (prior != v) {
    partial += ((prior >> 1) ^ (v & 1)) ? -1 : 1;
    if (v == 0 || v == 3) {
      if (abs(partial) >= 2) {
        portENTER_CRITICAL_ISR(&dialLock);
        pendingSteps += partial > 0 ? 1 : -1;
        portEXIT_CRITICAL_ISR(&dialLock);
      }
      partial = 0;
    }
  }
  prior = v;
}

void initInputs() {
  gpio_config_t in{};
  in.mode = GPIO_MODE_INPUT;
  in.pin_bit_mask = (1ULL << A) | (1ULL << B);
  in.pull_up_en = GPIO_PULLUP_ENABLE;
  in.intr_type = GPIO_INTR_ANYEDGE;
  ESP_ERROR_CHECK(gpio_config(&in));
  prior = gpio_get_level(A) * 2 + gpio_get_level(B);
  ESP_ERROR_CHECK(gpio_install_isr_service(0));
  ESP_ERROR_CHECK(gpio_isr_handler_add(A, rotate, nullptr));
  ESP_ERROR_CHECK(gpio_isr_handler_add(B, rotate, nullptr));
}

void frame() {
  static int prev = 0, edges = 0, hue = -1;
  static U accepted[5] = {};
  static U press = 0, chord = 0, lastRefresh = 0;
  static bool longPress = false, flipped = false, force = false;
  static bool click = false, home = false;
  U at = millis();
  portENTER_CRITICAL(&dialLock);
  int steps = pendingSteps;
  pendingSteps = 0;
  portEXIT_CRITICAL(&dialLock);
  world.tick(at, prev & 15, edges & 15, flip ? -steps : steps, click, home);
  edges = 0;
  click = home = false;
  static U savedAt = 0;
  if (world.dirty && (world.mode == MENU || world.mode == HOME || at - savedAt > 30000)) {
    savedAt = at;
    world.dirty = false;
    if (prefs && nvs_set_blob(prefs, "scores", world.best, sizeof world.best) == ESP_OK)
      nvs_commit(prefs);
  }
  int hues[] = {22, 160, 266, 343};
  bool asleep = at - world.interaction > 420000;
  int nextHue = asleep                                ? 0
                : world.miss && at - world.miss < 350 ? 360
                : world.mode == HOME                  ? hues[world.owner]
                : world.mode == MENU                  ? hues[world.page % 4]
                : world.mode == ECHO                  ? (world.showing ? 275 : 152)
                                                      : 45;
  if (nextHue != hue) {
    hue = nextHue;
    leds(hue, asleep ? 0 : 6);
    backlight(asleep ? 198 : 45);
  }
  if (force) {
    for (auto &v : repaint)
      v = true;
    force = false;
  }
  // Stagger refreshes to repair any missed pixels without a four-screen stall.
  static int refreshPanel = 0;
  if (at - lastRefresh >= 3000) {
    repaint[refreshPanel] = true;
    refreshPanel = (refreshPanel + 1) % 4;
    lastRefresh = at;
  }
  for (int i = 0; i < 4; i++) {
    paint(i);
    int raw = readByte(2);
    if (raw < 0 || raw > 31)
      continue;
    int keys = (raw & 1) << 4;
    for (int j = 0; j < 4; j++)
      if (raw & (16 >> j))
        keys |= 1 << (flip ? 3 - j : j);
    U ms = millis();
    for (int j = 0; j < 5; j++) {
      int bit = 1 << j;
      if ((keys ^ prev) & bit) {
        if (ms - accepted[j] < 25)
          keys ^= bit;
        else
          accepted[j] = ms;
      }
    }
    edges |= keys & ~prev;
    if ((keys & 16) && !(prev & 16)) {
      press = ms;
      longPress = false;
    }
    if ((keys & 16) && !longPress && ms - press >= 750) {
      home = true;
      longPress = true;
    }
    if (!(keys & 16) && (prev & 16) && !longPress)
      click = true;
    if (world.mode == HOME && (keys & 15) == 9) {
      if (!chord)
        chord = ms;
      if (!flipped && ms - chord >= 2300) {
        flip = !flip;
        if (prefs && nvs_set_u8(prefs, "flip", flip) == ESP_OK)
          nvs_commit(prefs);
        flipped = true;
        force = true;
        home = true;
      }
    } else {
      chord = 0;
      flipped = false;
    }
    prev = keys;
  }

  sleepMs(1);
}

} // namespace

extern "C" void app_main() {
  gpio_config_t out{};
  out.mode = GPIO_MODE_OUTPUT;
  out.pin_bit_mask = (1ULL << dc) | (1ULL << rst) | (1ULL << bl);
  ESP_ERROR_CHECK(gpio_config(&out));
  gpio_set_level(bl, 1);
  initKeyboard();
  // Reserve one DMA window before Wi-Fi starts. Keep the history in octal PSRAM.
  patches.buf = static_cast<Pixel *>(
      heap_caps_malloc(sizeof canvas.data, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  ESP_ERROR_CHECK(patches.buf ? ESP_OK : ESP_ERR_NO_MEM);
  for (auto &p : history)
    p = static_cast<Pixel *>(
        heap_caps_malloc(sizeof canvas.data, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  ESP_ERROR_CHECK(eh_agent_start());
  ESP_ERROR_CHECK(eh_manage_wifi());
  if (nvs_open("quartet", NVS_READWRITE, &prefs) == ESP_OK) {
    uint8_t orientation = 0;
    if (nvs_get_u8(prefs, "flip", &orientation) == ESP_OK)
      flip = orientation != 0;
    size_t bytes = sizeof world.best;
    if (nvs_get_blob(prefs, "scores", world.best, &bytes) != ESP_OK || bytes != sizeof world.best)
      memset(world.best, 0, sizeof world.best);
  }
  sleepMs(1100);
  initInputs();
  initPanels();
  ESP_ERROR_CHECK(spi_device_acquire_bus(lcd, portMAX_DELAY));
  world.seed = esp_random() | 1;
  world.now = millis();
  world.sceneStart(0, true);
  for (int i = 0; i < 4; i++)
    paint(i, true);
  initBacklight();
  for (;;)
    frame();
}
