#pragma once
#include <stdlib.h>
void *memcpy(void*,const void*,size_t); void *memset(void*,int,size_t); void *memmove(void*,const void*,size_t);
static inline int memcmp(const void *a,const void *b,size_t n){ const unsigned char *p=a,*q=b; while(n--){ if(*p!=*q) return *p-*q; p++; q++; } return 0; }
