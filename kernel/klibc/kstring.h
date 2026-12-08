#ifndef KSTRING_H
#define KSTRING_H
#include <types.h>

void memset(void *addr, uint32 c, uint32 size);
void bezero(void *addr, uint32 size);

void memcpy(const void *src, void *dest, uint32 size);
uint32 memcmp(const void *addr1, const void *addr2, uint32 size);

uint32 strlen(const char *str);
char *strchr(const char *s, uint8 c);

char *strchre(const char *s, uint8 c);

int str_between(const char *s, char *d, uint8 c);
#endif
