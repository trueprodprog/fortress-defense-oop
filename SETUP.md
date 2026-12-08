# Ironhold Siege — Team Setup, Build & Run Guide

**Ironhold Siege** is a 2D Fortress Wave-Survival game split into two independent processes that communicate locally over TCP (`127.0.0.1:5050`):
1. **C++ Backend (`backend-cpp/`):** Authoritative game simulation, wave spawning, economy, file I/O, and TCP socket server.
2. **Java Frontend (`frontend-java/`):** Cross-platform Swing desktop GUI that renders the `30x40` grid and sends player actions.

> **Important:** Always start the **C++ Backend first**, then launch the **Java Frontend** in a second terminal window.

---

## 1. Prerequisites

Make sure you have the following installed and available in your terminal (`PATH`):
* **C++17 Compiler & CMake (`3.16+`):**
  * **macOS:** Xcode Command Line Tools (`xcode-select --install`) + CMake (`brew install cmake`)
  * **Windows:** Visual Studio Build Tools (MSVC) or MinGW-w64 + CMake
* **Java Development Kit (`JDK 11+`):** Verify with `java -version` and `javac -version`

---

## 2. Project Structure

```text
fortress-defense-oop/
├── backend-cpp/
│   ├── CMakeLists.txt
│   ├── data/
│   │   ├── waves.txt          # Wave definitions (loaded at startup)
│   │   └── highscores.txt     # Auto-generated match results
│   ├── include/               # C++ headers (.hpp)
│   └── src/                   # C++ implementation (.cpp)
├── frontend-java/
│   ├── config/
│   │   └── settings.cfg       # Host, port (5050), player name, tile size
│   └── src/ironhold/          # Java GUI & TCP client source files (.java)
├── SPEC.md
└── README.md
```

---

## 3. Step 1 — Build & Start the C++ Backend (Terminal 1)

Open a terminal in the repository root (`fortress-defense-oop/`).

### macOS (Terminal / zsh)
```bash
cd backend-cpp
mkdir -p build && cd build
cmake ..
cmake --build .
cd ..
./build/ironhold_server
```

### Windows (PowerShell / Command Prompt)
```powershell
cd backend-cpp
mkdir build
cd build
cmake ..
cmake --build . --config Release
cd ..
.\build\Release\ironhold_server.exe
```
*(Note: If you use MinGW instead of MSVC on Windows, omit `--config Release` and run `.\build\ironhold_server.exe`.)*

### Confirm Server is Ready
Keep Terminal 1 running. You should see:
```text
=== Ironhold Siege C++ Backend ===
Console Admin Commands: START | GOLD <amt> | SKIP | SPAWN <GRUNT|WOLF|ARCHER> <r> <c> | INSPECT <r> <c> | STATUS | QUIT
[TcpServer] Listening on 127.0.0.1:5050 ...
```
*(Always launch the binary from inside `backend-cpp/` so `data/waves.txt` resolves correctly.)*

---

## 4. Step 2 — Compile & Launch the Java Frontend (Terminal 2)

Leave Terminal 1 running and open a **second terminal window** in the repository root.

### macOS (Terminal / zsh)
```bash
cd frontend-java
mkdir -p out
javac -d out src/ironhold/*.java
java -cp out ironhold.Main
```

### Windows (PowerShell / Command Prompt)
```powershell
cd frontend-java
mkdir out
javac -d out src\ironhold\*.java
java -cp out ironhold.Main
```

*(Always run `java -cp out ironhold.Main` from inside `frontend-java/` so `config/settings.cfg` loads properly.)*

---

## 5. Controls & Commands

### Java GUI Controls
* **Build Units / Mines:** Select **Footman (40g)**, **Archer (70g)**, **Cannon (150g)**, or **Gold Mine (100g)** on the bottom toolbar, then click any valid tile (`col >= 3`) on the grid.
* **Upgrade / Repair:** Select **Upgrade Tile** and click a defender or the Fortress to level it up, or click **Repair Fortress (80g)** to restore `100 HP`.
* **Wave & Speed Controls:** Click **Start Next Wave** at the top to launch enemies, and switch simulation speed between `0.2x`, `1x`, `2x`, `5x`, and `10x`.
* **Exit:** Click **Quit** (or close the window) to cleanly close sockets and stop the server.

### C++ Console Admin Commands (Terminal 1)
You can type debug/admin commands directly into the C++ server terminal while the game runs:
* `START` — Start the next wave
* `GOLD <amount>` — Add gold (e.g., `GOLD 500`)
* `SKIP` — Clear all active enemies and end the current wave
* `SPAWN <GRUNT|WOLF|ARCHER> <row> <col>` — Spawn an enemy at `(row, col)`
* `INSPECT <row> <col>` — Print serialized data of the entity on `(row, col)`
* `STATUS` — Print the full world snapshot
* `QUIT` — Shut down the server cleanly

---

## 6. Troubleshooting

* **`[FileManager] Warning: Could not open data/waves.txt`:** You ran the server from `build/` instead of `backend-cpp/`. `cd` back into `backend-cpp/` and run `./build/ironhold_server` (or set the working directory to `backend-cpp/` in your IDE).
* **`[TcpServer] Bind failed on port 5050`:** Another instance of `ironhold_server` is still running, or another program is using port `5050`. Stop the old process or update the port in both `backend-cpp/src/main.cpp` and `frontend-java/config/settings.cfg`.
* **Java `Connection Error` popup:** The C++ backend is not running yet. Start `ironhold_server` first, then launch `ironhold.Main`.
