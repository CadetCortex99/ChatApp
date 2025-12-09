// client.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
#include <Ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

void receiveMessages(SOCKET clientSocket) {
    char buffer[4096];
    while (true) {
        ZeroMemory(buffer, sizeof(buffer));
        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);
        if (bytesReceived <= 0) {
            std::cout << "\nDisconnected from server.\n";
            exit(0);
        }

        std::cout << "\r" << buffer << "\n> ";
        std::cout.flush();
    }
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2,2), &wsaData) != 0) return 1;

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == INVALID_SOCKET) return 1;

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54000);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "Failed to connect to server.\n";
        return 1;
    }

    std::string username;
    std::cout << "==============================\n";
    std::cout << " Enter a username to join: ";
    std::getline(std::cin, username);
    std::cout << "==============================\n";

    send(clientSocket, username.c_str(), username.size() + 1, 0);

    std::cout << "\nType messages normally to chat.\nType /quit to leave.\n";
    std::cout << "--------------------------------\n";
    std::cout << "Welcome " << username << "!\n\n> ";

    std::thread(receiveMessages, clientSocket).detach();

    std::string message;
    while (true) {
        std::getline(std::cin, message);

        if (message == "/quit") {
            shutdown(clientSocket, SD_BOTH); // just disconnect, server announces
            break;
        }

        std::string formatted = username + ": " + message;
        send(clientSocket, formatted.c_str(), formatted.size() + 1, 0);
    }

    closesocket(clientSocket);
    WSACleanup();
    return 0;
}