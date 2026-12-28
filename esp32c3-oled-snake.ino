#include <Wire.h>
#include <SPI.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>
#include "bitmaps.h"

#define USE_HW_SPI
// #define USE_I2C

const int kScreenWidth = 128, kScreenHeight = 64;
const int kGameWidth = 64, kGameHeight = 32;
const int kMaxLength = 464, kStartLength = 6;

// ESP32-C3 SPI pins
const int OLED_SCK   = 4;
const int OLED_MOSI  = 6;
const int OLED_DC    = 5;
const int OLED_CS    = 7;
const int OLED_RESET = 10;

// ESP32-C3 I2C pins (agar USE_I2C use karein)
const int I2C_SDA = 8;
const int I2C_SCL = 9;

#ifdef USE_HW_SPI
  Adafruit_SSD1306 lcd(
    kScreenWidth,
    kScreenHeight,
    &SPI,
    OLED_DC,
    OLED_RESET,
    OLED_CS
  );
#endif

#ifdef USE_I2C
  Adafruit_SSD1306 lcd(kScreenWidth, kScreenHeight, &Wire, OLED_RESET);
#endif

Preferences prefs;

class PushButton {
  uint8_t last_state = HIGH;
  bool is_down = false;
  uint8_t pin;

public:
  explicit PushButton(uint8_t pin) : pin(pin) {}

  void begin() {
    pinMode(pin, INPUT_PULLUP);
    last_state = digitalRead(pin);
  }

  void update() {
    uint8_t state = digitalRead(pin);
    if (state != last_state && state == LOW) {
      is_down = true;
    }
    last_state = state;
  }

  bool get_state() {
    bool down = is_down;
    is_down = false;
    return down;
  }
};

PushButton up_button(0);
PushButton down_button(1);
PushButton left_button(2);
PushButton right_button(3);

struct Position {
  int8_t x, y;
  bool operator==(const Position& other) const {
    return x == other.x && y == other.y;
  }
  Position& operator+=(const Position& other) {
    x += other.x;
    y += other.y;
    return *this;
  }
};

void draw_square(Position pos, uint16_t color = SSD1306_WHITE) {
  lcd.fillRect(pos.x * 2, pos.y * 2, 2, 2, color);
}

bool test_position(Position pos) {
  return lcd.getPixel(pos.x * 2, pos.y * 2);
}

const Position kDirPos[4] = {
  {0, -1}, {1, 0}, {0, 1}, {-1, 0}
};

struct Player {
  Position pos;
  uint8_t tail[kMaxLength];
  uint8_t direction;
  int size, moved;

  Player() { reset(); }

  void reset() {
    pos = {32, 16};
    direction = 1;
    size = kStartLength;
    memset(tail, 0, sizeof(tail));
    moved = 0;
  }

  void update() {
    for (int i = kMaxLength - 1; i > 0; --i) {
      tail[i] = (tail[i] << 2) | ((tail[i - 1] >> 6) & 3);
    }
    tail[0] = (tail[0] << 2) | ((direction + 2) % 4);
    pos += kDirPos[direction];
    if (moved < size) {
      moved++;
    }
  }

  void render() const {
    draw_square(pos, SSD1306_WHITE);
    if (moved < size) {
      return;
    }
    Position tailpos = pos;
    for (int i = 0; i < size; ++i) {
      tailpos += kDirPos[(tail[(i >> 2)] >> ((i & 3) * 2)) & 3];
    }
    draw_square(tailpos, SSD1306_BLACK);
  }
} player;

struct Item {
  Position pos;
  void spawn() {
    pos.x = random(1, 63);
    pos.y = random(1, 31);
  }
  void render() const {
    draw_square(pos, SSD1306_WHITE);
  }
} item;

void wait_for_input() {
  do {
    right_button.update();
    left_button.update();
    delay(10);
  } while (!right_button.get_state() && !left_button.get_state());
}

void push_to_start() {
  lcd.setCursor(26, 57);
  lcd.print(F("Push to start"));
}

void flash_screen() {
  lcd.invertDisplay(true);
  delay(100);
  lcd.invertDisplay(false);
  delay(200);
}

void play_intro() {
  lcd.clearDisplay();
  lcd.drawBitmap(18, 0, kSplashScreen, 92, 56, SSD1306_WHITE);
  push_to_start();
  lcd.display();
  wait_for_input();
  flash_screen();
}

void play_gameover() {
  flash_screen();
  lcd.clearDisplay();
  lcd.drawBitmap(4, 0, kGameOver, 124, 38, SSD1306_WHITE);

  int score = player.size - kStartLength;
  lcd.setCursor(26, 34);
  lcd.print(F("Score: "));
  lcd.print(score);

  int hiscore = prefs.getInt("hiscore", 0);
  if (score > hiscore) {
    prefs.putInt("hiscore", score);
    hiscore = score;
    lcd.setCursor(4, 44);
    lcd.print(F("NEW"));
  }

  lcd.setCursor(26, 44);
  lcd.print(F("Hi-Score: "));
  lcd.print(hiscore);

  push_to_start();
  lcd.display();
  wait_for_input();
}

void reset_game() {
  lcd.clearDisplay();
  for (int x = 0; x < kGameWidth; ++x) {
    draw_square({(int8_t)x, 0});
    draw_square({(int8_t)x, 31});
  }
  for (int y = 0; y < kGameHeight; ++y) {
    draw_square({0, (int8_t)y});
    draw_square({63, (int8_t)y});
  }
  player.reset();
  item.spawn();
}

void update_game() {
  player.update();

  if (player.pos == item.pos) {
    player.size++;
    item.spawn();
  } else if (test_position(player.pos)) {
    play_gameover();
    reset_game();
  }
}

void input() {
  up_button.update();
  down_button.update();
  left_button.update();
  right_button.update();

  if (up_button.get_state() && player.direction != 2)
    player.direction = 0;
  if (right_button.get_state() && player.direction != 3)
    player.direction = 1;
  if (down_button.get_state() && player.direction != 0)
    player.direction = 2;
  if (left_button.get_state() && player.direction != 1)
    player.direction = 3;
}

void render() {
  player.render();
  item.render();
  lcd.display();
}

void setup() {
  Serial.begin(115200);

  up_button.begin();
  down_button.begin();
  left_button.begin();
  right_button.begin();

  prefs.begin("snake", false);

#ifdef USE_HW_SPI
  SPI.begin(OLED_SCK, -1, OLED_MOSI, OLED_CS);
  if (!lcd.begin(SSD1306_SWITCHCAPVCC)) {
    Serial.println(F("SSD1306 SPI init failed"));
    while (true) delay(100);
  }
#endif

#ifdef USE_I2C
  Wire.begin(I2C_SDA, I2C_SCL);
  if (!lcd.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 I2C init failed"));
    while (true) delay(100);
  }
#endif

  randomSeed(esp_random());
  lcd.setTextColor(SSD1306_WHITE);

  play_intro();
  reset_game();
}

void loop() {
  input();
  update_game();
  render();
  delay(100);
}