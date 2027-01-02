#ifndef TFTP_H
#define TFTP_H
#include <types.h>

/*
        opcode   	operation
        1					Read Request (RRQ)
        2					Write Request (WRQ)
        3					Data (DATA)
        4					Acknowledgment (ACK)
        5					Error (ERROR)
*/

/*
        request mode: case-insensative
        - netascii
        - octet
        - mail
*/

#define TFTP_RRQ 1
#define TFTP_WRQ 2
#define TFTP_DATA 3
#define TFTP_ACK 4
#define TFTP_ERR 5

typedef struct {
  uint16 opcode;
  char filename[];
  // char mode[];
} tftp_rq_t;

typedef tftp_rq_t tftp_rrq_t;
typedef tftp_rq_t tftp_wrq_t;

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

void tftp_dump(void *data);
#endif
