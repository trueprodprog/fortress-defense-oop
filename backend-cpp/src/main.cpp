#include "Game.hpp"
#include "TcpServer.hpp"
#include <atomic>
#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

int main() {
    std::cout << "=== Ironhold Siege C++ Backend ===\n";
    std::cout << "Console Admin Commands: START | GOLD <amt> | SKIP | SPAWN <GRUNT|WOLF|ARCHER> <r> <c> | INSPECT <r> <c> | STATUS | QUIT\n";

    Game game;
    TcpServer server(5050, game);
    server.start();

    std::atomic<bool> appRunning(true);

    // Fixed-timestep simulation thread (20 Hz)
    std::thread simThread([&]() {
        auto lastTime = std::chrono::steady_clock::now();
        while (appRunning.load() && server.isRunning()) {
            auto now = std::chrono::steady_clock::now();
            double dt = std::chrono::duration<double>(now - lastTime).count();
            lastTime = now;

            game.update(dt);
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        appRunning.store(false);
    });

    // Console admin CLI (fulfills "console app has more functionalities than GUI")
    std::string line;
    while (appRunning.load() && std::getline(std::cin, line)) {
        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "QUIT") {
            appRunning.store(false);
            break;
        } else if (cmd == "START") {
            game.startNextWave();
        } else if (cmd == "GOLD") {
            int amt = 100;
            iss >> amt;
            game.addGold(amt);
            std::cout << "[Admin] Added " << amt << " gold.\n";
        } else if (cmd == "SKIP") {
            game.skipWave();
        } else if (cmd == "SPAWN") {
            std::string t;
            int r = 10, c = 2;
            iss >> t >> r >> c;
            EntityType et = (t == "WOLF") ? EntityType::WOLF_RIDER
                          : (t == "ARCHER") ? EntityType::ORC_ARCHER
                          : EntityType::GRUNT;
            game.forceSpawn(et, r, c);
            std::cout << "[Admin] Spawned enemy at (" << r << "," << c << ").\n";
        } else if (cmd == "INSPECT") {
            int r = 0, c = 0;
            iss >> r >> c;
            std::cout << "[Admin] " << game.inspectTile(r, c) << "\n";
        } else if (cmd == "STATUS") {
            std::cout << game.getSnapshot();
        }
    }

    appRunning.store(false);
    server.stop();
    if (simThread.joinable()) simThread.join();

    std::cout << "[Main] Clean shutdown complete.\n";
    return 0;
}