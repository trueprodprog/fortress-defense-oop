# Project Specification: Ironhold Siege (2D Fortress Defense)

## 1. Overview & Architecture
- **Genre:** 2D Grid-Based Fortress Wave-Survival Game (20 Waves)
- **Backend (C++):** Authoritative game loop, physics/movement, wave spawning, economy, file I/O (`<fstream>`), and local TCP socket server (`127.0.0.1:5000`).
- **Frontend (Java):** Cross-platform desktop GUI (Windows & macOS) rendering the 2D grid, HUD, and handling player input over TCP sockets.
- **Console vs. GUI Requirement:**
  - **C++ Console Mode:** Includes full simulation plus administrative/debug commands (`SKIP_WAVE`, `ADD_GOLD`, `SPAWN_UNIT`, `INSPECT_TILE`, `EXPORT_REPORT`).
  - **Java GUI Mode:** Exposes standard player gameplay controls (`START_WAVE`, `BUILD`, `UPGRADE`, `REPAIR_FORTRESS`, `QUIT`).

---

## 2. Scope: MVP vs. Full Product

### Phase 1: MVP (Target: Mid-December)
- **Map & Base:** `30 x 40` tile grid with a `5x5` Fortress (Levels 1–5 upgrades + repair) and `2x2` destructible Gold Mines.
- **Core Roster (3 Enemies, 3 Defenders):**
  - *Enemies:* Orc Grunt, Orc Wolf-Rider, Orc Archer.
  - *Defenders:* Militia Footman, Archer, Bombard Cannon.
- **Core Loop:** Load 20 waves from `waves.txt`, pathfind/move toward nearest Mine or Fortress, combat resolution, win/loss states, and clean exit (`QUIT`).

### Phase 2: Full Product (Target: Early January)
- **Expanded Roster:** Add Orc Warlord (Warrior), Orc Chieftain (Hero Boss on Waves 10 & 20), Watchtower (fortified ranged), and Royal Knight (heavy melee).
- **Polish & Quality:** Post-game battle summary export, projectile rendering, unit health bars, and unit tests (GoogleTest/Catch2 in C++ and JUnit in Java).

---

## 3. Map & Base Mechanics (`30 x 40` Grid)
- **Dimensions:** `30` rows (`0–29`) by `40` columns (`0–39`).
- **Enemy Spawn Zone:** Left edge (`col = 0`, rows `2–27`).
- **The Fortress (`5 x 5` tiles):** Located on the right side (`rows 12–16`, `cols 33–37`). Defeat occurs if Fortress HP reaches `0`.
  - **Fortress Upgrades (Levels 1 → 5):** Increases Max HP and grants nearby defenders `+5%` armor per level.
    - Level 1: `500 HP` (Starting)
    - Level 2: `800 HP` — Cost: `150 Gold`
    - Level 3: `1200 HP` — Cost: `300 Gold`
    - Level 4: `1700 HP` — Cost: `500 Gold`
    - Level 5: `2500 HP` — Cost: `800 Gold`
  - **Fortress Repair:** Restores `100 HP` for `80 Gold` (high cost encourages defending mines and chokepoints rather than spamming repairs).
- **Gold Mines (`2 x 2` tiles):**
  - **Stats:** `200 HP` | Build Cost: `100 Gold` | Income: `+15 Gold` every `3.0s` during active waves (plus `+50 Gold` wave-clear bonus).
  - **Tactical Role:** Enemies prioritize nearby Gold Mines before attacking the Fortress. Destroying a mine cuts player income mid-wave.

---

## 4. Units & Economy Balance

### Defenders (Player Units — `1 x 1` tile)
| Unit Name | Role | Cost | HP | Damage | Range | Attack Speed | Special / Notes |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Militia Footman** | Basic Melee Blocker | `40g` | `120` | `12` | `1` (Melee) | `1.0s` | Cheap early-wave frontline unit. |
| **Archer** | Ranged DPS | `70g` | `70` | `18` | `6` tiles | `1.2s` | High single-target damage; low HP. |
| **Watchtower** | Fortified Ranged | `110g` | `250` | `22` | `8` tiles | `1.5s` | High HP static defense; immune to knockback. |
| **Bombard Cannon** | AoE Artillery | `150g` | `90` | `35` (AoE) | `7` tiles | `2.8s` | Deals splash damage in a `1.5`-tile radius. |
| **Royal Knight** | Heavy Elite Melee | `180g` | `320` | `30` | `1` (Melee) | `1.1s` | Heavy armor (reduces incoming physical damage by `25%`). |

- **Defender Upgrades:** Each defender can be upgraded up to **Level 3** for `50%` of its base cost per level, increasing HP and Damage by `+30%` per level.

### Enemies (Orc Horde — `1 x 1` tile)
| Enemy Name | Archetype | HP | Speed | Damage | Bounty | Target Priority / Behavior |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Orc Grunt** | Basic Slow Orc | `80` | `1.0` tiles/s | `10` | `8g` | Moves toward nearest Mine, Defender, or Fortress. |
| **Orc Wolf-Rider** | Orc on Horse | `65` | `2.6` tiles/s | `14` | `12g` | Fast flanker; prioritizes `2x2` Gold Mines first. |
| **Orc Archer** | Ranged Orc | `60` | `1.3` tiles/s | `12` | `10g` | Stops at range `5` to shoot defenders and mines. |
| **Orc Warlord** | Warrior Orc | `220` | `1.1` tiles/s | `25` | `22g` | Heavy armored bruiser; spawns from Wave 6+. |
| **Orc Chieftain** | Hero Orc (Boss) | `950` | `0.9` tiles/s | `60` | `100g` | Spawns on Waves 10 & 20; buffs nearby Orc speed by `+20%`. |

### Starting Resources & Wave Progression (20 Waves)
- **Starting State:** `250 Gold` and `1` pre-built Gold Mine on the map.
- **Wave Structure (`waves.txt`):**
  - **Waves 1–5:** Orc Grunts and Wolf-Riders.
  - **Waves 6–10:** Introduces Orc Archers and Warlords; **Wave 10** features an Orc Chieftain boss.
  - **Waves 11–19:** Multi-lane mixed assaults.
  - **Wave 20 (Final Siege):** Double Orc Chieftain assault with Warlord and Wolf-Rider escorts.

---

## 5. C++ <-> Java TCP Socket Protocol (`127.0.0.1:5000`)
All messages are UTF-8 plain text delimited by `\n`.

### Java GUI -> C++ Server (Player Commands)
- `START_WAVE` — Starts the next enemy wave.
- `BUILD <ENTITY> <ROW> <COL>` — Places a defender or `2x2` mine (e.g., `BUILD MINE 10 25`, `BUILD KNIGHT 14 30`).
- `UPGRADE <ROW> <COL>` — Upgrades the Fortress or a defender at `(ROW, COL)`.
- `REPAIR_FORTRESS` — Spends `80g` to restore `100 HP` to the Fortress.
- `QUIT` — Cleanly stops the game loop, runs destructors, and closes sockets.

### C++ Server -> Java GUI (World Snapshot, 20 ticks/sec)
- `META|wave:4|maxWaves:20|gold:310|fortressHp:720|fortressMaxHp:800|fortressLvl:2|status:RUNNING`
- `MINE|id:1|row:8|col:28|hp:185|maxHp:200`
- `UNIT|id:12|team:DEFENDER|type:KNIGHT|row:14.0|col:31.0|hp:290|lvl:1`
- `UNIT|id:45|team:ENEMY|type:WOLF_RIDER|row:9.4|col:18.2|hp:65|lvl:1`
- `PROJ|type:CANNONBALL|row:12.1|col:22.5`
- `EVENT|MSG:Gold Mine #1 is under attack!`
- `END_TICK`

---

## 6. Persistence Files
- **`backend-cpp/data/waves.txt`:** Wave spawn definitions (`<wave_num> <enemy_type> <count> <spawn_interval_sec>`).
- **`backend-cpp/data/highscores.txt`:** Saved match results (waves survived, gold earned, enemies defeated).
- **`frontend-java/config/settings.cfg`:** Saved user preferences (window size, player name, sound enabled).
