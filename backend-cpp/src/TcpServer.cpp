#include "TcpServer.hpp"
#include <chrono>
#include <cstring>
#include <iostream>
#include <sstream>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    using SocketHandle = SOCKET;
    #define INVALID_SOCK INVALID_SOCKET
    #define CLOSE_SOCKET closesocket
#else
    #include <arpa/inet.h>
    #include <fcntl.h>
    #include <netinet/in.h>
    #include <sys/socket.h>
    #include <unistd.h>
    using SocketHandle = int;
    #define INVALID_SOCK -1
    #define CLOSE_SOCKET close
#endif

TcpServer::TcpServer(int port, Game& game)
    : port(port), game(game), running(false) {
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif
}

TcpServer::~TcpServer() {
    stop();
#ifdef _WIN32
    WSACleanup();
#endif
}

void TcpServer::start() {
    if (running.load()) return;
    running.store(true);
    serverThread = std::thread(&TcpServer::serverLoop, this);
}

void TcpServer::stop() {
    running.store(false);
    if (serverThread.joinable()) {
        serverThread.join();
    }
}

void TcpServer::handleCommand(const std::string& rawCmd) {
    std::istringstream iss(rawCmd);
    std::string action;
    iss >> action;

    if (action == "START_WAVE") {
        game.startNextWave();
    } else if (action == "REPAIR_FORTRESS") {
        game.repairFortress();
    } else if (action == "UPGRADE") {
        int r, c;
        if (iss >> r >> c) game.upgradeAt(r, c);
    } else if (action == "BUILD") {
        std::string typeStr;
        int r, c;
        if (iss >> typeStr >> r >> c) {
            if (typeStr == "MINE")         game.buildEntity(EntityType::MINE, r, c);
            else if (typeStr == "FOOTMAN") game.buildEntity(EntityType::FOOTMAN, r, c);
            else if (typeStr == "ARCHER")  game.buildEntity(EntityType::ARCHER, r, c);
            else if (typeStr == "CANNON")  game.buildEntity(EntityType::CANNON, r, c);
        }
    } else if (action == "SPEED") {
        double mult;
        if (iss >> mult) game.setSpeed(mult);

    } else if (action == "QUIT") {
        std::cout << "[TcpServer] QUIT received from client.\n";
        running.store(false);
    }
}

void TcpServer::serverLoop() {
    SocketHandle listenSock = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSock == INVALID_SOCK) {
        std::cerr << "[TcpServer] Failed to create socket.\n";
        return;
    }

    int opt = 1;
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(listenSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "[TcpServer] Bind failed on port " << port << "\n";
        CLOSE_SOCKET(listenSock);
        return;
    }

    listen(listenSock, 1);
    std::cout << "[TcpServer] Listening on 127.0.0.1:" << port << " ...\n";

    // Set non-blocking accept so stop() never hangs
#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(listenSock, FIONBIO, &mode);
#else
    fcntl(listenSock, F_SETFL, O_NONBLOCK);
#endif

    while (running.load()) {
        SocketHandle clientSock = accept(listenSock, nullptr, nullptr);
        if (clientSock == INVALID_SOCK) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        std::cout << "[TcpServer] Java client connected!\n";
#ifdef _WIN32
        u_long clientMode = 1;
        ioctlsocket(clientSock, FIONBIO, &clientMode);
#else
        fcntl(clientSock, F_SETFL, O_NONBLOCK);
#endif

        std::string recvBuffer;
        char temp[512];

        while (running.load()) {
            // 1. Read incoming commands from Java
            int bytes = recv(clientSock, temp, sizeof(temp) - 1, 0);
            if (bytes > 0) {
                temp[bytes] = '\0';
                recvBuffer += temp;
                size_t pos;
                while ((pos = recvBuffer.find('\n')) != std::string::npos) {
                    std::string line = recvBuffer.substr(0, pos);
                    if (!line.empty() && line.back() == '\r') line.pop_back();
                    handleCommand(line);
                    recvBuffer.erase(0, pos + 1);
                }
            } else if (bytes == 0) {
                std::cout << "[TcpServer] Client disconnected.\n";
                break;
            }

            // 2. Send world snapshot (~20 ticks/sec)
            std::string snap = game.getSnapshot();
            int sent = send(clientSock, snap.c_str(), static_cast<int>(snap.size()), 0);
            if (sent < 0) {
                // Ignore transient non-blocking EWOULDBLOCK; disconnect handled on next recv==0
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        CLOSE_SOCKET(clientSock);
    }

    CLOSE_SOCKET(listenSock);
}
