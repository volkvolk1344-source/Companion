#ifndef CONFIG_H
#define CONFIG_H
#define FW_VERSION "1.0.1"

#define TFT_BL 21
#define XPT2046_IRQ 36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK 25
#define XPT2046_CS 33
#define SD_CS 5

#define TS_MINX 204
#define TS_MAXX 3782
#define TS_MINY 245
#define TS_MAXY 3787

#define COLOR_BG     0x0000
#define COLOR_TEXT   0xFFFF
#define COLOR_ACCENT 0xFFE0
#define COLOR_BUTTON 0x1C9F
#define COLOR_DIM    0x4208
#define COLOR_WARN   0xF800
#define COLOR_OK     0x07E0

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define SCREEN_MAIN 0
#define SCREEN_QUOTE 1
#define SCREEN_BREATH 2
#define SCREEN_DAY 3
#define SCREEN_GROUND 4
#define SCREEN_MOOD 5
#define SCREEN_REMIND 6
#define SCREEN_SET 7
#define SCREEN_ALERT 8
#define SCREEN_TIMEINPUT 9
#define SCREEN_NIGHT 10
#define SCREEN_STATS 11
#define SCREEN_CAL 12
#define SCREEN_DONE 13
#define BUZZER_PIN -1   // -1 = пищалки нет (визуальный сигнал); поставь GPIO, если припаяешь buzzer

#define DEBOUNCE_MS 300
#define QUOTE_SHOW_MS 15000
#define SNOOZE_MIN 10

#define BTN_W 78
#define BTN_H 32
#define BTN_Y1 170
#define BTN_Y2 208

#define TASK_MAX_MIN 180
#define BREATH_IN_MS    4000
#define BREATH_HOLD_MS  7000
#define BREATH_OUT_MS   8000
#define GROUND_STEPS 5
#define HAVE_PIXEL_FONT 0

#endif