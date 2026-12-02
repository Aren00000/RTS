#include <iostream>
#include <string>
#include <WS2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

using namespace std;

static SOCKET sock;
static char buf[4096];

void create_socket() {
    if (sock != INVALID_SOCKET) {
        closesocket(sock);
    }
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(54000);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    connect(sock, (sockaddr*)&addr, sizeof(addr));
    DWORD rcvTimeout = 2000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&rcvTimeout, sizeof(rcvTimeout));
}

bool exchange(const string& msg) {
    for (int attempt = 1; attempt <= 3; ++attempt) {
        int sent = send(sock, msg.c_str(), (int)msg.size(), 0);
        if (sent == SOCKET_ERROR) {
            cout << "send error " << WSAGetLastError() << endl;
            Sleep(500);
            continue;
        }
        ZeroMemory(buf, 4096);
        int got = recv(sock, buf, 4096, 0);
        if (got > 0) {
            cout << "SERVER> " << string(buf, 0, got) << endl;
            return true;
        }
        int err = WSAGetLastError();
        cout << "retry " << attempt << " err " << err << endl;
        if (err == 10054) {
            create_socket();
        }
        Sleep(500);
    }
    return false;
}

int main() {
    WSADATA data;
    WORD ver = MAKEWORD(2, 2);
    if (WSAStartup(ver, &data) != 0) {
        cout << "WSAStartup failed" << endl;
        return 1;
    }
    sock = INVALID_SOCKET;
    create_socket();
    cout << "UDP Client ready, target 127.0.0.1:54000" << endl;
    cout << "Type quit to exit" << endl;
    exchange("hello");
    exchange("auto test");
    string line;
    while (true) {
        cout << "> ";
        if (!getline(cin, line)) break;
        if (line.empty()) continue;
        if (line == "quit") {
            send(sock, line.c_str(), (int)line.size(), 0);
            break;
        }
        exchange(line);
    }
    if (sock != INVALID_SOCKET) closesocket(sock);
    WSACleanup();
    system("pause");
    return 0;
}