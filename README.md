# The Last Train

**CS-1002: Programming Fundamentals (AI & DS) - Semester Project (FA26)**
Team: 26i-0082, 26i-0076

A console-based rescue puzzle written in C++17 using only primitive procedural programming (`int`, `char`, `bool` and multi-dimensional arrays). There are **no structs, no classes and no OOP**.

---

## 1. Story and Goals

You are trapped in a 5-floor building. A train is leaving from the top floor. To win you must:

1. **Rescue the injured passenger**
2. **Secure the cat**
3. **Board the train**

Every move costs **Energy** and **Time**. If either reaches 0 before you board, you lose.

---

## 2. Building and Symbols

The map is read from `data/building.txt`. Rooms are written `F<floor>-R<room>` (floors 1-5, rooms 1-4).

| Symbol | Meaning | Symbol | Object |
|---|---|---|---|
| `D` | Ordinary door | `<` | Master Key |
| `W` | Window | `)` | Energy Pack |
| `L` | Locked door (needs Master Key) | `\` | Emergency Toolkit |
| `#` | Solid wall | `4` `2` `7` | Clue digits |
| `S1` `S2` `S3` | Stairs (F1-F2, F2-F3, F4-F5) | `*` | Fuse |
| `L1` | Lift 1 (floors 1 and 2) | `;` | Control Panel |
| `L2` | Lift 2 (floors 2, 4 and 5) | `(` | Lift Pass |
| `~` | Cat | `!` | Passenger |
| `%` | Medical Kit | `$` | Emergency Access Card |
| `^` | Cabinet / Train Key | `@` | Cat Carrier |
| `&` | Observation Token | | |

Collected objects disappear from the map. Static ones (cat, passenger, control panel) stay.

---

## 3. How to Play

### Commands

| Command | What it does |
|---|---|
| `move <floor> <room>` | Move to a directly connected room, e.g. `move 2 1` |
| `inspect` | Search the room; reveals clue digits |
| `collect <symbol>` | Pick up an item in the room, e.g. `collect <` |
| `use <symbol>` | Use an item, e.g. `use %` |
| `unlock <code>` | Try the cabinet code in F5-R1 |
| `map` | Show the live building map and legend |
| `objectives` | Show the objectives checklist |
| `save` / `load` | Save to / load from `out/savegame.txt` |
| `help` | Show the command list |
| `quit` | Save and exit |

Invalid actions print a message and cost nothing. After every command you see the command's message, then **STATUS**, then the command list.

### Winning steps

1. **Passenger (F4-R1):** collect the Medical Kit `%` from F4-R2, then `use %` in F4-R1.
2. **Cat (F3-R3):** collect the Cat Carrier `@` from F5-R3, then `use @` in F3-R3.
3. **Train (F5-R2):** inspect F3-R2, F4-R3 and F5-R1 for the three clue digits. In F5-R1 type `unlock` with the code (lowest floor first) to get the Train Key. Once the passenger and cat are safe, go to F5-R2 and `use ^` to board.

### Special rules

- The door between **F3-R1 and F3-R2** is locked. The Master Key (F1-R2) opens it automatically when you walk through, at the cost of one item use.
- **Lift 1** joins floors 1 and 2 (rooms 2 and 3) and always works.
- **Lift 2 is broken.** It only stops in room 4 of floors 2, 4 and 5. To fix it, collect the Fuse (F3-R2) and `use *` at the Control Panel in F3-R4. After that you also need the Lift Pass (F3-R4) to ride it.
- Before the repair, the Emergency Access Card (F4-R2) gives **3 emergency trips** on Lift 2. You start with 0 trips.
- Inventory holds at most **10** items.
- The game **autosaves after every command**.

---

## 4. Costs, Bonuses and Scoring

Values come from `include/config.h`. Start: **Energy 100, Time 50, Score 0**. Energy and Time are clamped to 0-100.

| Action | Energy | Time |
|---|---|---|
| Move (door / stairs) | -2 | -1 |
| Move (window) | -3 | -2 |
| Move (lift) | -4 | -3 |
| Inspect | -1 | -1 |
| Pick up an item | -1 | -1 |
| Use an item (also crossing the locked door) | -1 | -1 |

Energy Packs (+25 Energy), Emergency Toolkits (+15 Energy) and Observation Tokens (+15 Time) are used on collection and cost nothing.

| Event | Score |
|---|---|
| Master Key collected | +10 |
| Each clue digit found | +10 |
| Fuse installed | +20 |
| Lift Pass collected | +20 |
| Cabinet unlocked | +30 |
| Train Key obtained | +10 |
| Passenger rescued | +100 |
| Cat secured | +100 |
| Train prepared | +100 |
| Mission victory | +100 |

The route is tight: the budget is small, so plan your path. A winning route exists that starts in **F5-R4**.

---

## 5. Project Structure

```
PF_Project/
|-- CMakeLists.txt
|-- README.md
|-- data/
|   |-- building.txt         map, symbols and object positions
|   `-- initial-state.txt    starting values
|-- include/                 headers (signatures only)
|   |-- config.h  state.h  util.h  level.h  simulator.h
|   `-- physics.h  switches.h  logger.h  viewer_iface.h
|-- src/core/
|   |-- main_core.cpp        entry point and state variables
|   |-- level.cpp            file loading, room validation, entity names
|   |-- simulator.cpp        game loop and command handlers
|   |-- physics.cpp          connections, traversal, resources, inventory
|   |-- switches.cpp         lifts, locked door, fuse, cabinet code
|   |-- viewer_iface_core.cpp  console rendering
|   |-- logger.cpp           save, load and summary report
|   `-- util.cpp             small helper functions
`-- out/
    |-- savegame.txt         written after every command
    `-- game_summary.txt     written when the game ends
```

### Module responsibilities

| Module | Role |
|---|---|
| `main_core.cpp` | Declares all game state, loads data, starts `runSimulation` |
| `level.cpp` | `loadBuildingMap`, `loadInitialState`, `validateStartingRoom`, `getEntityName` |
| `simulator.cpp` | `runSimulation` loop; `handleMove`, `handleInspect`, `handleCollect`, `handleUse`, `handleUnlockCabinet`, `checkEndConditions` |
| `physics.cpp` | `isDirectlyConnected`, `canTraverse`, `applyResourceDelta`, `applyScoreDelta`, `hasItem`, `addItem`, `removeItem` |
| `switches.cpp` | `canUseLift1`, `canUseLift2`, `unlockFloor3Door`, `installFuseControlPanel`, `verifyCabinetCode` |
| `viewer_iface_core.cpp` | Dashboard, room contents, live map, objectives checklist |
| `logger.cpp` | `saveGameStateToFile`, `loadGameStateFromFile`, `writeGameSummaryReport` |

### Data representation (no structs)

- Rooms are addressed as `[floor][room]`, **0-based** inside the code (the player types 1-based numbers).
- `horizontalConn[floor][room]` holds the connection between room `r` and `r+1`.
- `roomEntities[floor][room][i]` and `entityCounts[floor][room]` hold the objects in each room.
- `inventory[]` with `inventoryCount`, and `objectives[]` as a boolean array.

---

## 6. Build and Run

Always run the program from the **project root**, because it opens `data/building.txt` by a relative path. Create an empty `out/` folder if it does not exist.

**g++ (any OS):**
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train          # Windows: .\last_train.exe
```

**CMake (VS Code / Windows):**
1. `Ctrl+Shift+P` -> **CMake: Delete Cache and Reconfigure**, pick the GCC / MinGW kit.
2. `Ctrl+Shift+P` -> **CMake: Build** (or press `F7` if it is bound to CMake Build).
3. In a terminal at the project root run `.\build\last_train.exe`.

Do not use "Run Code" or "build active file" on a single `.cpp`; it will not link.

If CMake warns about a long path, move the project to a shorter folder such as `E:\PF_Project`.

---

## 7. Save Files

- `out/savegame.txt` - written after every command and by `save` / `quit`; read by `load`.
- `out/game_summary.txt` - written when the game ends, with the final score, remaining Energy and Time, objectives and the result (`VICTORY` or `DEFEAT`).

---

## 8. Testing Summary

- **Victory:** a full playthrough starting in F5-R4 ends with `VICTORY`.
- **Defeat:** running out of Energy or Time ends the game with `DEFEAT`.
- **Invalid input:** bad starting rooms, unknown commands, missing arguments, moves with no passage, collecting or using absent items, a locked door without the key, Lift 2 without trips or repair, a wrong cabinet code and boarding too early are all rejected without penalty.
- **Save / load:** both work, and the game never crashed in testing.

---

## 9. Constraints

- Only primitive types and arrays; no structs, classes or STL containers.
- Header files contain function signatures only.
- Documentation diagrams: `Project_Diagram.png`, `Flowchart.png`, `ConsoleUI.png`.

## 10. License

See `LICENSE`.