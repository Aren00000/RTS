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
    if (connect(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "connect failed " << WSAGetLastError() << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }
    DWORD timeout = 3000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

    cout << "UDP client, target 127.0.0.1:54000" << endl;
    cout << "Type quit to exit" << endl;

    char buf[4096];
    string line;
    while (true) {
        cout << "> ";
        if (!getline(cin, line)) break;
        if (line.empty()) continue;

        int sent = send(sock, line.c_str(), (int)line.size(), 0);
        if (sent == SOCKET_ERROR) {
            cout << "send error " << WSAGetLastError() << endl;
            continue;
        }
        if (line == "quit") break;

        ZeroMemory(buf, sizeof(buf));
        int got = recv(sock, buf, 4096, 0);
        if (got > 0) cout << "SERVER> " << string(buf, 0, got) << endl;
        else cout << "no answer, err " << WSAGetLastError() << endl;
    }
    closesocket(sock);
    WSACleanup();
    system("pause");
    return 0;
}