#ifndef QUOTES_H
#define QUOTES_H

#include "config.h"

// База цитат поддержки
extern const char* quotes_support[];
extern const int quotes_support_count;

// База цитат для тревоги
extern const char* quotes_anxiety[];
extern const int quotes_anxiety_count;

// Получить случайную цитату (без повторов подряд)
const char* quotes_getRandom();

#endif