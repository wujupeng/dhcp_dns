#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#ifdef _WIN32
    #define _WINSOCK_DEPRECATED_NO_WARNINGS
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <iphlpapi.h>
    #pragma comment(lib, "ws2_32.lib")
    #pragma comment(lib, "iphlpapi.lib")
    typedef int socklen_t;
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <netdb.h>
    #include <errno.h>
    #include <ifaddrs.h>
    #include <net/if.h>
    typedef int SOCKET;
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
    #define closesocket close
#endif

// UI Colors (ANSI)
#define COLOR_RESET   "\033[0m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_RED     "\033[31m"
#define COLOR_BOLD    "\033[1m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_MAGENTA "\033[35m"

#define LOG_INFO(fmt, ...)  do { printf(COLOR_GREEN "[INFO] " COLOR_RESET fmt "\n", ##__VA_ARGS__); fflush(stdout); } while(0)
#define LOG_WARN(fmt, ...)  do { printf(COLOR_YELLOW "[WARN] " COLOR_RESET fmt "\n", ##__VA_ARGS__); fflush(stdout); } while(0)
#define LOG_ERR(fmt, ...)   do { printf(COLOR_RED "[ERROR] " COLOR_RESET fmt "\n", ##__VA_ARGS__); fflush(stdout); } while(0)
#define LOG_DHCP(fmt, ...)  do { printf(COLOR_CYAN "[DHCP] " COLOR_RESET fmt "\n", ##__VA_ARGS__); fflush(stdout); } while(0)
#define LOG_DNS(fmt, ...)   do { printf(COLOR_MAGENTA "[DNS ] " COLOR_RESET fmt "\n", ##__VA_ARGS__); fflush(stdout); } while(0)

#endif
