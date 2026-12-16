#pragma once
#include <stdint.h>
extern uint8_t dt_lang;
const char *dt_tr(const char *s);
static inline unsigned dt_zh_index(const char *s){unsigned a=(unsigned char)s[0],b=a>=128?(unsigned char)s[1]:0;return (a>=128&&b>=128)?((a&127)*128+(b&127)):65535u;}
