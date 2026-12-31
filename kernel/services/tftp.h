#ifndef TFTP_H
#define TFTP_H
#include <types.h>

typedef struct {
  uint16 opcode;
  char filename[];
  // char mode[];
} tftp_rrq_t;

typedef struct {
  uint16 opcode;
  char filename[];
  // char mode[];
} tftp_wrq_t;

typedef struct {
  uint16 opcode;
  uint16 block;
  uint8 data[];
} tftp_data_t;

typedef struct {
  uint16 opcode;
  uint16 block;
} tftp_ack_t;

typedef struct {
  uint16 opcode;
  uint16 error_code;
  char err_msg[];
} tftp_err_t;

#endif
