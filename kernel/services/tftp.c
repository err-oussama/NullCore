#include "types.h"
#include <byteorder.h>
#include <kprint.h>
#include <kstring.h>
#include <tftp.h>

void tftp_dump(void *data) {
  uint16 opcode = ntohs(*(uint16 *)data);
  kprintf("opcode: %i\n", opcode);

  switch (opcode) {
  case TFTP_RRQ:
    kprintf("read request\n");
    tftp_rrq_t *rrq = data;
    kprintf("filename: %s\n", rrq->filename);
    kprintf("mode: %q\n", (uint32)(&rrq->filename) + strlen(rrq->filename) + 1);
    break;
  case TFTP_WRQ:
    tftp_rrq_t *wrq = data;
    kprintf("write request\n");
    kprintf("filename: %q\n", wrq->filename);
    kprintf("mode: %q\n", (uint32)(&wrq->filename) + strlen(wrq->filename) + 1);
    break;
  case TFTP_DATA:
    kprintf("data\n");
    break;
  case TFTP_ACK:
    kprintf("acknowledgment\n");
    break;
  case TFTP_ERR:
    kprintf("error\n");
    break;
  default:
    kprintf("invalide opcode\n");
  }
}
