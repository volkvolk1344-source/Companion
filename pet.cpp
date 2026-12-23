#include <Arduino.h>
#include <TFT_eSPI.h>
#include "pet.h"
#include "config.h"

extern TFT_eSPI tft;

#define SPRITE_ROWS 30
#define SPRITE_COLS 32

static const char* wolf_idle[] = {
  ".......OO..............OO.......",
  "......OGGO............OGGO......",
  ".....OGPGO............OGPGO.....",
  "....OGGPPGO..........OGPPGGO....",
  "...OGGPPGOOOOOOOOOOOOOGGPPGGO...",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGWWWWWKKWWWWWWWWWKKWWWWGGO..",
  "..OGGWWWWKKKWWWWWWWWKKKWWWWGGO..",
  "..OGGWWWWKKKWWWWWWWWKKKWWWWGGO..",
  "..OGGPPPWWWWWWWKKWWWWWWWPPPGGO..",
  "..OGGPPPWWWWWWKWWKWWWWWWPPPGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "...OOOOOOOOOOOOOOOOOOOOOOOOOO...",
  "......OGGGGGGGGGGGGGGGGO......",
  "......OGGGGGGGGGGGGGGGGGG.OOO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOGGO..",
  "......OGGWWWWWWWWWWWWGGOOGGO..",
  "......OGGWWWWWWWWWWWWGGO.OOO..",
  "......OGGWWWWWWWWWWWWGGO......",
  "......OWWWWKWWWWWWWWKWWWWO......",
  "......OWWWWKWWWWWWWWKWWWWO......",
  "......OOOOOOOOOOOOOOOOOOOO......",
  "........DDDDDDDDDDDDDDDD........"
};

static const char* wolf_blink[] = {
  ".......OO..............OO.......",
  "......OGGO............OGGO......",
  ".....OGPGO............OGPGO.....",
  "....OGGPPGO..........OGPPGGO....",
  "...OGGPPGOOOOOOOOOOOOOGGPPGGO...",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGWWWWKKKWWWWWWWWKKKWWWWGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGPPPWWWWWWWKKWWWWWWWPPPGGO..",
  "..OGGPPPWWWWWWKWWKWWWWWWPPPGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "...OOOOOOOOOOOOOOOOOOOOOOOOOO...",
  "......OGGGGGGGGGGGGGGGGO......",
  "......OGGGGGGGGGGGGGGGGGG.OOO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOGGO..",
  "......OGGWWWWWWWWWWWWGGOOGGO..",
  "......OGGWWWWWWWWWWWWGGO.OOO..",
  "......OGGWWWWWWWWWWWWGGO......",
  "......OWWWWKWWWWWWWWKWWWWO......",
  "......OWWWWKWWWWWWWWKWWWWO......",
  "......OOOOOOOOOOOOOOOOOOOO......",
  "........DDDDDDDDDDDDDDDD........"
};

static const char* wolf_happy[] = {
  ".......OO..............OO.......",
  "......OGGO............OGGO......",
  ".....OGPGO............OGPGO.....",
  "....OGGPPGO..........OGPPGGO....",
  "...OGGPPGOOOOOOOOOOOOOGGPPGGO...",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGWWWWWKWWWWWWWWWWKWWWWWGGO..",
  "..OGGWWWWKWKWWWWWWWWKWKWWWWGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGPPPWWWWWWWKKWWWWWWWPPPGGO..",
  "..OGGPPPWWWWWWKWWKWWWWWWPPPGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "...OOOOOOOOOOOOOOOOOOOOOOOOOO...",
  "......OGGGGGGGGGGGGGGGGO......",
  "......OGGGGGGGGGGGGGGGGGG.OOO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOGGO..",
  "......OGGWWWWWWWWWWWWGGOOGGO..",
  "......OGGWWWWWWWWWWWWGGO.OOO..",
  "......OGGWWWWWWWWWWWWGGO......",
  "......OWWWWKWWWWWWWWKWWWWO......",
  "......OWWWWKWWWWWWWWKWWWWO......",
  "......OOOOOOOOOOOOOOOOOOOO......",
  "........DDDDDDDDDDDDDDDD........"
};

static const char* wolf_alert[] = {
  ".......OO..............OO.......",
  "......OGGO............OGGO......",
  ".....OGPGO............OGPGO.....",
  "....OGGPPGO..........OGPPGGO....",
  "...OGGPPGOOOOOOOOOOOOOGGPPGGO...",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGWWWWWKKWWWWWWWWWKKWWWWGGO..",
  "..OGGWWWWKKKWWWWWWWWKKKWWWWGGO..",
  "..OGGWWWWKKKWWWWWWWWKKKWWWWGGO..",
  "..OGGPPPWWWWWWWKKWWWWWWWPPPGGO..",
  "..OGGPPPWWWWWWKWWKWWWWWWPPPGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "...OOOOOOOOOOOOOOOOOOOOOOOOOO...",
  "......OGGGGGGGGGGGGGGGGO......",
  "......OGGGGGGGGGGGGGGGGGG.OOO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOGGO..",
  "......OGGWWWWWWWWWWWWGGOOGGO..",
  "......OGGWWWWWWWWWWWWGGO.OOO..",
  "......OGGWWWWWWWWWWWWGGO......",
  "......OWWWWKWWWWWWWWKWWWWO......",
  "......OWWWWKWWWWWWWWKWWWWO......",
  "......OOOOOOOOOOOOOOOOOOOO......",
  "........DDDDDDDDDDDDDDDD........"
};

// СОН: глаза НЕ исчезают — всегда закрытые полоски (как моргание)
static const char* wolf_sleep[] = {
  ".......OO..............OO.......",
  "......OGGO............OGGO......",
  ".....OGPGO............OGPGO.....",
  "....OGGPPGO..........OGPPGGO....",
  "...OGGPPGOOOOOOOOOOOOOGGPPGGO...",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGWWWWKKKWWWWWWWWKKKWWWWGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "..OGGPPPWWWWWWWKKWWWWWWWPPPGGO..",
  "..OGGPPPWWWWWWKWWKWWWWWWPPPGGO..",
  "..OGGWWWWWWWWWWWWWWWWWWWWWWGGO..",
  "...OOOOOOOOOOOOOOOOOOOOOOOOOO...",
  "......OGGGGGGGGGGGGGGGGO......",
  "......OGGGGGGGGGGGGGGGGGG.OOO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOWWO..",
  "......OGGWWWWWWWWWWWWGGOOGGO..",
  "......OGGWWWWWWWWWWWWGGOOGGO..",
  "......OGGWWWWWWWWWWWWGGO.OOO..",
  "......OGGWWWWWWWWWWWWGGO......",
  "......OWWWWKWWWWWWWWKWWWWO......",
  "......OWWWWKWWWWWWWWKWWWWO......",
  "......OOOOOOOOOOOOOOOOOOOO......",
  "........DDDDDDDDDDDDDDDD........"
};

#define COL_OUTLINE 0x3A09
#define COL_FUR_G   0x8D16
#define COL_FUR_W   0xFFFF
#define COL_PINK    0xED37
#define COL_EYE     0x2126
#define COL_SHADE   0x6BD1

static int px, py, pscale;
static int currentState = -1;
static uint32_t happyUntil = 0;
static uint32_t blinkUntil = 0;
static uint32_t nextBlink = 0;
static uint32_t alertUntil = 0;
static int alertBounce = 0;
static uint32_t lastInteraction = 0;
static int reactionType = -1;
static uint32_t reactionUntil = 0;

TFT_eSprite sprite = TFT_eSprite(&tft);

static void drawSpriteToBuffer(const char* const* spr, int offsetX, int offsetY) {
  sprite.fillSprite(COLOR_BG);
  for (int r = 0; r < SPRITE_ROWS; r++) {
    const char* line = spr[r];
    for (int c = 0; line[c] != '\0'; c++) {
      uint16_t color;
      switch (line[c]) {
        case 'O': color = COL_OUTLINE; break;
        case 'G': color = COL_FUR_G;   break;
        case 'W': color = COL_FUR_W;   break;
        case 'P': color = COL_PINK;    break;
        case 'K': color = COL_EYE;     break;
        case 'D': color = COL_SHADE;   break;
        default:  continue;
      }
      int drawR = r + (offsetY / pscale);
      int drawC = c + (offsetX / pscale);
      if (drawR >= 0 && drawR < SPRITE_ROWS && drawC >= 0 && drawC < SPRITE_COLS) {
        sprite.fillRect(drawC * pscale, drawR * pscale, pscale, pscale, color);
      }
    }
  }
}

static const char* const* currentSprite() {
  if (currentState == PET_BLINK) return wolf_blink;
  if (currentState == PET_HAPPY) return wolf_happy;
  if (currentState == PET_ALERT) return wolf_alert;
  if (currentState == PET_SLEEP) return wolf_sleep;
  return wolf_idle;
}

void pet_init(int x, int y, int scale) {
  px = x; py = y; pscale = scale;
  currentState = -1;
  nextBlink = millis() + 2500;
  lastInteraction = millis();
  sprite.createSprite(SPRITE_COLS * pscale, SPRITE_ROWS * pscale);
  pet_drawNow();
}

void pet_setHappy(uint32_t ms) { happyUntil = millis() + ms; lastInteraction = millis(); }
void pet_setAlert(uint32_t ms) { alertUntil = millis() + ms; alertBounce = 0; lastInteraction = millis(); }
void pet_tapReaction() { lastInteraction = millis(); reactionType = random(0, 10); reactionUntil = millis() + 1500; }

void pet_loop() {
  uint32_t now = millis();
  int st = PET_IDLE;
  int offsetX = 0, offsetY = 0;

  if (now < alertUntil) {
    st = PET_ALERT;
    alertBounce = (alertBounce + 1) % 20;
    offsetY = (alertBounce < 10) ? -4 : 0;
  } else if (now < happyUntil) {
    st = PET_HAPPY;
  } else if (now < reactionUntil) {
    st = PET_HAPPY;
    switch (reactionType % 10) {
      case 0: offsetY = (now % 300 < 150) ? -6 : 0; break;
      case 1: offsetX = (now % 400 < 200) ? -4 : 4; break;
      case 2: offsetY = -3; break;
      case 3: offsetX = (now % 200 < 100) ? -2 : 2; break;
      case 4: offsetY = (now % 500 < 250) ? -5 : 0; break;
      case 5: offsetX = 0; offsetY = 0; break;
      case 6: offsetY = (now % 350 < 175) ? -4 : 0; break;
      case 7: offsetX = (now % 250 < 125) ? -3 : 3; break;
      case 8: offsetY = -2; offsetX = (now % 300 < 150) ? -2 : 2; break;
      case 9: offsetY = (now % 400 < 200) ? -7 : 0; break;
    }
  } else if (now - lastInteraction > 30000) {
    // СОН проверяется ДО моргания: в сне моргание не включается,
    // глаза всегда закрытые полоски (wolf_sleep), ничего не мигает
    st = PET_SLEEP;
    offsetY = (now % 4000 < 2000) ? -2 : 0;
  } else if (now < blinkUntil) {
    st = PET_BLINK;
  } else if (now > nextBlink) {
    blinkUntil = now + 150;
    nextBlink = now + 2500 + random(0, 2500);
    st = PET_BLINK;
  }

  if (st != currentState) {
    currentState = st;
    pet_drawNow();
  } else if (offsetX != 0 || offsetY != 0) {
    drawSpriteToBuffer(currentSprite(), offsetX, offsetY);
    sprite.pushSprite(px, py);
  }
}

void pet_drawNow() {
  int offsetY = 0;
  if (currentState == PET_ALERT) offsetY = (alertBounce < 10) ? -4 : 0;
  if (currentState == PET_SLEEP) offsetY = -2;
  drawSpriteToBuffer(currentSprite(), 0, offsetY);
  sprite.pushSprite(px, py);
}

void pet_drawSmall(int x, int y, int scale, uint16_t bg) {
  static TFT_eSprite* ss = nullptr;
  static int ssScale = -1;
  if (ss == nullptr) ss = new TFT_eSprite(&tft);
  if (ssScale != scale) {
    if (ssScale > 0) ss->deleteSprite();
    if (!ss->createSprite(SPRITE_COLS * scale, SPRITE_ROWS * scale)) return;
    ssScale = scale;
  }
  ss->fillSprite(bg);
  const char* const* spr = currentSprite();
  for (int r = 0; r < SPRITE_ROWS; r++) {
    const char* line = spr[r];
    for (int c = 0; line[c] != '\0'; c++) {
      uint16_t color;
      switch (line[c]) {
        case 'O': color = COL_OUTLINE; break;
        case 'G': color = COL_FUR_G;   break;
        case 'W': color = COL_FUR_W;   break;
        case 'P': color = COL_PINK;    break;
        case 'K': color = COL_EYE;     break;
        case 'D': color = COL_SHADE;   break;
        default:  continue;
      }
      ss->fillRect(c * scale, r * scale, scale, scale, color);
    }
  }
  ss->pushSprite(x, y);
}