#include "types.h"
#include <kstring.h>

void memset(void *addr, uint32 c, uint32 size) {
  uint8 *p = (uint8 *)addr;
  while (size--) {
    p[size] = c;
  }
}

void bezero(void *addr, uint32 size) { memset(addr, 0, size); }

void memcpy(const void *src, void *dest, uint32 size) {
  const uint8 *s = src;
  uint8 *d = dest;

  uint32 i;

  if (!size)
    return;

  if (src < dest) {
    i = -1;
    while (++i < size)
      d[i] = s[i];

  } else {
    i = size;
    while (i--)
      d[i] = s[i];
  }
}

uint32 strlen(const char *str) {
  uint32 len = 0;
  while (str[len])
    len++;
  return len;
}

uint32 memcmp(const void *addr1, const void *addr2, uint32 size) {
  const uint8 *b1 = addr1;
  const uint8 *b2 = addr2;
  uint32 i = 0;
  while (i < size) {
    if (b1[i] != b2[i])
      return b1[i] - b2[i];
    i++;
  }
  return 0;
}

char *strchr(const char *s, uint8 c) {
  for (uint32 i = 0; s[i]; i++)
    if (s[i] == c)
      return (char *)s + i;
  return NULL;
}

int str_between(const char *s, char *d, uint8 c) {
  while (*s && *s != c)
    s++;
  if (*s != c)
    return 0;
  s++;
  while (*s && *s != c)
    *d++ = *s++;

  return 1;
}
