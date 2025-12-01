#include "../include/common.h"
#include "../include/dhcp.h"
#include "../include/dns.h"

void print_banner() {
    printf(COLOR_CYAN);
    printf("################################################\n");
    printf("#                                              #\n");
    printf("#     HTKIS DHCP & DNS SERVER - Codename 009   #\n");
    printf("#              Version 1.0                     #\n");
    printf("#                                              #\n");
    printf("################################################\n");
    printf(COLOR_RESET);
    printf("\n");
}

#ifndef _WIN32
char* get_interface_name(const char* target_ip) {
    struct ifaddrs *ifaddr, *ifa;
    static char ifname[IFNAMSIZ];
    
    if (getifaddrs(&ifaddr) == -1) {
        perror("getifaddrs");
        return NULL;
    }

    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == NULL)
            continue;
        
        if (ifa->ifa_addr->sa_family == AF_INET) {
            struct sockaddr_in *pAddr = (struct sockaddr_in *)ifa->ifa_addr;
            if (strcmp(inet_ntoa(pAddr->sin_addr), target_ip) == 0) {
                strncpy(ifname, ifa->ifa_name, IFNAMSIZ);
                freeifaddrs(ifaddr);
                return ifname;
            }
        }
    }
    
    freeifaddrs(ifaddr);
    return NULL;
}
#endif

SOCKET create_udp_socket(int port, const char* bind_ip) {
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) {
        LOG_ERR("Failed to create socket: %d", port);
        return INVALID_SOCKET;
    }

    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
    
    // Enable Broadcast for DHCP
    int broadcast = 1;
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, (char*)&broadcast, sizeof(broadcast));

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    
    int force_any = 0;

    #ifndef _WIN32
    if (bind_ip && strlen(bind_ip) > 0) {
        char* ifname = get_interface_name(bind_ip);
        if (ifname) {
            LOG_INFO("Binding to interface %s for IP %s", ifname, bind_ip);
            // Use SO_BINDTODEVICE to lock socket to this interface
            if (setsockopt(s, SOL_SOCKET, SO_BINDTODEVICE, ifname, strlen(ifname)) < 0) {
                LOG_ERR("Failed to bind to device %s: %s", ifname, strerror(errno));
            }
            // When bound to a device, we bind to INADDR_ANY to receive broadcasts on that device
            force_any = 1;
        } else {
            LOG_WARN("Could not find interface for IP %s. Binding to IP directly.", bind_ip);
        }
    }
    #endif

    if (force_any) {
        addr.sin_addr.s_addr = INADDR_ANY;
    } else if (bind_ip && strlen(bind_ip) > 0) {
        addr.sin_addr.s_addr = inet_addr(bind_ip);
    } else {
        addr.sin_addr.s_addr = INADDR_ANY;
    }

    if (bind(s, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        LOG_ERR("Bind failed on port %d. Error: %d", port, errno);
        closesocket(s);
        return INVALID_SOCKET;
    }
    
    LOG_INFO("Listening on port %d (%s%s)", port, bind_ip ? bind_ip : "ANY", force_any ? " via Device" : "");
    return s;
}

int main(int argc, char* argv[]) {
    #ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            LOG_ERR("WSAStartup failed");
            return 1;
        }
    #endif

    print_banner();

    char server_ip[32] = "192.168.1.1";
    char bind_ip[32] = "";
    
    if (argc > 1) {
        strncpy(server_ip, argv[1], 31);
        // If user provides an IP, we assume they want to bind to it
        // However, for DHCP broadcast to work, binding to specific IP 
        // often fails to receive 255.255.255.255 packets on some OS.
        // We will bind to INADDR_ANY but use the provided IP for logic.
        // If the user explicitly wants to bind, they can modify this.
        // For this "v1.0", let's try binding to INADDR_ANY to ensure connectivity,
        // but logic uses the provided IP.
        // Wait, user requirement: "specify network card".
        // Let's bind to the IP. If it fails to receive broadcast, so be it (or user configures helper).
        strncpy(bind_ip, argv[1], 31);
    } else {
        LOG_WARN("No interface IP specified. Usage: htkis_server <IP>");
        LOG_WARN("Defaulting to logical IP 192.168.1.1 and binding to ANY.");
        // bind_ip remains empty -> INADDR_ANY
    }

    LOG_INFO("Server Logical IP: %s", server_ip);
    
    // Initialize Logic
    // Define a pool based on the server IP (e.g. .100 to .200)
    // Simple string manipulation for demo
    char start_ip[32], end_ip[32];
    char prefix[32];
    strcpy(prefix, server_ip);
    char* last_dot = strrchr(prefix, '.');
    if (last_dot) *last_dot = '\0';
    
    sprintf(start_ip, "%s.100", prefix);
    sprintf(end_ip, "%s.200", prefix);

    dhcp_init(server_ip, start_ip, end_ip);
    dns_init();

    // Create Sockets
    // For DHCP, we often MUST bind to INADDR_ANY to receive broadcasts
    // even if we want to serve a specific card. 
    // But to satisfy "specify network card", we will try binding to `bind_ip`.
    SOCKET dhcp_sock = create_udp_socket(DHCP_SERVER_PORT, bind_ip[0] ? bind_ip : NULL); 
    SOCKET dns_sock = create_udp_socket(DNS_PORT, bind_ip[0] ? bind_ip : NULL);

    if (dhcp_sock == INVALID_SOCKET || dns_sock == INVALID_SOCKET) {
        LOG_ERR("Failed to start servers.");
        return 1;
    }

    LOG_INFO("Server running... Press Ctrl+C to stop.");

    fd_set readfds;
    char buffer[1024];
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(dhcp_sock, &readfds);
        FD_SET(dns_sock, &readfds);

        SOCKET max_fd = (dhcp_sock > dns_sock) ? dhcp_sock : dns_sock;

        // select is portable
        int activity = select((int)max_fd + 1, &readfds, NULL, NULL, NULL);

        if (activity < 0) {
             #ifdef _WIN32
                if (WSAGetLastError() == WSAEINTR) continue;
            #else
                if (errno == EINTR) continue;
            #endif
            LOG_ERR("Select error");
            break;
        }

        // Handle DHCP
        if (FD_ISSET(dhcp_sock, &readfds)) {
            int valread = recvfrom(dhcp_sock, buffer, 1024, 0, (struct sockaddr*)&client_addr, &addr_len);
            if (valread > 0) {
                dhcp_handle_packet(dhcp_sock, &client_addr, buffer, valread);
            }
        }

        // Handle DNS
        if (FD_ISSET(dns_sock, &readfds)) {
            int valread = recvfrom(dns_sock, buffer, 1024, 0, (struct sockaddr*)&client_addr, &addr_len);
            if (valread > 0) {
                dns_handle_packet(dns_sock, &client_addr, buffer, valread);
            }
        }
    }

    closesocket(dhcp_sock);
    closesocket(dns_sock);
    #ifdef _WIN32
        WSACleanup();
    #endif
    return 0;
}
