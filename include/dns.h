#ifndef DNS_H
#define DNS_H

#include "common.h"

#define DNS_PORT 53

// DNSPod-sr inspired macros
// Flag manipulation
#define QR_Q 0
#define QR_R 1
#define GET_QR(flag) ((flag & 0x8000) >> 15)
#define SET_QR(flag, val) ((flag & 0x7FFF) | (val << 15))

#define OP_QUERY 0
#define GET_OPCODE(flag) ((flag & 0x7800) >> 11)

#define GET_AA(flag) ((flag & 0x0400) >> 10)
#define SET_AA(flag) (flag | 0x0400)

#define GET_TC(flag) ((flag & 0x0200) >> 9)
#define SET_TC(flag) (flag | 0x0200)

#define GET_RD(flag) ((flag & 0x0100) >> 8)
#define SET_RD(flag) (flag | 0x0100)

#define SET_RA(flag) (flag | 0x0080)

#define GET_RCODE(flag) (flag & 0x000F)
#define SET_RCODE(flag, err) ((flag & 0xFFF0) | err)

// Compression macros
#define IS_PTR(val) ((val & 0xC000) == 0xC000)
#define GET_OFFSET(val) (val & 0x3FFF)
#define SET_PTR(offset) (offset | 0xC000)

// Response Codes
enum {
    DNS_RC_NO_ERROR = 0,
    DNS_RC_FORMAT_ERROR = 1,
    DNS_RC_SERVER_FAIL = 2,
    DNS_RC_NAME_ERROR = 3,
    DNS_RC_NOT_IMPL = 4,
    DNS_RC_REFUSED = 5
};

// Record Types
enum {
    DNS_TYPE_A = 1,
    DNS_TYPE_NS = 2,
    DNS_TYPE_CNAME = 5,
    DNS_TYPE_SOA = 6,
    DNS_TYPE_PTR = 12,
    DNS_TYPE_MX = 15,
    DNS_TYPE_TXT = 16,
    DNS_TYPE_AAAA = 28
};

#define DNS_CLASS_IN 1

#pragma pack(push, 1)
struct DNSHeader {
    uint16_t id;
    uint16_t flags;
    uint16_t q_count;
    uint16_t ans_count;
    uint16_t auth_count;
    uint16_t add_count;
};

struct DNSQuestionTail {
    uint16_t qtype;
    uint16_t qclass;
};

// Fixed part of Resource Record (before RDATA)
struct DNSRecordHeader {
    uint16_t type;
    uint16_t class_;
    uint32_t ttl;
    uint16_t rd_len;
};
#pragma pack(pop)

void dns_init();
void dns_handle_packet(SOCKET sock, struct sockaddr_in* client_addr, char* buffer, int len);

#endif
