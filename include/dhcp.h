#ifndef DHCP_H
#define DHCP_H

#include "common.h"

#define DHCP_SERVER_PORT 67
#define DHCP_CLIENT_PORT 68

// DHCP Message Types
#define DHCP_DISCOVER 1
#define DHCP_OFFER    2
#define DHCP_REQUEST  3
#define DHCP_DECLINE  4
#define DHCP_ACK      5
#define DHCP_NAK      6
#define DHCP_RELEASE  7

// Packed structure for DHCP header
#pragma pack(push, 1)
struct DHCPPacket {
    uint8_t op;      // Message op code / message type. 1 = BOOTREQUEST, 2 = BOOTREPLY
    uint8_t htype;   // Hardware address type
    uint8_t hlen;    // Hardware address length
    uint8_t hops;    // Client sets to zero, optionally used by relay agents
    uint32_t xid;    // Transaction ID
    uint16_t secs;   // Seconds elapsed since client began address acquisition or renewal process
    uint16_t flags;  // Flags
    uint32_t ciaddr; // Client IP address
    uint32_t yiaddr; // 'Your' (client) IP address
    uint32_t siaddr; // IP address of next server to use in bootstrap
    uint32_t giaddr; // Relay agent IP address
    uint8_t chaddr[16]; // Client hardware address
    uint8_t sname[64];  // Optional server host name
    uint8_t file[128];  // Boot file name
    uint8_t options[312]; // Optional parameters field
};
#pragma pack(pop)

void dhcp_init(const char* server_ip, const char* start_ip, const char* end_ip);
void dhcp_handle_packet(SOCKET sock, struct sockaddr_in* client_addr, char* buffer, int len);

#endif
