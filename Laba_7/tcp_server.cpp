#include <iostream>
#include <string>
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
    WORD ver = MAKEWORD(2, 2);
    if (WSAStartup(ver, &data) != 0) {
        cout << "WSAStartup failed" << endl;
        return 1;
    }
    SOCKET listening = socket(AF_INET, SOCK_STREAM, 0);
    if (listening == INVALID_SOCKET) {
        cout << "socket failed" << endl;
        return 1;
    }
    sockaddr_in addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(54001);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    if (bind(listening, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "bind failed " << WSAGetLastError() << endl;
        system("pause");
        return 1;
    }
    if (listen(listening, SOMAXCONN) == SOCKET_ERROR) {
        cout << "listen failed " << WSAGetLastError() << endl;
        system("pause");
        return 1;
    }
    cout << "Bind OK on 127.0.0.1:54001" << endl;
    cout << "TCP Server waiting for connection..." << endl;
    cout << "Exit condition: exit or client disconnect" << endl;
    sockaddr_in from;
    int fromSize = sizeof(from);
    SOCKET client = accept(listening, (sockaddr*)&from, &fromSize);
    if (client == INVALID_SOCKET) {
        cout << "accept failed " << WSAGetLastError() << endl;
        system("pause");
        return 1;
    }
    closesocket(listening);
    cout << "Client connected" << endl;
    char buf[4096];
    while (true) {
        ZeroMemory(buf, 4096);
        int got = recv(client, buf, 4096, 0);
        if (got == SOCKET_ERROR) {
            cout << "recv error " << WSAGetLastError() << endl;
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
        send(client, reply.c_str(), (int)reply.size(), 0);
    }
    closesocket(client);
    WSACleanup();
    system("pause");
    return 0;
}