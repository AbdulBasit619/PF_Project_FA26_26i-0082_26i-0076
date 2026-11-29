#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "level.h"
#include "viewer_iface.h"
#include "util.h"

#include <iostream>
#include <fstream>

using namespace std;

// Modular simulation loop using primitive variables

void renderBuildingMap(const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]);

const char SAVE_FILE[] = "./out/savegame.txt";
const char SUMMARY_FILE[] = "./out/game_summary.txt";

int findEntity(const char entities[MAX_ENTITIES_PER_ROOM], int count, char symbol)
{
    for (int i = 0; i < count && i < MAX_ENTITIES_PER_ROOM; i++)
    {
        if (entities[i] == symbol)
        {
            return i;
        }
    }

    return -1;
}

void removeEntityAt(char entities[MAX_ENTITIES_PER_ROOM], int &count, int index)
{
    for (int i = index; i < count - 1; i++)
    {
        entities[i] = entities[i + 1];
    }

    count--;
}

bool isValidRoom(int floor, int room)
{
    return floor >= 0 && floor < NUM_FLOORS && room >= 0 && room < ROOMS_PER_FLOOR;
}

int nextToken(const char line[], int &pos, char out[], int maxLen)
{
    while (line[pos] == ' ' || line[pos] == '\t')
    {
        pos++;
    }

    int len = 0;

    while (line[pos] != '\0' && line[pos] != ' ' && line[pos] != '\t')
    {
        if (len < maxLen - 1)
        {
            out[len] = line[pos];
            len++;
        }

        pos++;
    }

    out[len] = '\0';
    return len;
}

bool parseInt(const char text[], int &value)
{
    if (text[0] == '\0')
    {
        return false;
    }

    value = 0;

    for (int i = 0; text[i] != '\0'; i++)
    {
        if (text[i] < '0' || text[i] > '9' || i > 5)
        {
            return false;
        }

        value = value * 10 + (text[i] - '0');
    }

    return true;
}

void printObjectLegend()
{
    ifstream fin("data/building.txt");
    char text[MAX_LINE_LEN];
    bool legendStarted = false;

    while (fin.getline(text, MAX_LINE_LEN))
    {
        trimWhitespace(text);

        if (text[0] == 'O' && text[1] == 'B')
        {
            legendStarted = true;
        }

        if (legendStarted)
        {
            cout << text << endl;
        }
    }
}

void printInstructions()
{
    cout << "HOW TO PLAY:" << endl;
    cout << "  Walk around the 5-floor building with 'move <floor> <room>'. Every step costs Energy and Time." << endl;
    cout << "  If either one reaches 0, you lose. Energy Packs, Toolkits and Tokens give some back." << endl;
    cout << "  Use 'inspect' to look for clues, 'collect <symbol>' to pick things up, 'use <symbol>' to use them." << endl;
    cout << "  The symbols you need are listed in the OBJECTS list below." << endl;
    cout << endl;
    cout << "  1. PASSENGER (!) is hurt in F4-R1. Take the Medical Kit (%) from F4-R2, then 'use %' in F4-R1." << endl;
    cout << "  2. CAT (~) is in F3-R3. Take the Cat Carrier (@) from F5-R3, then 'use @' in F3-R3." << endl;
    cout << "  3. TRAIN is in F5-R2. You need the Train Key, which is locked in the cabinet (^) in F5-R1." << endl;
    cout << "     Inspect F3-R2, F4-R4 and F5-R1 to find 3 clue digits. In F5-R1 type 'unlock' and the 3 digits," << endl;
    cout << "     lowest floor first. Then, with the passenger and cat safe, go to F5-R2 and 'use ^' to board." << endl;
    cout << endl;
    cout << "  TIPS AND RULES:" << endl;
    cout << "  - The door between F3-R1 and F3-R2 is locked. Get the Master Key (<) from F1-R2 first." << endl;
    cout << "  - Lift 1 joins floors 1 and 2 (rooms 2 and 3) and works from the start." << endl;
    cout << "  - Lift 2 is BROKEN. It stops at room 4 on floors 2, 4 and 5 only (not floor 3)." << endl;
    cout << "    To fix it, collect the Fuse (*) from F3-R2 and 'use *' at the Control Panel (;) in F3-R4." << endl;
    cout << "    After fixing it, you also need the Lift Pass (() from F3-R4 to ride it." << endl;
    cout << "    Until then, the Emergency Access Card ($) from F4-R2 gives you 3 emergency rides." << endl;
    cout << "  - You can carry at most " << MAX_INVENTORY_CAPACITY << " items. The game saves after every command." << endl;
    cout << endl;
}

void printHelp()
{
    cout << "Commands:" << endl;
    cout << "  move <floor> <room>   (e.g. move 2 1)" << endl;
    cout << "  inspect" << endl;
    cout << "  collect <symbol>" << endl;
    cout << "  use <symbol>" << endl;
    cout << "  unlock <code>" << endl;
    cout << "  map | objectives | save | load | help | quit" << endl;
}

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int &currentFloor, int &currentRoom,
                       int &energy, int &time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int &emergencyTripsLeft, bool lift2Operational)
{
    if (!isValidRoom(targetFloor, targetRoom))
    {
        cout << "Invalid room." << endl;
        return false;
    }

    char connType;

    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, connType))
    {
        cout << "No direct passage to that room." << endl;
        return false;
    }

    if (connType == '1' && !canUseLift1(currentFloor, targetFloor))
    {
        cout << "Lift 1 cannot be used for that trip." << endl;
        return false;
    }

    if (connType == '2' && !canUseLift2(currentFloor, targetFloor, lift2Operational, emergencyTripsLeft))
    {
        cout << "Lift 2 cannot be used for that trip." << endl;
        return false;
    }

    if (!canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational))
    {
        if (connType == CONN_LOCKED_DOOR)
        {
            cout << "The door is locked. You need the Master Key." << endl;
        }
        else
        {
            cout << "Lift 2 requires the Lift Pass." << endl;
        }

        return false;
    }

    int deltaEnergy = COST_MOVE_ORDINARY_ENERGY;
    int deltaTime = COST_MOVE_ORDINARY_TIME;

    if (connType == CONN_WINDOW)
    {
        deltaEnergy = COST_MOVE_WINDOW_ENERGY;
        deltaTime = COST_MOVE_WINDOW_TIME;
    }
    else if (connType == '1' || connType == '2')
    {
        deltaEnergy = COST_MOVE_LIFT_ENERGY;
        deltaTime = COST_MOVE_LIFT_TIME;
    }

    if (connType == '2' && !lift2Operational)
    {
        emergencyTripsLeft--;
        cout << "Emergency trip used. Trips left: " << emergencyTripsLeft << endl;
    }

    applyResourceDelta(energy, time, deltaEnergy, deltaTime);
    currentFloor = targetFloor;
    currentRoom = targetRoom;

    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int &energy, int &time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int &score)
{
    if (!isValidRoom(currentFloor, currentRoom) || entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM)
    {
        return false;
    }

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    for (int i = 0; i < entityCount; i++)
    {
        char symbol = roomEntities[currentFloor][currentRoom][i];
        int clueIndex = -1;

        if (symbol == ENT_CLUE_4)
        {
            clueIndex = OBJ_CLUE_4;
        }
        else if (symbol == ENT_CLUE_2)
        {
            clueIndex = OBJ_CLUE_2;
        }
        else if (symbol == ENT_CLUE_7)
        {
            clueIndex = OBJ_CLUE_7;
        }

        if (clueIndex != -1 && !objectives[clueIndex])
        {
            objectives[clueIndex] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "Clue digit " << symbol << " discovered!" << endl;
        }
    }

    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int &energy, int &time, int &score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int &entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount,
                          bool objectives[NUM_OBJECTIVES])
{
    if (!isValidRoom(currentFloor, currentRoom) || entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM)
    {
        return false;
    }

    int index = findEntity(roomEntities[currentFloor][currentRoom], entityCount, itemSymbol);

    if (index == -1)
    {
        cout << "That item is not in this room." << endl;
        return false;
    }

    if (itemSymbol == ENT_ENERGY_PACK || itemSymbol == ENT_EMERGENCY_TOOLKIT || itemSymbol == ENT_OBSERVATION_TOKEN)
    {
        if (itemSymbol == ENT_ENERGY_PACK)
        {
            applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        }
        else if (itemSymbol == ENT_EMERGENCY_TOOLKIT)
        {
            applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        }
        else
        {
            applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        }

        removeEntityAt(roomEntities[currentFloor][currentRoom], entityCount, index);
        cout << "Collected and used " << itemSymbol << endl;
        return true;
    }

    if (itemSymbol != ENT_MASTER_KEY && itemSymbol != ENT_FUSE && itemSymbol != ENT_LIFT_PASS &&
        itemSymbol != ENT_MEDICAL_KIT && itemSymbol != ENT_EMERGENCY_CARD && itemSymbol != ENT_CAT_CARRIER)
    {
        cout << "That cannot be collected." << endl;
        return false;
    }

    if (!addItem(inventory, inventoryCount, itemSymbol))
    {
        cout << "Inventory is full." << endl;
        return false;
    }

    removeEntityAt(roomEntities[currentFloor][currentRoom], entityCount, index);
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    if (itemSymbol == ENT_MASTER_KEY)
    {
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
    }
    else if (itemSymbol == ENT_FUSE)
    {
        objectives[OBJ_FUSE_COLLECTED] = true;
    }
    else if (itemSymbol == ENT_LIFT_PASS)
    {
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);
    }
    else if (itemSymbol == ENT_CAT_CARRIER)
    {
        objectives[OBJ_CAT_CARRIER] = true;
    }

    cout << "Collected " << itemSymbol << endl;
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int &energy, int &time, int &score,
                      char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount,
                      bool objectives[NUM_OBJECTIVES])
{
    bool success = false;

    if (itemSymbol == ENT_MEDICAL_KIT)
    {
        if (currentFloor == 3 && currentRoom == 0 && !objectives[OBJ_PASSENGER_RESCUED] &&
            hasItem(inventory, inventoryCount, ENT_MEDICAL_KIT))
        {
            removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
            objectives[OBJ_PASSENGER_RESCUED] = true;
            applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
            cout << "The passenger has been rescued!" << endl;
            success = true;
        }
    }
    else if (itemSymbol == ENT_CAT_CARRIER)
    {
        if (currentFloor == 2 && currentRoom == 2 && !objectives[OBJ_CAT_SECURED] &&
            hasItem(inventory, inventoryCount, ENT_CAT_CARRIER))
        {
            removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
            objectives[OBJ_CAT_SECURED] = true;
            applyScoreDelta(score, SCORE_SECURE_CAT);
            cout << "The cat has been secured!" << endl;
            success = true;
        }
    }
    else if (itemSymbol == ENT_FUSE)
    {
        if (currentFloor == 2 && currentRoom == 3 && installFuseControlPanel(inventory, inventoryCount, objectives, score))
        {
            cout << "Fuse installed. Lift 2 is now active." << endl;
            success = true;
        }
    }
    else if (itemSymbol == ENT_CABINET_TRAIN_KEY)
    {
        if (currentFloor == 4 && currentRoom == 1 && objectives[OBJ_TRAIN_KEY] && objectives[OBJ_PASSENGER_RESCUED] &&
            objectives[OBJ_CAT_SECURED] && !objectives[OBJ_TRAIN_PREPARED])
        {
            objectives[OBJ_TRAIN_PREPARED] = true;
            objectives[OBJ_MISSION_WON] = true;
            applyScoreDelta(score, SCORE_PREPARE_TRAIN);
            applyScoreDelta(score, SCORE_MISSION_VICTORY);
            cout << "The train is prepared and you have boarded. Mission complete!" << endl;
            success = true;
        }
    }

    if (!success)
    {
        cout << "That cannot be used here right now." << endl;
        return false;
    }

    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    return true;
}

bool handleUnlockCabinetCommand(const char *code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int &score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int &entityCount)
{
    if (currentFloor != 4 || currentRoom != 0 || objectives[OBJ_CABINET_UNLOCKED])
    {
        cout << "There is no cabinet to unlock here." << endl;
        return false;
    }

    int index = findEntity(roomEntities[currentFloor][currentRoom], entityCount, ENT_CABINET_TRAIN_KEY);

    if (index == -1 || !verifyCabinetCode(code, objectives))
    {
        cout << "The cabinet stays locked." << endl;
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    objectives[OBJ_TRAIN_KEY] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    applyScoreDelta(score, SCORE_TRAIN_KEY);
    removeEntityAt(roomEntities[currentFloor][currentRoom], entityCount, index);
    cout << "Cabinet unlocked. You obtained the Train Key!" << endl;

    return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES])
{
    return objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED] || energy <= 0 || time <= 0;
}

void runSimulation(int &playerFloor, int &playerRoom,
                   int &energy, int &time, int &score,
                   char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int &emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    char line[MAX_LINE_LEN];
    char command[MAX_NAME_LEN];
    char arg1[MAX_NAME_LEN];
    char arg2[MAX_NAME_LEN];
    bool quit = false;
    bool startChosen = false;

    cout << "=============== THE LAST TRAIN ===============" << endl;
    cout << "GOALS:" << endl;
    cout << "  1. Rescue the injured passenger" << endl;
    cout << "  2. Secure the cat" << endl;
    cout << "  3. Board the train" << endl;
    cout << endl;
    printInstructions();
    cout << "Initial building structure:" << endl;
    renderBuildingMap(roomEntities, entityCounts);
    printObjectLegend();
    cout << "You are in F" << playerFloor + 1 << "-R" << playerRoom + 1 << endl;

    while (!startChosen)
    {
        cout << "Choose your starting room (floor 1-5, room 1-4), e.g. 1 1: ";

        if (!cin.getline(line, MAX_LINE_LEN))
        {
            return;
        }

        int startFloor;
        int startRoom;
        int pos = 0;

        nextToken(line, pos, arg1, MAX_NAME_LEN);
        nextToken(line, pos, arg2, MAX_NAME_LEN);

        if (parseInt(arg1, startFloor) && parseInt(arg2, startRoom) &&
            validateStartingRoom(startFloor, startRoom, horizontalConn))
        {
            playerFloor = startFloor - 1;
            playerRoom = startRoom - 1;
            startChosen = true;
        }
        else
        {
            cout << "Invalid starting room." << endl;
        }
    }

    printHelp();

    while (!quit && !checkEndConditions(energy, time, objectives))
    {
        renderBuildingMap(roomEntities, entityCounts);
        cout << "You are in F" << playerFloor + 1 << "-R" << playerRoom + 1 << endl;
        renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
        renderRoomDetails(playerFloor, playerRoom, roomEntities, entityCounts[playerFloor][playerRoom]);

        cout << "> ";

        if (!cin.getline(line, MAX_LINE_LEN))
        {
            break;
        }

        int pos = 0;
        int argumentCount = 0;

        if (nextToken(line, pos, command, MAX_NAME_LEN) == 0)
        {
            continue;
        }

        argumentCount = 1;

        if (nextToken(line, pos, arg1, MAX_NAME_LEN) > 0)
        {
            argumentCount = 2;

            if (nextToken(line, pos, arg2, MAX_NAME_LEN) > 0)
            {
                argumentCount = 3;
            }
        }

        int commandFloor = playerFloor;
        int commandRoom = playerRoom;

        if (stringEquals(command, "move"))
        {
            int targetFloor, targetRoom;

            if (argumentCount < 3 || !parseInt(arg1, targetFloor) || !parseInt(arg2, targetRoom))
            {
                cout << "Usage: move <floor 1-5> <room 1-4>" << endl;
                continue;
            }

            handleMoveCommand(targetFloor - 1, targetRoom - 1, playerFloor, playerRoom, energy, time, horizontalConn,
                              inventory, inventoryCount, emergencyTripsLeft, objectives[OBJ_LIFT2_ACTIVE]);
        }
        else if (stringEquals(command, "inspect"))
        {
            handleInspectCommand(commandFloor, commandRoom, energy, time, roomEntities, entityCounts[commandFloor][commandRoom], objectives, score);
        }
        else if (stringEquals(command, "collect") || stringEquals(command, "use"))
        {
            if (argumentCount < 2)
            {
                cout << "Usage: " << command << " <symbol>" << endl;
                continue;
            }

            if (stringEquals(command, "collect"))
            {
                if (handleCollectCommand(arg1[0], commandFloor, commandRoom, energy, time, score, roomEntities, entityCounts[commandFloor][commandRoom],
                                         inventory, inventoryCount, objectives) &&
                    arg1[0] == ENT_EMERGENCY_CARD)
                {
                    emergencyTripsLeft = 3;
                }
            }
            else
            {
                handleUseCommand(arg1[0], commandFloor, commandRoom, energy, time, score, inventory, inventoryCount, objectives);
            }
        }
        else if (stringEquals(command, "unlock"))
        {
            if (argumentCount < 2)
            {
                cout << "Usage: unlock <code>" << endl;
                continue;
            }

            if (handleUnlockCabinetCommand(arg1, commandFloor, commandRoom, objectives, score, roomEntities, entityCounts[commandFloor][commandRoom]))
            {
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            }
        }
        else if (stringEquals(command, "map"))
        {
            renderBuildingMap(roomEntities, entityCounts);
            cout << "You are in F" << playerFloor + 1 << "-R" << playerRoom + 1 << endl;
        }
        else if (stringEquals(command, "objectives"))
        {
            renderObjectivesChecklist(objectives);
        }
        else if (stringEquals(command, "save"))
        {
            if (saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
                                    objectives, emergencyTripsLeft, roomEntities, entityCounts))
            {
                cout << "Game saved." << endl;
            }
            else
            {
                cout << "Could not save the game." << endl;
            }
        }
        else if (stringEquals(command, "load"))
        {
            if (loadGameStateFromFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
                                      objectives, emergencyTripsLeft, roomEntities, entityCounts))
            {
                cout << "Game loaded." << endl;
            }
            else
            {
                cout << "Could not load the saved game." << endl;
            }
        }
        else if (stringEquals(command, "help"))
        {
            printHelp();
        }
        else if (stringEquals(command, "quit"))
        {
            saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
                                objectives, emergencyTripsLeft, roomEntities, entityCounts);
            cout << "Progress saved. Goodbye." << endl;
            quit = true;
        }
        else
        {
            cout << "Unknown command. Type 'help'." << endl;
        }

        saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
                            objectives, emergencyTripsLeft, roomEntities, entityCounts);
    }

    if (quit)
    {
        return;
    }

    bool victory = objectives[OBJ_MISSION_WON];

    if (!victory)
    {
        objectives[OBJ_MISSION_FAILED] = true;
        cout << "Mission failed." << endl;
    }
    else
    {
        cout << "Victory! Final score: " << score << endl;
    }

    writeGameSummaryReport(SUMMARY_FILE, score, energy, time, objectives, victory);
}