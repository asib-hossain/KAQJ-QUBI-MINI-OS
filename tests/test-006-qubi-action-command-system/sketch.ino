#include <math.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_W 128
#define SCREEN_H 64
#define OLED_SDA 4
#define OLED_SCL 5

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

const int EYE_W = 36;
const int EYE_H = 36;
const int RADIUS = 8;
const int GAP = 14;
const int EYE_Y = 0;

const bool CYCLOPS = false;
const bool PUPIL = false;
const int PUPIL_R = 6;

const unsigned long BLINK_MS = 3200;

const bool LOOK_AROUND = true;
const int LOOK_X = 12;
const int LOOK_Y = 4;

const float BOB = 1.0f;
const float SPEED = 1.0f;

const int TOUCH_PIN = -1;

// Emotions
enum {
  NEUTRAL,
  HAPPY,
  ANGRY,
  SAD,
  SURPRISED,
  SUSPICIOUS,
  SLEEPY,
  LOVE,
  CONFUSED
};

// Actions
enum {
  ACTION_NONE,
  ACTION_SLEEP,
  ACTION_DANCE
};

int actionMode = ACTION_NONE;
bool lookLocked = false;
int lookDirection = 0;

const int8_t MOODS[9][9] = {
  {100,100,0,0,0,0,100,100,0},
  {100,100,0,0,0,45,100,100,0},
  {100,95,0,50,0,0,100,100,0},
  {100,90,0,0,45,0,100,100,0},
  {112,120,0,0,0,0,100,100,0},
  {100,100,40,0,0,20,100,100,0},
  {100,100,62,0,0,0,100,100,0},
  {100,100,0,0,0,0,100,100,100},
  {100,100,0,30,0,0,75,112,0}
};

const uint8_t SEQ_MOOD[] = {
  NEUTRAL, HAPPY, ANGRY, SAD,
  SURPRISED, SUSPICIOUS, SLEEPY,
  LOVE, CONFUSED
};

const uint16_t SEQ_MS[] = {
  3000,3000,3000,3000,3000,
  3000,3000,3000,3000
};

const uint8_t SEQ_N =
  sizeof(SEQ_MOOD) / sizeof(SEQ_MOOD[0]);

float cur[9];

float gx = 0, gy = 0;
float tgx = 0, tgy = 0;

uint8_t seqI = 0;
int8_t overrideMood = -1;

bool autoMode = true;
bool blinking = false;

unsigned long seqStart = 0;
unsigned long nextBlink = 0;
unsigned long blinkStart = 0;
unsigned long nextLook = 0;
unsigned long lastTick = 0;
unsigned long reactUntil = 0;

static inline int I(float v) {
  return (int)floorf(v + 0.5f);
}

void fRect(int x, int y, int w, int h, uint8_t c) {
  if (x < 0) {
    w += x;
    x = 0;
  }
  if (y < 0) {
    h += y;
    y = 0;
  }
  if (x + w > SCREEN_W) w = SCREEN_W - x;
  if (y + h > SCREEN_H) h = SCREEN_H - y;
  if (w <= 0 || h <= 0) return;

  display.fillRect(
    x, y, w, h,
    c ? SSD1306_WHITE : SSD1306_BLACK
  );
}

void fRRect(int x, int y, int w, int h, int r, uint8_t c) {
  if (x < 0) {
    w += x;
    x = 0;
  }
  if (y < 0) {
    h += y;
    y = 0;
  }
  if (w <= 0 || h <= 0) return;

  int m = ((w < h ? w : h) - 2) / 2;
  if (r > m) r = m;

  if (r < 1) {
    fRect(x, y, w, h, c);
    return;
  }

  display.fillRoundRect(
    x, y, w, h, r,
    c ? SSD1306_WHITE : SSD1306_BLACK
  );
}

void fCircle(int x, int y, int r, uint8_t c) {
  if (x < 0 || y < 0 || r < 1) return;

  display.fillCircle(
    x, y, r,
    c ? SSD1306_WHITE : SSD1306_BLACK
  );
}

void fTri(
  int x0, int y0,
  int x1, int y1,
  int x2, int y2,
  uint8_t c
) {
  display.fillTriangle(
    x0, y0, x1, y1, x2, y2,
    c ? SSD1306_WHITE : SSD1306_BLACK
  );
}

void drawHeart(int cx, int cy, int s) {
  int R = s / 4;
  if (R < 2) R = 2;

  fCircle(cx - R, cy - R / 2, R, 1);
  fCircle(cx + R, cy - R / 2, R, 1);

  fTri(
    cx - 2 * R, cy - R / 2,
    cx + 2 * R, cy - R / 2,
    cx, cy + R * 3 / 2,
    1
  );
}

void drawEyes(float bf, float bob) {
  int n = CYCLOPS ? 1 : 2;

  for (int e = 0; e < n; e++) {

    float sc = CYCLOPS
      ? 1.0f
      : (e == 0 ? cur[6] : cur[7]) / 100.0f;

    float w = EYE_W * cur[0] / 100.0f;

    float h =
      EYE_H * cur[1] / 100.0f * sc * bf;

    float off = CYCLOPS
      ? 0.0f
      : (GAP / 2.0f + EYE_W / 2.0f);

    float cx =
      SCREEN_W / 2.0f +
      (e == 0 ? -off : off) + gx;

    float cy =
      SCREEN_H / 2.0f +
      EYE_Y + gy + bob;

    int wi = I(w);
    int hi = I(h);
    if (hi < 1) hi = 1;

    int x = I(cx - w / 2.0f);
    int y = I(cy - h / 2.0f);

    if (cur[8] > 50) {
      drawHeart(I(cx), I(cy), wi);
      continue;
    }

    fRRect(x, y, wi, hi, RADIUS, 1);

    if (PUPIL) {
      fCircle(
        I(cx + gx * 0.6f),
        I(cy + gy * 0.6f),
        PUPIL_R, 0
      );
    }

    if (cur[3] > 1) {
      int ih = I(hi * cur[3] / 100.0f);

      if (e == 0)
        fTri(x - 1, y - 1, x + wi, y - 1,
             x + wi, y - 1 + ih, 0);
      else
        fTri(x + wi, y - 1, x - 1, y - 1,
             x - 1, y - 1 + ih, 0);
    }

    if (cur[4] > 1) {
      int oh = I(hi * cur[4] / 100.0f);

      if (e == 0)
        fTri(x + wi, y - 1, x - 1, y - 1,
             x - 1, y - 1 + oh, 0);
      else
        fTri(x - 1, y - 1, x + wi, y - 1,
             x + wi, y - 1 + oh, 0);
    }

    int th = I(hi * cur[2] / 100.0f);
    if (th > 0)
      fRect(x - 1, y - 1, wi + 2, th + 1, 0);

    int bh = I(hi * cur[5] / 100.0f);

    if (bh > 0) {
      int bw = wi + 4;
      int bhh = hi + bh;

      fRRect(
        x - 2,
        y + hi - bh,
        bw, bhh,
        (bw < bhh ? bw : bhh) / 2,
        0
      );
    }
  }
}

// Emotion selection
void setEmotion(int mood) {
  actionMode = ACTION_NONE;
  lookLocked = false;
  lookDirection = 0;

  overrideMood = mood;
  autoMode = false;

  tgx = 0;
  tgy = 0;
}

// Serial command system
void handleSerialCommand() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toLowerCase();

  // Emotion commands
  if (cmd == "neutral") setEmotion(NEUTRAL);
  else if (cmd == "happy") setEmotion(HAPPY);
  else if (cmd == "angry") setEmotion(ANGRY);
  else if (cmd == "sad") setEmotion(SAD);
  else if (cmd == "surprised") setEmotion(SURPRISED);
  else if (cmd == "suspicious") setEmotion(SUSPICIOUS);
  else if (cmd == "sleepy") setEmotion(SLEEPY);
  else if (cmd == "love") setEmotion(LOVE);
  else if (cmd == "confused") setEmotion(CONFUSED);

  // Action: sleep
  else if (cmd == "sleep") {
    actionMode = ACTION_SLEEP;
    autoMode = false;
    overrideMood = SLEEPY;
    lookLocked = false;
    tgx = 0;
    tgy = 0;
  }

  // Action: wake
  else if (cmd == "wake") {
    actionMode = ACTION_NONE;
    lookLocked = false;
    lookDirection = 0;
    overrideMood = NEUTRAL;
    autoMode = false;
    tgx = 0;
    tgy = 0;
  }

  // Action: dance
  else if (cmd == "dance") {
    actionMode = ACTION_DANCE;
    autoMode = false;
    overrideMood = HAPPY;
    lookLocked = false;
  }

  // Action: look left
  else if (cmd == "look_left") {
    actionMode = ACTION_NONE;
    lookLocked = true;
    lookDirection = -1;
    tgx = -LOOK_X;
    tgy = 0;
  }

  // Action: look right
  else if (cmd == "look_right") {
    actionMode = ACTION_NONE;
    lookLocked = true;
    lookDirection = 1;
    tgx = LOOK_X;
    tgy = 0;
  }

  // Action: blink once
  else if (cmd == "blink") {
    blinking = true;
    blinkStart = millis();
    nextBlink = millis() + BLINK_MS;
  }

  // Return to automatic mode
  else if (cmd == "auto") {
    actionMode = ACTION_NONE;
    lookLocked = false;
    lookDirection = 0;

    overrideMood = -1;
    autoMode = true;

    seqI = 0;
    seqStart = millis();

    tgx = 0;
    tgy = 0;
  }

  else {
    Serial.println("Unknown command!");
    printHelp();
    return;
  }

  Serial.print("Command executed: ");
  Serial.println(cmd);
}

void printHelp() {
  Serial.println("Emotion: neutral, happy, angry, sad");
  Serial.println("surprised, suspicious, sleepy, love, confused");
  Serial.println("Actions: dance, sleep, wake");
  Serial.println("look_left, look_right, blink, auto");
}

uint8_t currentMood(unsigned long now) {
  if (now < reactUntil) return HAPPY;

  if (actionMode == ACTION_SLEEP) return SLEEPY;
  if (actionMode == ACTION_DANCE) return HAPPY;

  if (!autoMode && overrideMood >= 0)
    return overrideMood;

  if (
    SEQ_N > 1 &&
    now - seqStart >=
    (unsigned long)(SEQ_MS[seqI] / SPEED)
  ) {
    seqI = (seqI + 1) % SEQ_N;
    seqStart = now;
  }

  return SEQ_MOOD[seqI];
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(30);

  Wire.begin(OLED_SDA, OLED_SCL);

  if (TOUCH_PIN >= 0)
    pinMode(TOUCH_PIN, INPUT);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED initialization failed!");
    while (true) delay(100);
  }

  randomSeed(micros());

  for (int i = 0; i < 9; i++)
    cur[i] = MOODS[SEQ_MOOD[0]][i];

  unsigned long now = millis();

  seqStart = now;
  nextBlink = now + 1000;
  nextLook = now + 800;

  Serial.println();
  Serial.println("KAQJ QUBI Test 006 Ready!");
  printHelp();
}

void loop() {
  handleSerialCommand();

  unsigned long now = millis();

  if (
    TOUCH_PIN >= 0 &&
    digitalRead(TOUCH_PIN) == HIGH
  ) {
    reactUntil = now + 2000;
  }

  if (now - lastTick < 33) return;
  lastTick = now;

  uint8_t m = currentMood(now);

  float k = 0.22f * SPEED;
  if (k > 1) k = 1;

  for (int i = 0; i < 9; i++)
    cur[i] += (MOODS[m][i] - cur[i]) * k;

  // Direction and movement
  if (actionMode == ACTION_DANCE) {
    tgx = sinf(now * 0.009f) * 12.0f;
    tgy = sinf(now * 0.018f) * 5.0f;
  }
  else if (actionMode == ACTION_SLEEP) {
    tgx = 0;
    tgy = 3;
  }
  else if (lookLocked) {
    tgx = lookDirection * LOOK_X;
    tgy = 0;
  }
  else if (LOOK_AROUND && now >= nextLook) {
    if (random(0, 10) < 3) {
      tgx = 0;
      tgy = 0;
    }
    else {
      tgx = random(-LOOK_X, LOOK_X + 1);
      tgy = random(-LOOK_Y, LOOK_Y + 1);
    }

    nextLook =
      now + (unsigned long)(random(1200, 3500) / SPEED);
  }

  gx += (tgx - gx) * k;
  gy += (tgy - gy) * k;

  // Automatic and manual blinking
  float bf = 1;

  if (actionMode == ACTION_SLEEP) {
    blinking = false;
    bf = 0.35f;
  }
  else if (BLINK_MS > 0) {
    if (!blinking && now >= nextBlink) {
      blinking = true;
      blinkStart = now;
    }

    if (blinking) {
      float ph =
        (now - blinkStart) / (150.0f / SPEED);

      if (ph >= 1) {
        blinking = false;

        nextBlink =
          now + (unsigned long)(
            random(BLINK_MS * 6 / 10,
                   BLINK_MS * 14 / 10) / SPEED
          );
      }
      else {
        bf = 1 - 0.9f * sinf(PI * ph);
      }
    }
  }

  // Body movement
  float bob = BOB * sinf(now * 0.0025f * SPEED);

  if (actionMode == ACTION_DANCE)
    bob += 3.0f * sinf(now * 0.018f);

  if (actionMode == ACTION_SLEEP)
    bob = 1.5f * sinf(now * 0.0015f);

  display.clearDisplay();
  drawEyes(bf, bob);
  display.display();
}
