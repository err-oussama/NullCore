#ifndef TYPES_H
#define TYPES_H

#define PAGE_SIZE 0x1000
#define MAX_INT 4294967295

#define NULL (void *)0x0

typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int uint32;
typedef unsigned long long uint64;

typedef char int8;
typedef short int16;
typedef int int32;
typedef long long int64;

typedef struct {
  void *ptr;
  uint32 len;
} wbuf_t;

typedef struct {
  const void *ptr;
  uint32 len;
} rbuf_t;

#endif
