@echo off
start "UDP Server" cmd /k "build\Release\udp_server.exe"
ping -n 3 127.0.0.1 >nul
start "UDP Client" cmd /k "build\Release\udp_client.exe"