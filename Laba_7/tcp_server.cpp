#include <iostream>
#include <string>
#include <cstdlib>
#include <WS2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

using namespace std;

unsigned int hash_of(const string& s) {
    unsigned int h = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        h = h * 31 + (unsigned char)s[i];
    }
    return h;
}

int main() {
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        cout << "WSAStartup failed" << endl;
        return 1;
    }
    SOCKET listening = socket(AF_INET, SOCK_STREAM, 0);
    if (listening == INVALID_SOCKET) {
        cout << "socket failed " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }
    sockaddr_in addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(54001);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    if (bind(listening, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "bind failed " << WSAGetLastError() << endl;
        closesocket(listening);
        WSACleanup();
        return 1;
    }
    if (listen(listening, SOMAXCONN) == SOCKET_ERROR) {
        cout << "listen failed " << WSAGetLastError() << endl;
        closesocket(listening);
        WSACleanup();
        return 1;
    }
    cout << "TCP server on 127.0.0.1:54001" << endl;
    cout << "Exit: exit, client disconnect or 30 seconds idle" << endl;

    sockaddr_in from;
    int fromSize = sizeof(from);
    SOCKET client = accept(listening, (sockaddr*)&from, &fromSize);
    if (client == INVALID_SOCKET) {
        cout << "accept failed " << WSAGetLastError() << endl;
        closesocket(listening);
        WSACleanup();
        return 1;
    }
    closesocket(listening);
    cout << "Client connected" << endl;

    DWORD timeout = 30000;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

    char buf[4096];
    while (true) {
        ZeroMemory(buf, sizeof(buf));
        int got = recv(client, buf, 4096, 0);
        if (got == SOCKET_ERROR) {
            int err = WSAGetLastError();
            if (err == WSAETIMEDOUT) cout << "Timeout 30 s. Server shutting down." << endl;
            else cout << "recv error " << err << endl;
            break;
        }
        if (got == 0) {
            cout << "Client disconnected" << endl;
            break;
        }
        string msg(buf, 0, got);
        cout << "Received: " << msg << endl;
        if (msg == "exit") {
            cout << "Client requested shutdown." << endl;
            break;
        }
        string reply = "Hash: " + to_string(hash_of(msg));
        cout << "Sent: " << reply << endl;
        send(client, reply.c_str(), (int)reply.size(), 0);
    }
    closesocket(client);
    WSACleanup();
    system("pause");
    return 0;
}