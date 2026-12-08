/*
  Keychain Tamagotchi
  Board : XIAO ESP32-S3 Plus (or C3)
  Parts : SSD1306 OLED, DHT11, MPU6050 (GY-521), 2 buttons

  Controls
    Button 1 : open menu / next item
    Button 2 : select item (when dead: new egg)
    Shake    : play with the pet (wakes it up if sleeping)
  Menu: Eat, Play, Wash, Zzz (sleep/wake), Info
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <Preferences.h>

// ---------- Pins (from schematic) ----------
#define PIN_DHT   D1
#define PIN_BTN1  D2
#define PIN_BTN2  D3
#define PIN_SDA   D4
#define PIN_SCL   D5

// ---------- Display ----------
#define SCREEN_W 128
#define SCREEN_H 64
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

// ---------- Sensors ----------
DHT dht(PIN_DHT, DHT11);
uint8_t mpuAddr = 0;
bool motionOk = false;
float temperature = NAN, humidity = NAN;
unsigned long lastDhtRead = 0;

// ---------- Timing / tuning ----------
const unsigned long TICK_MS         = 30000;   // game tick (30 s)
const unsigned long SAVE_MS         = 120000;  // autosave
const unsigned long DISPLAY_OFF_MS  = 30000;   // screen sleep after inactivity
const unsigned long MENU_TIMEOUT_MS = 6000;
const float SHAKE_THRESHOLD_G       = 0.8;     // change in |accel| to count as shake
const float TEMP_HOT = 32.0, TEMP_COLD = 15.0;

// ---------- Pet state ----------
struct Pet {
  uint8_t food;      // 0..100 (higher = fuller)
  uint8_t fun;       // 0..100
  uint8_t energy;    // 0..100
  uint8_t health;    // 0..100
  uint8_t poop;      // 0..3
  uint32_t ageTicks; // 1 tick = 30 s
  bool sleeping;
  bool alive;
} pet;

Preferences prefs;

// ---------- UI state ----------
enum Screen { SCR_MAIN, SCR_MENU, SCR_INFO };
Screen screen = SCR_MAIN;
const char* menuItems[] = {"Eat", "Play", "Wash", "Zzz", "Info"};
const uint8_t MENU_N = 5;
uint8_t menuIdx = 0;
unsigned long menuLastTouch = 0;

String msg = "";
unsigned long msgUntil = 0;

unsigned long lastTick = 0, lastSave = 0, lastActivity = 0, lastShake = 0;
bool displayOn = true;

// ---------- Buttons ----------
struct Btn {
  uint8_t pin;
  bool stable = HIGH, last = HIGH;
  unsigned long changed = 0;
  bool pressed = false;   // true for one loop on press
};
Btn b1{PIN_BTN1}, b2{PIN_BTN2};

void updateBtn(Btn &b) {
  b.pressed = false;
  bool r = digitalRead(b.pin);
  if (r != b.last) { b.changed = millis(); b.last = r; }
  if (millis() - b.changed > 30 && r != b.stable) {
    b.stable = r;
    if (r == LOW) b.pressed = true;
  }
}

// ---------- Helpers ----------
uint8_t clampAdd(uint8_t v, int d) {
  int n = (int)v + d;
  if (n < 0) n = 0;
  if (n > 100) n = 100;
  return (uint8_t)n;
}

void showMsg(const String &m, unsigned long ms = 2000) {
  msg = m;
  msgUntil = millis() + ms;
}

void savePet() {
  prefs.putBytes("pet", &pet, sizeof(pet));
  lastSave = millis();
}

void newPet() {
  pet = {80, 80, 80, 100, 0, 0, false, true};
  savePet();
}

void loadPet() {
  if (prefs.getBytesLength("pet") == sizeof(pet)) {
    prefs.getBytes("pet", &pet, sizeof(pet));
  } else {
    newPet();
  }
}

// ---------- Motion sensor (MPU6050) ----------
bool i2cPing(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

void initMotion() {
  if (i2cPing(0x68)) mpuAddr = 0x68;
  else if (i2cPing(0x69)) mpuAddr = 0x69;
  else { motionOk = false; return; }
  Wire.beginTransmission(mpuAddr);
  Wire.write(0x6B);  // PWR_MGMT_1
  Wire.write(0x00);  // wake up
  motionOk = (Wire.endTransmission() == 0);
}

bool readAccel(float &ax, float &ay, float &az) {
  if (!motionOk) return false;
  Wire.beginTransmission(mpuAddr);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(mpuAddr, (uint8_t)6) != 6) return false;
  int16_t x = (Wire.read() << 8) | Wire.read();
  int16_t y = (Wire.read() << 8) | Wire.read();
  int16_t z = (Wire.read() << 8) | Wire.read();
  ax = x / 16384.0; ay = y / 16384.0; az = z / 16384.0;
  return true;
}

float lastMag = 1.0;
bool detectShake() {
  float ax, ay, az;
  if (!readAccel(ax, ay, az)) return false;
  float mag = sqrt(ax * ax + ay * ay + az * az);
  bool shake = fabs(mag - lastMag) > SHAKE_THRESHOLD_G;
  lastMag = mag;
  return shake;
}

// ---------- Display power ----------
void setDisplay(bool on) {
  if (on == displayOn) return;
  displayOn = on;
  display.ssd1306_command(on ? SSD1306_DISPLAYON : SSD1306_DISPLAYOFF);
}

void wakeUI() {
  lastActivity = millis();
  setDisplay(true);
}

// ---------- Game logic ----------
bool tempBad() {
  return !isnan(temperature) && (temperature > TEMP_HOT || temperature < TEMP_COLD);
}

void gameTick() {
  if (!pet.alive) return;
  pet.ageTicks++;

  if (pet.sleeping) {
    pet.energy = clampAdd(pet.energy, +5);
    pet.food   = clampAdd(pet.food, -1);
    pet.fun    = clampAdd(pet.fun, -0);
    if (pet.energy >= 100) { pet.sleeping = false; showMsg("Good morning!"); }
  } else {
    pet.food   = clampAdd(pet.food, -2);
    pet.fun    = clampAdd(pet.fun, -2);
    pet.energy = clampAdd(pet.energy, -1);
    if (pet.poop < 3 && random(100) < 10) pet.poop++;
  }

  // Health
  int dh = 0;
  if (pet.food == 0)   dh -= 3;
  if (pet.energy == 0) dh -= 2;
  if (pet.poop >= 3)   dh -= 2;
  if (tempBad())       dh -= 2;
  if (dh == 0 && pet.food > 30 && pet.fun > 30 && pet.energy > 20) dh = +1;
  pet.health = clampAdd(pet.health, dh);

  if (pet.health == 0) {
    pet.alive = false;
    pet.sleeping = false;
    wakeUI();
  }
  savePet();
}

void doAction(uint8_t idx) {
  if (!pet.alive) return;
  switch (idx) {
    case 0: // Eat
      if (pet.sleeping) { showMsg("Shh, sleeping"); break; }
      if (pet.food > 90) { showMsg("Not hungry"); break; }
      pet.food = clampAdd(pet.food, 25);
      if (random(100) < 30 && pet.poop < 3) pet.poop++;
      showMsg("Yum!");
      break;
    case 1: // Play
      if (pet.sleeping) { showMsg("Shh, sleeping"); break; }
      if (pet.energy < 10) { showMsg("Too tired"); break; }
      pet.fun = clampAdd(pet.fun, 15);
      pet.energy = clampAdd(pet.energy, -6);
      showMsg("Shake me too!");
      break;
    case 2: // Wash
      if (pet.poop == 0) { showMsg("Already clean"); break; }
      pet.poop = 0;
      pet.health = clampAdd(pet.health, 3);
      showMsg("Squeaky clean!");
      break;
    case 3: // Sleep / wake
      pet.sleeping = !pet.sleeping;
      showMsg(pet.sleeping ? "Night night" : "Wake up!");
      break;
    case 4: // Info
      screen = SCR_INFO;
      return;
  }
  savePet();
}

// ---------- Drawing ----------
void drawBars() {
  const char labels[4] = {'F', 'P', 'E', 'H'};
  uint8_t vals[4] = {pet.food, pet.fun, pet.energy, pet.health};
  for (int i = 0; i < 4; i++) {
    int x = i * 32;
    display.setCursor(x, 0);
    display.print(labels[i]);
    display.drawRect(x + 7, 0, 22, 7, WHITE);
    display.fillRect(x + 8, 1, (vals[i] * 20) / 100, 5, WHITE);
  }
}

enum Mood { M_HAPPY, M_OK, M_SAD, M_SLEEP, M_DEAD };
Mood getMood() {
  if (!pet.alive) return M_DEAD;
  if (pet.sleeping) return M_SLEEP;
  if (pet.food < 25 || pet.fun < 25 || pet.energy < 15 || pet.health < 40 ||
      pet.poop >= 2 || tempBad()) return M_SAD;
  if (pet.food > 60 && pet.fun > 60) return M_HAPPY;
  return M_OK;
}

void drawPet() {
  Mood m = getMood();
  int bob = (m == M_SLEEP) ? (millis() / 1000 % 2) : (millis() / 500 % 2) * 2;
  if (m == M_DEAD) bob = 0;
  int cx = 64, cy = 31 + bob;

  // ears + body
  display.fillTriangle(cx - 16, cy - 8, cx - 8, cy - 16, cx - 4, cy - 14, WHITE);
  display.fillTriangle(cx + 16, cy - 8, cx + 8, cy - 16, cx + 4, cy - 14, WHITE);
  display.fillCircle(cx, cy, 18, WHITE);
  // feet
  display.fillCircle(cx - 8, cy + 18, 3, WHITE);
  display.fillCircle(cx + 8, cy + 18, 3, WHITE);

  // eyes (black on white)
  if (m == M_SLEEP) {
    display.drawLine(cx - 10, cy - 3, cx - 4, cy - 3, BLACK);
    display.drawLine(cx + 4,  cy - 3, cx + 10, cy - 3, BLACK);
    display.setTextColor(WHITE);
    display.setCursor(cx + 22, cy - 18 - (millis() / 700 % 3) * 2);
    display.print("z");
  } else if (m == M_DEAD) {
    for (int s = -1; s <= 1; s += 2) {
      int ex = cx + s * 7;
      display.drawLine(ex - 3, cy - 6, ex + 3, cy, BLACK);
      display.drawLine(ex - 3, cy, ex + 3, cy - 6, BLACK);
    }
  } else {
    bool blink = (millis() % 4000) < 150;
    if (blink) {
      display.drawLine(cx - 10, cy - 3, cx - 4, cy - 3, BLACK);
      display.drawLine(cx + 4,  cy - 3, cx + 10, cy - 3, BLACK);
    } else {
      display.fillCircle(cx - 7, cy - 3, 2, BLACK);
      display.fillCircle(cx + 7, cy - 3, 2, BLACK);
    }
  }

  // mouth
  if (m == M_HAPPY) {
    display.drawLine(cx - 6, cy + 5, cx - 3, cy + 9, BLACK);
    display.drawLine(cx - 3, cy + 9, cx + 3, cy + 9, BLACK);
    display.drawLine(cx + 3, cy + 9, cx + 6, cy + 5, BLACK);
  } else if (m == M_SAD || m == M_DEAD) {
    display.drawLine(cx - 6, cy + 9, cx - 3, cy + 5, BLACK);
    display.drawLine(cx - 3, cy + 5, cx + 3, cy + 5, BLACK);
    display.drawLine(cx + 3, cy + 5, cx + 6, cy + 9, BLACK);
  } else if (m == M_OK) {
    display.drawLine(cx - 4, cy + 7, cx + 4, cy + 7, BLACK);
  } else { // sleeping
    display.drawCircle(cx, cy + 7, 2, BLACK);
  }

  // poops
  for (int i = 0; i < pet.poop; i++) {
    int px = 95 + i * 10, py = 50;
    display.fillCircle(px, py, 3, WHITE);
    display.fillCircle(px, py - 4, 2, WHITE);
  }
}

void drawBottom() {
  display.setTextColor(WHITE);
  if (screen == SCR_MENU) {
    for (int i = 0; i < MENU_N; i++) {
      int x = i * 25;
      const char* t = menuItems[i];
      if (i == menuIdx) {
        display.fillRect(x, 55, 25, 9, WHITE);
        display.setTextColor(BLACK);
      } else {
        display.setTextColor(WHITE);
      }
      int w = strlen(t) * 6;
      display.setCursor(x + (25 - w) / 2 + 1, 56);
      display.print(t);
    }
    display.setTextColor(WHITE);
  } else {
    display.setCursor(0, 56);
    if (millis() < msgUntil) {
      display.print(msg);
    } else if (!pet.alive) {
      display.print("RIP  press B2: egg");
    } else if (!isnan(temperature)) {
      display.printf("%.0fC %.0f%%", temperature, humidity);
      if (temperature > TEMP_HOT) display.print(" Hot!");
      else if (temperature < TEMP_COLD) display.print(" Cold!");
    }
  }
}

void drawInfo() {
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println("== INFO ==");
  uint32_t mins = pet.ageTicks / 2;
  display.printf("Age: %luh %lum\n", (unsigned long)(mins / 60), (unsigned long)(mins % 60));
  if (!isnan(temperature)) display.printf("Temp: %.1f C\nHumid: %.0f %%\n", temperature, humidity);
  else display.println("Temp: --\nHumid: --");
  display.printf("Food %u Fun %u\n", pet.food, pet.fun);
  display.printf("Energy %u Hlth %u\n", pet.energy, pet.health);
  display.printf("Motion: %s", motionOk ? "OK" : "n/a");
}

void render() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  if (screen == SCR_INFO) {
    drawInfo();
  } else {
    drawBars();
    drawPet();
    drawBottom();
  }
  display.display();
}

// ---------- Setup / loop ----------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN1, INPUT_PULLUP);
  pinMode(PIN_BTN2, INPUT_PULLUP);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 not found");
    while (true) delay(1000);
  }
  display.clearDisplay();
  display.display();

  dht.begin();
  initMotion();
  Serial.println(motionOk ? "MPU6050 OK" : "MPU6050 not found");

  prefs.begin("tama", false);
  loadPet();
  randomSeed(esp_random());

  lastTick = lastSave = lastActivity = millis();
  showMsg("Hello!", 1500);
}

void loop() {
  unsigned long now = millis();

  updateBtn(b1);
  updateBtn(b2);

  // DHT every 5 s
  if (now - lastDhtRead > 5000) {
    lastDhtRead = now;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) { temperature = t; humidity = h; }
  }

  // Shake
  if (motionOk && now - lastShake > 2000 && detectShake()) {
    lastShake = now;
    bool wasOff = !displayOn;
    wakeUI();
    if (pet.alive) {
      if (pet.sleeping) {
        pet.sleeping = false;
        pet.fun = clampAdd(pet.fun, -5);
        showMsg("Grumpy! zzz...");
      } else if (pet.energy > 8) {
        pet.fun = clampAdd(pet.fun, 10);
        pet.energy = clampAdd(pet.energy, -3);
        showMsg("Wheee!");
      } else {
        showMsg("Too tired...");
      }
      savePet();
    }
    (void)wasOff;
  }

  // Buttons
  if (b1.pressed || b2.pressed) {
    bool wasOff = !displayOn;
    wakeUI();
    if (!wasOff) {   // first press only wakes the screen
      if (!pet.alive) {
        if (b2.pressed) { newPet(); showMsg("New egg!"); }
      } else if (screen == SCR_INFO) {
        screen = SCR_MAIN;
      } else if (b1.pressed) {
        if (screen == SCR_MAIN) { screen = SCR_MENU; menuIdx = 0; }
        else menuIdx = (menuIdx + 1) % MENU_N;
        menuLastTouch = now;
      } else if (b2.pressed && screen == SCR_MENU) {
        doAction(menuIdx);
        if (screen == SCR_MENU) screen = SCR_MAIN;
        menuLastTouch = now;
      }
    }
  }

  // Menu timeout
  if (screen == SCR_MENU && now - menuLastTouch > MENU_TIMEOUT_MS) screen = SCR_MAIN;

  // Game tick & save
  if (now - lastTick >= TICK_MS) { lastTick = now; gameTick(); }
  if (now - lastSave >= SAVE_MS) savePet();

  // Screen sleep
  if (displayOn && now - lastActivity > DISPLAY_OFF_MS) {
    screen = SCR_MAIN;
    setDisplay(false);
  }

  if (displayOn) render();
  delay(30);
}