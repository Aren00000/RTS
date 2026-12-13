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
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "socket failed " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }
    sockaddr_in addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(54001);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    if (connect(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "connect failed " << WSAGetLastError() << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }
    cout << "TCP client connected to 127.0.0.1:54001" << endl;
    cout << "Type exit to quit" << endl;

    char buf[4096];
    string line;
    while (true) {
        cout << "> ";
        if (!getline(cin, line)) break;
        if (line.empty()) continue;

        int sent = send(sock, line.c_str(), (int)line.size(), 0);
        if (sent == SOCKET_ERROR) {
            cout << "send error " << WSAGetLastError() << endl;
            break;
        }
        if (line == "exit") break;

        ZeroMemory(buf, sizeof(buf));
        int got = recv(sock, buf, 4096, 0);
        if (got <= 0) {
            cout << "connection closed, err " << WSAGetLastError() << endl;
            break;
        }
        string reply(buf, 0, got);
        cout << "SERVER> " << reply << endl;
        unsigned int local = hash_of(line);
        cout << "Local hash: " << local << endl;
        cout << (reply == "Hash: " + to_string(local) ? "MATCH" : "MISMATCH") << endl;
    }
    closesocket(sock);
    WSACleanup();
    system("pause");
    return 0;
}