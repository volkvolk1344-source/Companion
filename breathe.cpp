#include <Arduino.h>
#include <TFT_eSPI.h>
#include "breathe.h"
#include "config.h"
#include "ui.h"
#include "font.h"

extern TFT_eSPI tft;

#define PHASE_IN    0
#define PHASE_HOLD  1
#define PHASE_OUT   2
#define PHASE_IDLE  3

static int phase = PHASE_IDLE;
static uint32_t phaseStart = 0;
static int boxSize = 80;
static uint32_t lastRender = 0;

static const char* phaseText[4] = {
  "Вдох...",
  "Держи...",
  "Выдох...",
  "Тап - старт"
};

static uint32_t phaseLen[3] = { BREATH_IN_MS, BREATH_HOLD_MS, BREATH_OUT_MS };

// --- Область квадрата: отдельный маленький буфер ---
#define SQ_X 100
#define SQ_Y 40
#define SQ_W 120
#define SQ_H 120
#define MIN_BOX 36
#define MAX_BOX 100

static TFT_eSprite sq = TFT_eSprite(&tft);
static bool sqReady = false;

// Ленивое создание буфера — вызывается один раз
static void ensureSprite() {
  if (sqReady) return;
  sq.createSprite(SQ_W, SQ_H);
  sqReady = (sq.width() > 0);  // проверка после создания
  if (sqReady) {
    Serial.printf("Breath sprite OK (%dx%d)\n", SQ_W, SQ_H);
  } else {
    Serial.println("Breath sprite FAILED - using fallback");
  }
}

static void renderSquare() {
  ensureSprite();
  if (sqReady) {
    sq.fillSprite(COLOR_BG);
    int cx = SQ_W / 2, cy = SQ_H / 2;
    int half = boxSize / 2;
    sq.drawRect(cx - half, cy - half, boxSize, boxSize, COLOR_ACCENT);
    sq.drawRect(cx - half + 4, cy - half + 4, boxSize - 8, boxSize - 8, COLOR_ACCENT);
    sq.pushSprite(SQ_X, SQ_Y);   // атомарная копия — без мерцания
  } else {
    // Фоллбэк: прямая отрисовка
    int cx = 160, cy = SQ_Y + SQ_H / 2;
    int half = boxSize / 2;
    tft.drawRect(cx - half, cy - half, boxSize, boxSize, COLOR_ACCENT);
    tft.drawRect(cx - half + 4, cy - half + 4, boxSize - 8, boxSize - 8, COLOR_ACCENT);
  }
}

static void drawPhaseText() {
  // Затираем только область текста
  tft.fillRect(60, 170, 200, 18, COLOR_BG);
  fcolor(COLOR_TEXT);
  int w = fwidth(phaseText[phase]);
  ftext(phaseText[phase], 160 - w / 2, 185);
}

void breathe_draw() {
  tft.fillScreen(COLOR_BG);

  // Заголовок
  fcolor(COLOR_ACCENT);
  int w = fwidth("Дыхание");
  ftext("Дыхание", 160 - w / 2, 24);

  // Квадрат
  renderSquare();

  // Текст фазы
  drawPhaseText();

  // Подсказка
  fcolor(COLOR_DIM);
  w = fwidth("Тап - назад");
  ftext("Тап - назад", 160 - w / 2, 220);
}

void breathe_tick() {
  if (phase == PHASE_IDLE) return;

  // ~10 FPS
  if (millis() - lastRender < 100) return;
  lastRender = millis();

  uint32_t elapsed = millis() - phaseStart;
  uint32_t len = phaseLen[phase];

  int newBox = boxSize;
  if (phase == PHASE_IN) {
    float t = (float)elapsed / len;
    if (t > 1) t = 1;
    newBox = MIN_BOX + (int)(t * (MAX_BOX - MIN_BOX));
  } else if (phase == PHASE_HOLD) {
    newBox = MAX_BOX;
  } else if (phase == PHASE_OUT) {
    float t = (float)elapsed / len;
    if (t > 1) t = 1;
    newBox = MAX_BOX - (int)(t * (MAX_BOX - MIN_BOX));
  }

  if (newBox != boxSize) {
    boxSize = newBox;
    renderSquare();
  }

  if (elapsed >= len) {
    phase = (phase + 1) % 3;
    phaseStart = millis();
    drawPhaseText();
  }
}

void breathe_touch(int x, int y) {
  extern void goMain();

  // Тап по области квадрата — старт/стоп
  if (x >= SQ_X && x <= SQ_X + SQ_W && y >= SQ_Y && y <= SQ_Y + SQ_H) {
    if (phase == PHASE_IDLE) {
      phase = PHASE_IN;
      phaseStart = millis();
      boxSize = MIN_BOX;
    } else {
      phase = PHASE_IDLE;
      boxSize = 80;
    }
    renderSquare();
    drawPhaseText();
    return;
  }

  // Тап внизу — назад
  if (y >= 200) {
    phase = PHASE_IDLE;
    goMain();
  }
}