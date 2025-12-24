#include "../include/dns.h"
#include <ctype.h>

#ifdef _WIN32
#define strcasecmp _stricmp
#endif

// Simple dynamic record structure
#define MAX_RECORDS 100
struct DNSRecord {
    char domain[256];
    char ip[32];
    int active;
} g_records[MAX_RECORDS];

// Trim whitespace from string
void trim_newline(char* str) {
    int len = strlen(str);
    while (len > 0 && (str[len-1] == '\n' || str[len-1] == '\r' || str[len-1] == ' ')) {
        str[len-1] = '\0';
        len--;
    }
}

void load_dns_records() {
    FILE* fp = fopen("dns_records.txt", "r");
    if (!fp) {
        LOG_WARN("No dns_records.txt found. Using defaults.");
        // Defaults
        strcpy(g_records[0].domain, "htkis.local"); strcpy(g_records[0].ip, "192.168.1.100"); g_records[0].active = 1;
        strcpy(g_records[1].domain, "router.local"); strcpy(g_records[1].ip, "192.168.1.1"); g_records[1].active = 1;
        return;
    }

    memset(g_records, 0, sizeof(g_records));
    char line[512];
    int i = 0;
    while (fgets(line, sizeof(line), fp) && i < MAX_RECORDS) {
        trim_newline(line);
        if (strlen(line) == 0) continue;

        char *eq = strchr(line, '=');
        if (eq) {
            *eq = '\0';
            char* domain = line;
            char* ip = eq + 1;
            
            // Simple trim
            while(*domain == ' ') domain++;
            trim_newline(domain);
            while(*ip == ' ') ip++;
            trim_newline(ip);

            strcpy(g_records[i].domain, domain);
            strcpy(g_records[i].ip, ip);
            g_records[i].active = 1;
            LOG_INFO("Loaded Record: %s -> %s", g_records[i].domain, g_records[i].ip);
            i++;
        }
    }
    fclose(fp);
    LOG_INFO("DNS Service initialized. Loaded %d records.", i);
}

void dns_init() {
    load_dns_records();
    LOG_INFO("DNS Service initialized (Design ref: dnspod-sr).");
}

// Function to parse DNS name from packet (handles compression)
// Returns: bytes consumed in packet, or -1 on error
// out_name: buffer to store readable name (e.g., "www.google.com")
// out_len: max length of out_name
int parse_dns_name(const unsigned char* packet, int packet_len, int offset, char* out_name, int out_len) {
    int ptr = offset;
    int name_idx = 0;
    int jumped = 0;
    int count = 0; // Loop safety
    int bytes_consumed = 0;
    int origin_offset = offset;

    *out_name = 0;

    while (1) {
        if (count++ > 100) return -1; // Infinite loop protection
        if (ptr >= packet_len) return -1;

        unsigned char len = packet[ptr];

        // Check for compression pointer (11xx xxxx)
        if (IS_PTR((len << 8) | packet[ptr+1])) { // Check first 2 bits of first byte
             // Actually IS_PTR checks the 16-bit word. Let's read 16 bits safely.
             if (ptr + 1 >= packet_len) return -1;
             uint16_t val = ntohs(*(uint16_t*)(packet + ptr));
             if (IS_PTR(val)) {
                 if (!jumped) {
                     bytes_consumed = (ptr + 2) - origin_offset;
                 }
                 jumped = 1;
                 ptr = GET_OFFSET(val);
                 if (ptr >= packet_len) return -1;
                 continue;
             }
        }

        if (len == 0) {
            if (!jumped) {
                bytes_consumed = (ptr + 1) - origin_offset;
            }
            break;
        }

        if (ptr + 1 + len >= packet_len) return -1;
        
        // Copy label
        if (name_idx > 0 && name_idx < out_len - 1) out_name[name_idx++] = '.';
        
        for (int i = 0; i < len; i++) {
            if (name_idx < out_len - 1) {
                out_name[name_idx++] = packet[ptr + 1 + i];
            }
        }
        ptr += len + 1;
    }
    out_name[name_idx] = 0;
    return bytes_consumed;
}

void dns_handle_packet(SOCKET sock, struct sockaddr_in* client_addr, char* buffer, int len) {
    if (len < sizeof(struct DNSHeader)) return;

    struct DNSHeader* header = (struct DNSHeader*)buffer;
    uint16_t flags = ntohs(header->flags);
    uint16_t q_count = ntohs(header->q_count);

    // Validation: Must be a Query (QR=0) and Standard Query (Opcode=0)
    if (GET_QR(flags) != QR_Q || GET_OPCODE(flags) != OP_QUERY) return;
    if (q_count != 1) {
        LOG_WARN("DNS: Multiple questions not supported");
        return; 
    }

    // Parse Question
    char qname[256];
    int offset = sizeof(struct DNSHeader);
    int consumed = parse_dns_name((unsigned char*)buffer, len, offset, qname, sizeof(qname));
    
    if (consumed < 0) {
        LOG_ERR("DNS: Failed to parse qname");
        return;
    }

    int q_end = offset + consumed;
    if (q_end + 4 > len) return; // Safety check

    struct DNSQuestionTail* qtail = (struct DNSQuestionTail*)(buffer + q_end);
    uint16_t qtype = ntohs(qtail->qtype);
    uint16_t qclass = ntohs(qtail->qclass);

    LOG_DNS("Query: %s (Type: %d, Class: %d)", qname, qtype, qclass);

    // Prepare Response
    // We can reuse the buffer for response if it's large enough, but safer to use new buffer
    char response[1024];
    if (len > sizeof(response)) return; // Packet too big

    // Copy Header and Question Section (Echo back)
    int resp_len = q_end + 4; 
    memcpy(response, buffer, resp_len);

    struct DNSHeader* resp_header = (struct DNSHeader*)response;
    
    // Preserve original ID and RD flag, but set QR=1 (Response)
    uint16_t original_flags = ntohs(header->flags);
    uint16_t resp_flags = original_flags;
    
    resp_flags = SET_QR(resp_flags, QR_R);
    resp_flags = SET_AA(resp_flags); // Authoritative Answer
    
    // If client wanted recursion, we say we can (RA=1) or not. 
    // For this simple server, we might just mirror it or set RA=1 if we supported it.
    // But typically RA=1 means "I can do recursive lookups".
    // resp_flags = SET_RA(resp_flags); // Recursion not supported 
    
    // Lookup
    const char* answer_ip = NULL;
    
    if (qtype == DNS_TYPE_A && qclass == DNS_CLASS_IN) {
        for (int i = 0; i < MAX_RECORDS; i++) {
            // Case-insensitive comparison
            if (g_records[i].active && strcasecmp(qname, g_records[i].domain) == 0) {
                answer_ip = g_records[i].ip;
                break;
            }
        }
    }

    if (answer_ip) {
        resp_flags = SET_RCODE(resp_flags, DNS_RC_NO_ERROR);
        resp_header->ans_count = htons(1);
        LOG_DNS("Resolved: %s -> %s", qname, answer_ip);
    } else {
        // Not found
        resp_flags = SET_RCODE(resp_flags, DNS_RC_NAME_ERROR);
        resp_header->ans_count = htons(0);
        LOG_DNS("Failed: %s -> NXDOMAIN", qname);
    }

    resp_header->flags = htons(resp_flags);
    resp_header->auth_count = 0;
    resp_header->add_count = 0;

    // Append Answer if found
    if (answer_ip) {
        int ptr = resp_len;
        
        // Name pointer (Compression) -> Point to byte 12 (start of QNAME in header)
        // 0xC00C
        if (ptr + 16 > sizeof(response)) return; // Overflow check

        // Name: Pointer to 0x0C (12)
        response[ptr++] = 0xC0;
        response[ptr++] = 0x0C;

        struct DNSRecordHeader rh;
        rh.type = htons(DNS_TYPE_A);
        rh.class_ = htons(DNS_CLASS_IN);
        rh.ttl = htonl(300); // 5 min
        rh.rd_len = htons(4); // IPv4 = 4 bytes

        memcpy(response + ptr, &rh, sizeof(rh));
        ptr += sizeof(rh);

        uint32_t ip_val = inet_addr(answer_ip);
        memcpy(response + ptr, &ip_val, 4);
        ptr += 4;

        resp_len = ptr;
        LOG_DNS(" -> %s", answer_ip);
    }

    sendto(sock, response, resp_len, 0, (struct sockaddr*)client_addr, sizeof(struct sockaddr_in));
}