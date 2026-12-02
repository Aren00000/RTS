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
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "socket failed" << endl;
        return 1;
    }
    sockaddr_in addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(54001);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    if (connect(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "connect failed " << WSAGetLastError() << endl;
        system("pause");
        return 1;
    }
    DWORD rcvTimeout = 10000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&rcvTimeout, sizeof(rcvTimeout));
    cout << "TCP Client connected to 127.0.0.1:54001" << endl;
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
        ZeroMemory(buf, 4096);
        int got = recv(sock, buf, 4096, 0);
        if (got <= 0) {
            cout << "recv error " << WSAGetLastError() << endl;
            break;
        }
        string reply(buf, 0, got);
        cout << "SERVER> " << reply << endl;
        unsigned int local = hash_of(line);
        cout << "Local hash: " << local << endl;
        if (reply == "Hash: " + to_string(local)) {
            cout << "MATCH" << endl;
        } else {
            cout << "MISMATCH" << endl;
        }
    }
    closesocket(sock);
    WSACleanup();
    system("pause");
    return 0;
}