#ifndef MYQ_H
#define MYQ_H
#include <Arduino.h>
int myq_count();
const char* myq_get(int i);
void myq_add(const char* s);
void myq_deleteLast();
#endif