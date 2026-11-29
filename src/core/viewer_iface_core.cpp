#include "viewer_iface.h"
#include "level.h"
#include "util.h"

#include <iostream>
#include <fstream>

using namespace std;

// Terminal visualization using primitive variables

const char BUILDING_FILE[] = "data/building.txt";
const int MAX_MAP_ROWS = 40;

const char ROOM_NAMES[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_NAME_LEN] = {
    {"Entrance Lobby", "Reception", "Waiting Area", "Utility Room"},
    {"Lounge", "Archive", "Lab", "Meeting Room"},
    {"Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room"},
    {"First Aid Station", "Medical Room", "Maintenance Corridor", "Office"},
    {"Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck"}};

const char OBJECTIVE_NAMES[NUM_OBJECTIVES][MAX_NAME_LEN] = {
    "Master Key collected", "Clue digit 4 found", "Clue digit 2 found", "Clue digit 7 found",
    "Cabinet unlocked", "Train Key acquired", "Fuse collected", "Fuse installed",
    "Lift Pass collected", "Lift 2 active", "Passenger rescued", "Cat Carrier collected",
    "Cat secured", "Train prepared", "Mission won", "Mission failed"};

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft)
{
    printHeader("STATUS");

    if (playerFloor >= 0 && playerFloor < NUM_FLOORS && playerRoom >= 0 && playerRoom < ROOMS_PER_FLOOR)
    {
        cout << "Location : F" << playerFloor + 1 << "-R" << playerRoom + 1
             << " (" << ROOM_NAMES[playerFloor][playerRoom] << ")" << endl;
    }

    cout << "Energy   : " << energy << "/" << MAX_ENERGY << endl;
    cout << "Time     : " << time << endl;
    cout << "Score    : " << score << endl;
    cout << "Lift 2 emergency trips left: " << emergencyTripsLeft << endl;

    cout << "Inventory (" << inventoryCount << "/" << MAX_INVENTORY_CAPACITY << "):";

    if (inventoryCount <= 0)
    {
        cout << " empty";
    }

    for (int i = 0; i < inventoryCount && i < MAX_INVENTORY_CAPACITY; i++)
    {
        cout << " [" << inventory[i] << " " << getEntityName(inventory[i]) << "]";
    }

    cout << endl;
}

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
{
    if (floor < 0 || floor >= NUM_FLOORS || room < 0 || room >= ROOMS_PER_FLOOR ||
        entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM)
    {
        return;
    }

    cout << "Room contents:";

    if (entityCount == 0)
    {
        cout << " nothing";
    }

    for (int i = 0; i < entityCount; i++)
    {
        cout << " [" << roomEntities[floor][room][i] << " " << getEntityName(roomEntities[floor][room][i]) << "]";
    }

    cout << endl;
}

void renderBuildingMap(const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    char rows[MAX_MAP_ROWS][MAX_LINE_LEN];
    int rowCount = 0;
    ifstream fin(BUILDING_FILE);

    if (!fin)
    {
        cout << "Building map file could not be opened." << endl;
        return;
    }

    while (rowCount < MAX_MAP_ROWS && fin.getline(rows[rowCount], MAX_LINE_LEN))
    {
        trimWhitespace(rows[rowCount]);

        if (rows[rowCount][0] == 'O' && rows[rowCount][1] == 'B')
        {
            break;
        }

        rowCount++;
    }

    fin.close();

    for (int floor = 0; floor < NUM_FLOORS; floor++)
    {
        int entityRow = 3 + 3 * (NUM_FLOORS - 1 - floor);

        if (entityRow >= rowCount)
        {
            continue;
        }

        for (int room = 0; room < ROOMS_PER_FLOOR; room++)
        {
            bool used[MAX_ENTITIES_PER_ROOM] = {false};

            for (int column = 9 + 12 * room; column <= 19 + 12 * room && rows[entityRow][column] != '\0'; column++)
            {
                if (rows[entityRow][column] == ' ')
                {
                    continue;
                }

                bool present = false;

                for (int i = 0; i < entityCounts[floor][room] && !present; i++)
                {
                    if (!used[i] && roomEntities[floor][room][i] == rows[entityRow][column])
                    {
                        used[i] = true;
                        present = true;
                    }
                }

                if (!present)
                {
                    rows[entityRow][column] = ' ';
                }
            }
        }
    }

    for (int i = 0; i < rowCount; i++)
    {
        cout << rows[i] << endl;
    }
}

void renderAsciiBuilding(int playerFloor, int playerRoom)
{
    printHeader("BUILDING MAP");

    for (int floor = NUM_FLOORS - 1; floor >= 0; floor--)
    {
        cout << "   +------+------+------+------+" << endl;
        cout << "F" << floor + 1 << " ";

        for (int room = 0; room < ROOMS_PER_FLOOR; room++)
        {
            cout << "|";

            if (floor == playerFloor && room == playerRoom)
            {
                cout << " [YOU]";
            }
            else
            {
                cout << " R" << room + 1 << "   ";
            }
        }

        cout << "|" << endl;
    }

    cout << "   +------+------+------+------+" << endl;
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
    printHeader("OBJECTIVES");

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        cout << (objectives[i] ? "[X] " : "[ ] ") << OBJECTIVE_NAMES[i] << endl;
    }
}