cmake_minimum_required(VERSION 3.10)
project(htkis_server VERSION 1.0)

set(CMAKE_C_STANDARD 11)

include_directories(include)

set(SOURCES
    src/main.c
    src/dhcp.c
    src/dns.c
)

add_executable(htkis_server ${SOURCES})

if(WIN32)
    target_link_libraries(htkis_server ws2_32 iphlpapi)
else()
    target_link_libraries(htkis_server pthread)
endif()
