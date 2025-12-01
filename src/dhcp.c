#include "../include/dhcp.h"

static uint32_t g_server_ip;
static uint32_t g_start_ip;
static uint32_t g_end_ip;
static uint32_t g_current_ip; // Simple sequential allocator

// Configurable options
static uint32_t g_subnet_mask;
static uint32_t g_gateway_ip;
static uint32_t g_dns_ip;
static uint32_t g_lease_time;

void load_dhcp_config() {
    FILE* fp = fopen("dhcp_config.txt", "r");
    if (!fp) {
        LOG_WARN("No dhcp_config.txt found. Using defaults.");
        return;
    }

    char line[256];
    char key[64], value[64];
    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%63[^=]=%63s", key, value) == 2) {
            if (strcmp(key, "pool_start") == 0) g_start_ip = inet_addr(value);
            else if (strcmp(key, "pool_end") == 0) g_end_ip = inet_addr(value);
            else if (strcmp(key, "subnet") == 0) g_subnet_mask = inet_addr(value);
            else if (strcmp(key, "gateway") == 0) g_gateway_ip = inet_addr(value);
            else if (strcmp(key, "dns") == 0) g_dns_ip = inet_addr(value);
            else if (strcmp(key, "lease") == 0) g_lease_time = htonl(atoi(value));
        }
    }
    fclose(fp);
    LOG_INFO("DHCP Configuration loaded from file.");
}

void dhcp_init(const char* server_ip, const char* start_ip, const char* end_ip) {
    g_server_ip = inet_addr(server_ip);
    
    // Set defaults first
    g_start_ip = inet_addr(start_ip);
    g_end_ip = inet_addr(end_ip);
    g_subnet_mask = inet_addr("255.255.255.0");
    g_gateway_ip = g_server_ip;
    g_dns_ip = g_server_ip;
    g_lease_time = htonl(3600);

    // Override with config if exists
    load_dhcp_config();
    
    // Start at the beginning of the pool
    g_current_ip = g_start_ip; 
    
    struct in_addr s, e;
    s.s_addr = g_start_ip;
    e.s_addr = g_end_ip;
    LOG_INFO("DHCP Pool initialized: %s - %s", inet_ntoa(s), inet_ntoa(e));
}

// Helper to add DHCP option
int add_option(uint8_t* ptr, uint8_t code, uint8_t len, void* data) {
    ptr[0] = code;
    ptr[1] = len;
    memcpy(&ptr[2], data, len);
    return len + 2;
}

void dhcp_handle_packet(SOCKET sock, struct sockaddr_in* client_addr, char* buffer, int len) {
    struct DHCPPacket* packet = (struct DHCPPacket*)buffer;
    
    // Only handle Boot Request (1)
    if (packet->op != 1) return; 

    // Check for Magic Cookie (0x63 0x82 0x53 0x63)
    if (len < 240) return;
    uint8_t* options = packet->options;
    if (options[0] != 0x63 || options[1] != 0x82 || options[2] != 0x53 || options[3] != 0x63) return;

    int type = 0;
    // Parse options to find message type
    int idx = 4;
    while (idx < 308 && options[idx] != 255) {
        if (options[idx] == 53) { // DHCP Message Type
            type = options[idx + 2];
            break;
        }
        // Option format: [Code][Len][Data...]
        // So next option is at idx + 1 (len byte) + len + 1 (code byte) -> wait, idx+1 is len. 
        // Start: idx. Code=opt[idx], Len=opt[idx+1]. Next=idx+2+len.
        if (idx + 1 >= 308) break;
        int opt_len = options[idx+1];
        idx += opt_len + 2;
    }

    if (type == 0) return;

    struct DHCPPacket reply;
    memset(&reply, 0, sizeof(reply));
    reply.op = 2; // BOOTREPLY
    reply.htype = 1; // Ethernet
    reply.hlen = 6;
    reply.xid = packet->xid;
    reply.flags = packet->flags;
    reply.giaddr = packet->giaddr;
    memcpy(reply.chaddr, packet->chaddr, 16);

    // Simple allocation strategy: Assign next IP
    // In production, check if IP is free, check MAC mapping, etc.
    uint32_t assigned_ip = g_current_ip; 

    // Convert to host order to check bounds
    uint32_t h_current = ntohl(g_current_ip);
    uint32_t h_end = ntohl(g_end_ip);
    
    if (h_current > h_end) {
        LOG_WARN("DHCP Pool Exhausted!");
        return; 
    }

    reply.yiaddr = assigned_ip;
    reply.siaddr = g_server_ip; // Next server

    // Construct Options
    uint8_t* opts = reply.options;
    opts[0] = 0x63; opts[1] = 0x82; opts[2] = 0x53; opts[3] = 0x63;
    int opt_idx = 4;

    uint8_t msg_type = 0;
    if (type == DHCP_DISCOVER) {
        msg_type = DHCP_OFFER;
        LOG_DHCP("Received DISCOVER from %02x:%02x:%02x:%02x:%02x:%02x", 
            (unsigned char)packet->chaddr[0], (unsigned char)packet->chaddr[1], (unsigned char)packet->chaddr[2],
            (unsigned char)packet->chaddr[3], (unsigned char)packet->chaddr[4], (unsigned char)packet->chaddr[5]);
    } else if (type == DHCP_REQUEST) {
        msg_type = DHCP_ACK;
        
        // Only increment on Request (ACK) to "commit" the lease
        // In real world, we need to check if the requested IP matches what we offered
        // For simplicity, we just ACK what we would have offered and move the pointer
        
        uint32_t ip_host_order = ntohl(g_current_ip);
        ip_host_order++;
        g_current_ip = htonl(ip_host_order);
        
        LOG_DHCP("Received REQUEST from %02x:%02x:%02x:%02x:%02x:%02x", 
            (unsigned char)packet->chaddr[0], (unsigned char)packet->chaddr[1], (unsigned char)packet->chaddr[2],
            (unsigned char)packet->chaddr[3], (unsigned char)packet->chaddr[4], (unsigned char)packet->chaddr[5]);
    } else {
        return;
    }

    opt_idx += add_option(&opts[opt_idx], 53, 1, &msg_type);
    
    // Subnet Mask
    opt_idx += add_option(&opts[opt_idx], 1, 4, &g_subnet_mask);

    // Router (Gateway)
    opt_idx += add_option(&opts[opt_idx], 3, 4, &g_gateway_ip);

    // DNS Server
    opt_idx += add_option(&opts[opt_idx], 6, 4, &g_dns_ip);

    // Lease Time
    opt_idx += add_option(&opts[opt_idx], 51, 4, &g_lease_time);

    // Server Identifier
    opt_idx += add_option(&opts[opt_idx], 54, 4, &g_server_ip);

    opts[opt_idx] = 255; // End option

    // Send reply
    struct sockaddr_in target;
    target.sin_family = AF_INET;
    target.sin_port = htons(DHCP_CLIENT_PORT);
    target.sin_addr.s_addr = INADDR_BROADCAST; // Send to 255.255.255.255

    // For Windows/Linux broadcast to work, socket must have SO_BROADCAST enabled (done in main)
    // Note: sending to 255.255.255.255 might require binding to a specific interface on some OS
    
    if (sendto(sock, (char*)&reply, sizeof(reply), 0, (struct sockaddr*)&target, sizeof(target)) < 0) {
        LOG_ERR("Failed to send DHCP reply: %d", errno);
    } else {
        struct in_addr addr_struct;
        addr_struct.s_addr = assigned_ip;
        if(msg_type == DHCP_OFFER)
            LOG_DHCP("Sent OFFER: %s", inet_ntoa(addr_struct));
        else
            LOG_DHCP("Sent ACK: %s", inet_ntoa(addr_struct));
    }
}
