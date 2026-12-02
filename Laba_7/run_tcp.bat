@echo off
start "TCP Server" cmd /k "build\Release\tcp_server.exe"
ping -n 3 127.0.0.1 >nul
start "TCP Client" cmd /k "build\Release\tcp_client.exe"