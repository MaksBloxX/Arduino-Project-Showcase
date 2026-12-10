// ==================================================
// DESKTOP PET BOT - MaksDev Studio Edition
// Hardware: Arduino Uno + OLED 0.96" + Touch + Buzzer + Red LED
// OLED: A4/A5 | Touch: D2 | Red LED: D6 | Buzzer: D8
// ==================================================

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

#define TOUCH_PIN  2
#define LED_PIN    6   // PWM pin (220 ohm resistor সহ)
#define BUZZER_PIN 8

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- Icons (PROGMEM) ---
const unsigned char bmp_heart[] PROGMEM = {
  0x00, 0x00, 0x0c, 0x60, 0x1e, 0xf0, 0x3f, 0xf8, 0x7f, 0xfc, 0x7f, 0xfc,
  0x7f, 0xfc, 0x3f, 0xf8, 0x1f, 0xf0, 0x0f, 0xe0, 0x07, 0xc0, 0x03, 0x80,
  0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
const unsigned char bmp_zzz[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18,
  0x00, 0x30, 0x00, 0x7e, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00,
  0x30, 0x00, 0x7c, 0x00, 0x00, 0x00, 0x00, 0x00
};
const unsigned char bmp_anger[] PROGMEM = {
  0x00, 0x00, 0x11, 0x10, 0x2a, 0x90, 0x44, 0x40, 0x80, 0x20, 0x80, 0x20,
  0x44, 0x40, 0x2a, 0x90, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// --- Moods ---
#define MOOD_NORMAL     0
#define MOOD_HAPPY      1
#define MOOD_SURPRISED  2
#define MOOD_ANGRY      3
#define MOOD_SAD        4
#define MOOD_EXCITED    5
#define MOOD_LOVE       6
#define MOOD_SLEEPY     7

int currentMood = MOOD_NORMAL;

// --- Real Pet & Timer Variables ---
int petCount = 0;
unsigned long lastPetTime = 0;
unsigned long lastActivityTime = 0;

const unsigned long PET_RESET_MS     = 4500;
const unsigned long CALM_DOWN_MS     = 10000;
const unsigned long SAD_TIMEOUT_MS   = 20000;
const unsigned long SLEEP_TIMEOUT_MS = 35000;

// --- Touch Variables ---
bool lastPinState = false;
unsigned long pressStartTime = 0;
bool isScanTriggered = false;
const unsigned long SCAN_START_MS = 450; // ০.৪৫ সেকেন্ড ধরে রাখলেই স্ক্যান শুরু হবে

// --- Eye Physics ---
struct Eye {
  float x, y, w, h;
  float targetX, targetY, targetW, targetH;
  float pupilX, pupilY;
  float targetPupilX, targetPupilY;
  float velX, velY, velW, velH;
  float pVelX, pVelY;
  bool blinking;
  unsigned long lastBlink;
  unsigned long nextBlinkTime;

  void init(float _x, float _y, float _w, float _h) {
    x = targetX = _x;
    y = targetY = _y;
    w = targetW = _w;
    h = targetH = _h;
    pupilX = targetPupilX = 0;
    pupilY = targetPupilY = 0;
    velX = velY = velW = velH = pVelX = pVelY = 0;
    blinking = false;
    nextBlinkTime = millis() + random(1000, 4000);
  }

  void update() {
    const float k = 0.14, d = 0.60, pk = 0.10, pd = 0.50;
    velX = (velX + (targetX - x) * k) * d;
    velY = (velY + (targetY - y) * k) * d;
    velW = (velW + (targetW - w) * k) * d;
    velH = (velH + (targetH - h) * k) * d;
    x += velX; y += velY; w += velW; h += velH;

    pVelX = (pVelX + (targetPupilX - pupilX) * pk) * pd;
    pVelY = (pVelY + (targetPupilY - pupilY) * pk) * pd;
    pupilX += pVelX; pupilY += pVelY;
  }
};

Eye leftEye, rightEye;
unsigned long lastSaccade = 0;
unsigned long saccadeInterval = 2500;
float breathVal = 0;

// ==================================================
// LOUD SOUND EFFECTS (Passive Buzzer)
// ==================================================
void beep(int freq, int dur, int pauseAfter = 25) {
  tone(BUZZER_PIN, freq, dur);
  delay(dur + pauseAfter);
  noTone(BUZZER_PIN);
}

void playBootSound() {
  beep(1568, 90); beep(2093, 90); beep(2637, 130); beep(3136, 180);
}

void playMoodSound(int mood) {
  switch (mood) {
    case MOOD_HAPPY:
      beep(2100, 80); beep(2700, 80); beep(3300, 120);
      break;
    case MOOD_LOVE:
      beep(2093, 90); beep(2637, 90); beep(3136, 110); beep(3520, 200);
      break;
    case MOOD_ANGRY:
      beep(1100, 120); beep(950, 120); beep(800, 180);
      break;
    case MOOD_SURPRISED:
      beep(1600, 60); beep(3400, 150);
      break;
    case MOOD_SAD:
      beep(2000, 120); beep(1600, 150); beep(1300, 200);
      break;
    case MOOD_EXCITED:
      beep(2200, 65); beep(2800, 65); beep(3400, 130);
      break;
    case MOOD_SLEEPY:
      beep(1600, 140); beep(1200, 220);
      break;
  }
}

// ==================================================
// REAL HOLD-TO-SCAN MOOD SCANNER
// ==================================================
void runHoldScanner() {
  int scanY = 16;
  int scanDir = 3;

  // আঙুল ধরে রাখলে ০% থেকে ১০০% পর্যন্ত স্ক্যান হবে
  for (int pct = 0; pct <= 100; pct += 4) {
    // মাঝপথে আঙুল সরিয়ে নিলে স্ক্যান ক্যান্সেল হবে
    if (digitalRead(TOUCH_PIN) == LOW) {
      noTone(BUZZER_PIN);
      digitalWrite(LED_PIN, LOW);

      display.clearDisplay();
      display.drawRect(0, 0, 128, 64, SSD1306_WHITE);
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(20, 20);
      display.print(F("SCAN CANCELLED!"));
      display.setCursor(24, 36);
      display.print(F("Keep Holding..."));
      display.display();

      beep(1200, 100);
      beep(900, 150);
      delay(600);
      lastActivityTime = millis();
      return;
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // উপরে টাইটেল ও পার্সেন্টেজ
    display.setCursor(8, 2);
    display.print(F("SCANNING..."));
    display.setCursor(92, 2);
    display.print(pct);
    display.print(F("%"));

    // ফিঙ্গারপ্রিন্ট আইকন বক্স
    display.drawRoundRect(44, 14, 40, 36, 7, SSD1306_WHITE);
    display.drawRoundRect(50, 19, 28, 26, 5, SSD1306_WHITE);
    display.drawRoundRect(56, 24, 16, 16, 3, SSD1306_WHITE);
    display.drawLine(64, 28, 64, 36, SSD1306_WHITE);

    // স্ক্যানিং লেজার বার (উপর-নিচ মুভ করবে)
    display.fillRect(40, scanY, 48, 3, SSD1306_WHITE);
    scanY += scanDir;
    if (scanY >= 46 || scanY <= 15) scanDir = -scanDir;

    // নিচে প্রোগ্রেস বার
    display.drawRect(14, 55, 100, 6, SSD1306_WHITE);
    display.fillRect(14, 55, pct, 6, SSD1306_WHITE);
    display.display();

    // LED পালস + স্ক্যানিং সাউন্ড (ধীরে ধীরে পিচ বাড়বে)
    analogWrite(LED_PIN, map(pct, 0, 100, 30, 255));
    tone(BUZZER_PIN, 1600 + (pct * 18), 35);
    delay(60);
  }
  noTone(BUZZER_PIN);

  // স্ক্যান কমপ্লিট রেজাল্ট
  int res = random(0, 6);
  display.clearDisplay();
  display.drawRect(0, 0, 128, 64, SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(22, 8);
  display.print(F("SCAN COMPLETE!"));
  display.drawLine(8, 20, 120, 20, SSD1306_WHITE);

  display.setTextSize(2);
  switch (res) {
    case 0:
      display.setCursor(16, 28); display.print(F("HAPPY :)"));
      display.setTextSize(1); display.setCursor(24, 50); display.print(F("Mood: 98% Good"));
      currentMood = MOOD_HAPPY;
      break;
    case 1:
      display.setCursor(18, 28); display.print(F("LOVELY!"));
      display.setTextSize(1); display.setCursor(24, 50); display.print(F("Heart: Full <3"));
      currentMood = MOOD_LOVE;
      break;
    case 2:
      display.setCursor(10, 28); display.print(F("GENIUS!!"));
      display.setTextSize(1); display.setCursor(20, 50); display.print(F("Brain: 100% Max"));
      currentMood = MOOD_EXCITED;
      break;
    case 3:
      display.setCursor(10, 28); display.print(F("STRESSED"));
      display.setTextSize(1); display.setCursor(24, 50); display.print(F("Take a break!"));
      currentMood = MOOD_ANGRY;
      break;
    case 4:
      display.setCursor(16, 28); display.print(F("SLEEPY.."));
      display.setTextSize(1); display.setCursor(18, 50); display.print(F("Need Coffee/Nap"));
      currentMood = MOOD_SLEEPY;
      break;
    case 5:
      display.setCursor(14, 28); display.print(F("SHOCKED!"));
      display.setTextSize(1); display.setCursor(20, 50); display.print(F("Energy: Over 9k"));
      currentMood = MOOD_SURPRISED;
      break;
  }
  display.display();

  digitalWrite(LED_PIN, HIGH);
  playMoodSound(currentMood);
  delay(2500);
  digitalWrite(LED_PIN, LOW);

  lastActivityTime = millis();
  petCount = 0;
}

// ==================================================
// RED LED FEEDBACK
// ==================================================
void updateLed() {
  unsigned long now = millis();
  switch (currentMood) {
    case MOOD_ANGRY:
      digitalWrite(LED_PIN, (now / 110) % 2);
      break;
    case MOOD_LOVE: {
      int b = (int)((sin(now / 240.0) + 1.0) * 127.0);
      analogWrite(LED_PIN, b);
      break;
    }
    case MOOD_EXCITED:
    case MOOD_SURPRISED:
      digitalWrite(LED_PIN, HIGH);
      break;
    case MOOD_HAPPY:
      analogWrite(LED_PIN, 90);
      break;
    default:
      digitalWrite(LED_PIN, LOW);
      break;
  }
}

// ==================================================
// TOUCH HANDLER (Real Pet + Hold-to-Scan)
// ==================================================
void handleTouch() {
  bool currentPinState = digitalRead(TOUCH_PIN);
  unsigned long now = millis();

  if (currentPinState && !lastPinState) {
    pressStartTime = now;
    isScanTriggered = false;
  }
  else if (currentPinState && lastPinState) {
    // ০.৪৫ সেকেন্ড ধরে রাখলেই হোল্ড-টু-স্ক্যান শুরু হবে
    if ((now - pressStartTime >= SCAN_START_MS) && !isScanTriggered) {
      isScanTriggered = true;
      runHoldScanner();
    }
  }
  else if (!currentPinState && lastPinState) {
    // শর্ট টাচ (আদর করা / বিরক্ত করা)
    if (!isScanTriggered && (now - pressStartTime < SCAN_START_MS)) {
      if (now - lastPetTime > PET_RESET_MS) {
        petCount = 0;
      }
      petCount++;
      lastPetTime = now;
      lastActivityTime = now;
      lastSaccade = 0;

      if (currentMood == MOOD_SLEEPY) {
        currentMood = MOOD_SURPRISED;
        petCount = 0;
      } else if (petCount == 1 || petCount == 2) {
        currentMood = MOOD_HAPPY;
      } else if (petCount == 3) {
        currentMood = MOOD_LOVE;
      } else {
        currentMood = MOOD_ANGRY;
      }

      digitalWrite(LED_PIN, HIGH);
      playMoodSound(currentMood);
    }
  }
  lastPinState = currentPinState;
}

// ==================================================
// EYE DRAWING & PHYSICS
// ==================================================
void drawEyelidMask(float x, float y, float w, float h, int mood, bool isLeft) {
  int ix = (int)x, iy = (int)y, iw = (int)w, ih = (int)h;

  if (mood == MOOD_ANGRY) {
    if (isLeft) for (int i = 0; i < 16; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
    else        for (int i = 0; i < 16; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
  }
  else if (mood == MOOD_SAD) {
    if (isLeft) for (int i = 0; i < 16; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
    else        for (int i = 0; i < 16; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
  }
  else if (mood == MOOD_HAPPY || mood == MOOD_LOVE || mood == MOOD_EXCITED) {
    display.fillRect(ix, iy + ih - 12, iw, 14, SSD1306_BLACK);
    display.fillCircle(ix + iw / 2, iy + ih + 6, (int)(iw / 1.3), SSD1306_BLACK);
  }
  else if (mood == MOOD_SLEEPY) {
    display.fillRect(ix, iy, iw, ih / 2 + 2, SSD1306_BLACK);
  }
}

void drawUltraProEye(Eye& e, bool isLeft) {
  int ix = (int)e.x, iy = (int)e.y, iw = (int)e.w, ih = (int)e.h;
  int r = (iw < 20) ? 3 : 8;
  display.fillRoundRect(ix, iy, iw, ih, r, SSD1306_WHITE);

  int cx = ix + iw / 2, cy = iy + ih / 2;
  int pw = (int)(iw / 2.2), ph = (int)(ih / 2.2);
  int px = cx + (int)e.pupilX - (pw / 2);
  int py = cy + (int)e.pupilY - (ph / 2);

  if (px < ix) px = ix;
  if (px + pw > ix + iw) px = ix + iw - pw;
  if (py < iy) py = iy;
  if (py + ph > iy + ih) py = iy + ih - ph;

  display.fillRoundRect(px, py, pw, ph, r / 2, SSD1306_BLACK);
  if (iw > 15 && ih > 15) display.fillCircle(px + pw - 4, py + 4, 2, SSD1306_WHITE);

  drawEyelidMask(e.x, e.y, e.w, e.h, currentMood, isLeft);
}

void updatePhysicsAndMood() {
  unsigned long now = millis();
  breathVal = sin(now / 800.0) * 1.5;

  if (now > leftEye.nextBlinkTime) {
    leftEye.blinking = true;
    leftEye.lastBlink = now;
    rightEye.blinking = true;
    leftEye.nextBlinkTime = now + random(2000, 6000);
  }
  if (leftEye.blinking) {
    leftEye.targetH = 2; rightEye.targetH = 2;
    if (now - leftEye.lastBlink > 120) {
      leftEye.blinking = false; rightEye.blinking = false;
    }
  }

  if (!leftEye.blinking && (now - lastSaccade > saccadeInterval)) {
    lastSaccade = now;
    saccadeInterval = (currentMood == MOOD_SLEEPY) ? random(2500, 5000) : random(500, 2600);

    float lx = 0, ly = 0;
    if (currentMood == MOOD_SLEEPY) {
      lx = 0; ly = 3;
    } else {
      int dir = random(0, 10);
      if (dir == 4)      { lx = -6; ly = -4; }
      else if (dir == 5) { lx =  6; ly = -4; }
      else if (dir == 6) { lx = -6; ly =  4; }
      else if (dir == 7) { lx =  6; ly =  4; }
      else if (dir == 8) { lx =  8; ly =  0; }
      else if (dir == 9) { lx = -8; ly =  0; }
    }

    leftEye.targetPupilX = rightEye.targetPupilX = lx;
    leftEye.targetPupilY = rightEye.targetPupilY = ly;
    leftEye.targetX = 18 + (lx * 0.3); leftEye.targetY = 14 + (ly * 0.3);
    rightEye.targetX = 74 + (lx * 0.3); rightEye.targetY = 14 + (ly * 0.3);
  }

  if (!leftEye.blinking) {
    float baseW = 36, baseH = 36 + breathVal;
    switch (currentMood) {
      case MOOD_NORMAL:
        leftEye.targetW = rightEye.targetW = baseW;
        leftEye.targetH = rightEye.targetH = baseH;
        break;
      case MOOD_HAPPY:
      case MOOD_LOVE:
        leftEye.targetW = rightEye.targetW = 40;
        leftEye.targetH = rightEye.targetH = 32;
        break;
      case MOOD_EXCITED:
        leftEye.targetW = rightEye.targetW = 42;
        leftEye.targetH = rightEye.targetH = 40;
        break;
      case MOOD_SURPRISED:
        leftEye.targetW = rightEye.targetW = 30;
        leftEye.targetH = rightEye.targetH = 45;
        break;
      case MOOD_SLEEPY:
        leftEye.targetW = rightEye.targetW = 38;
        leftEye.targetH = rightEye.targetH = 28;
        break;
      case MOOD_ANGRY:
        leftEye.targetW = rightEye.targetW = 34;
        leftEye.targetH = rightEye.targetH = 32;
        break;
      case MOOD_SAD:
        leftEye.targetW = rightEye.targetW = 34;
        leftEye.targetH = rightEye.targetH = 40;
        break;
    }
  }

  leftEye.update();
  rightEye.update();
}

void drawEmoPage() {
  updatePhysicsAndMood();

  if (currentMood == MOOD_LOVE)       display.drawBitmap(56, 0, bmp_heart, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_SLEEPY) display.drawBitmap(110, 0, bmp_zzz, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_ANGRY)  display.drawBitmap(56, 0, bmp_anger, 16, 16, SSD1306_WHITE);

  drawUltraProEye(leftEye, true);
  drawUltraProEye(rightEye, false);
}

// ==================================================
// BOOT ANIMATION - MaksDev Studio
// ==================================================
void playBootAnimation() {
  for (int r = 0; r < 80; r += 6) {
    display.clearDisplay();
    display.fillCircle(64, 32, r, SSD1306_WHITE);
    display.display();
  }
  for (int r = 0; r < 80; r += 6) {
    display.clearDisplay();
    display.fillCircle(64, 32, 80, SSD1306_WHITE);
    display.fillCircle(64, 32, r, SSD1306_BLACK);
    display.display();
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // MaksDev (বড় ফন্টে)
  display.setTextSize(2);
  display.setCursor(22, 8);
  display.print(F("MaksDev"));

  // S T U D I O
  display.setTextSize(1);
  display.setCursor(31, 28);
  display.print(F("S T U D I O"));

  display.drawLine(18, 41, 110, 41, SSD1306_WHITE);

  // Desktop Pet Bot
  display.setCursor(19, 48);
  display.print(F("Desktop Pet Bot"));
  display.display();

  digitalWrite(LED_PIN, HIGH);
  playBootSound();
  delay(1200);
  digitalWrite(LED_PIN, LOW);
}

// ==================================================
// SETUP & LOOP
// ==================================================
void setup() {
  pinMode(TOUCH_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  Wire.begin();
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    while (true) {
      digitalWrite(LED_PIN, !digitalRead(LED_PIN));
      delay(200);
    }
  }

  randomSeed(analogRead(A0));
  leftEye.init(18, 14, 36, 36);
  rightEye.init(74, 14, 36, 36);

  playBootAnimation();
  lastActivityTime = millis();
}

void loop() {
  handleTouch();
  updateLed();

  unsigned long idle = millis() - lastActivityTime;

  if (idle > SLEEP_TIMEOUT_MS && currentMood != MOOD_SLEEPY) {
    currentMood = MOOD_SLEEPY;
    playMoodSound(MOOD_SLEEPY);
  } else if (idle > SAD_TIMEOUT_MS && idle <= SLEEP_TIMEOUT_MS && currentMood != MOOD_SAD) {
    currentMood = MOOD_SAD;
    playMoodSound(MOOD_SAD);
  } else if (idle > CALM_DOWN_MS && idle <= SAD_TIMEOUT_MS && currentMood != MOOD_NORMAL) {
    currentMood = MOOD_NORMAL;
  }

  display.clearDisplay();
  drawEmoPage();
  display.display();
}
