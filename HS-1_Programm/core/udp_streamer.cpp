#include "udp_streamer.h"
#include <cstdio>

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #define NOGDI
    #define NOUSER
    #include <winsock2.h>
    #include <ws2tcpip.h>
    static SOCKET udpSock = INVALID_SOCKET;
#endif

bool InitUdpStreamer() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) return false;
    udpSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    return (udpSock != INVALID_SOCKET);
#else
    return false;
#endif
}

void ShutdownUdpStreamer() {
#ifdef _WIN32
    if (udpSock != INVALID_SOCKET) {
        closesocket(udpSock);
        udpSock = INVALID_SOCKET;
    }
    WSACleanup();
#endif
}

void SendSkeletonTelemetryUdp(const AppState& state, int port) {
#ifdef _WIN32
    if (udpSock == INVALID_SOCKET) return;

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_port = htons((u_short)port);
    inet_pton(AF_INET, "127.0.0.1", &dest.sin_addr);

    char buffer[2048];
    int offset = snprintf(buffer, sizeof(buffer), "{\"t\":%.3f,\"joints\":[", (float)GetTime());
    for (int i = 0; i < TOTAL_PARTS; i++) {
        offset += snprintf(buffer + offset, sizeof(buffer) - offset,
            "[%.2f,%.2f,%.2f]%s",
            state.parts[i].sensorRotX,
            state.parts[i].sensorRotY,
            state.parts[i].sensorRotZ,
            (i < TOTAL_PARTS - 1) ? "," : "");
    }
    offset += snprintf(buffer + offset, sizeof(buffer) - offset, "]}");

    sendto(udpSock, buffer, offset, 0, (sockaddr*)&dest, sizeof(dest));
#endif
}