// server.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <algorithm>   // required for std::remove
#include <winsock2.h>
#include <Ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

// Global lists of clients and usernames
std::vector<SOCKET> clients;
std::vector<std::string> usernames;
std::mutex clientsMutex;

// Broadcast a message to all clients except the sender
void broadcast(const std::string& message, SOCKET sender = INVALID_SOCKET) {
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (auto client : clients) {
        if (client != sender) {
            send(client, message.c_str(), message.size() + 1, 0);
        }
    }
}

// Handle individual client connection
void handleClient(SOCKET clientSocket) {
    char usernameBuffer[256];
    int bytesReceived = recv(clientSocket, usernameBuffer, sizeof(usernameBuffer), 0);
    if (bytesReceived <= 0) return;

    usernameBuffer[bytesReceived] = '\0';
    std::string username(usernameBuffer);

    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        usernames.push_back(username);
    }

    // Announce join
    std::string joinMsg = username + " has joined the chat.";
    std::cout << joinMsg << std::endl;
    broadcast(joinMsg, clientSocket);

    char buffer[4096];
    while (true) {
        ZeroMemory(buffer, sizeof(buffer));
        int received = recv(clientSocket, buffer, sizeof(buffer), 0);
        if (received <= 0) break; // Client disconnected

        // Broadcast message to others
        broadcast(buffer, clientSocket);
        std::cout << buffer << std::endl;
    }

    // Remove client and username safely using erase-remove idiom
    {
    std::lock_guard<std::mutex> lock(clientsMutex);

    // Remove the socket from the clients list
    clients.erase(std::remove(clients.begin(), clients.end(), clientSocket), clients.end());

    // Remove the corresponding username
    usernames.erase(std::remove(usernames.begin(), usernames.end(), username), usernames.end());
    }

    // Announce leave
    std::string leaveMsg = username + " has left the chat.";
    std::cout << leaveMsg << std::endl;
    broadcast(leaveMsg, clientSocket);

    closesocket(clientSocket);
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2,2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed!" << std::endl;
        return 1;
    }

    SOCKET listening = socket(AF_INET, SOCK_STREAM, 0);
    if (listening == INVALID_SOCKET) {
        std::cerr << "Failed to create socket." << std::endl;
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(listening, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed." << std::endl;
        return 1;
    }

    if (listen(listening, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "Listen failed." << std::endl;
        return 1;
    }

    std::cout << "Server running. Waiting for connections...\n";

    while (true) {
        SOCKET client = accept(listening, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;

        {
            std::lock_guard<std::mutex> lock(clientsMutex);
            clients.push_back(client);
        }

        std::thread(handleClient, client).detach();
    }

    closesocket(listening);
    WSACleanup();
    return 0;
}