#pragma once

#include "Game.hpp"
#include <atomic>
#include <string>
#include <thread>

class TcpServer {
private:
    int port;
    Game& game;
    std::atomic<bool> running;
    std::thread serverThread;

    void serverLoop();
    void handleCommand(const std::string& cmd);

public:
    TcpServer(int port, Game& game);
    ~TcpServer();

    void start();
    void stop();
    bool isRunning() const { return running.load(); }
};
