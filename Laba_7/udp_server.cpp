#include <iostream>
#include <string>
#include <cstdlib>
#include <WS2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

using namespace std;

int main() {
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        cout << "WSAStartup failed" << endl;
        return 1;
    }
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "socket failed " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }
    sockaddr_in addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(54000);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    if (bind(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "bind failed " << WSAGetLastError() << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }
    DWORD timeout = 30000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

    cout << "UDP server on 127.0.0.1:54000" << endl;
    cout << "Exit: quit or 30 seconds without messages" << endl;

    char buf[4096];
    sockaddr_in from;
    int fromSize = sizeof(from);
    while (true) {
        ZeroMemory(buf, sizeof(buf));
        fromSize = sizeof(from);
        int got = recvfrom(sock, buf, 4096, 0, (sockaddr*)&from, &fromSize);
        if (got == SOCKET_ERROR) {
            int err = WSAGetLastError();
            if (err == WSAETIMEDOUT) cout << "Timeout 30 s. Server shutting down." << endl;
            else cout << "recvfrom error " << err << endl;
            break;
        }
        string msg(buf, 0, got);
        cout << "Received: " << msg << endl;
        if (msg == "quit") {
            cout << "Client requested shutdown." << endl;
            break;
        }
        string reply = "Server received: " + msg;
        sendto(sock, reply.c_str(), (int)reply.size(), 0, (sockaddr*)&from, fromSize);
    }
    closesocket(sock);
    WSACleanup();
    system("pause");
    return 0;
}