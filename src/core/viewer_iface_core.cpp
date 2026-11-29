#include "viewer_iface.h"
#include "level.h"
#include "util.h"

#include <iostream>

using namespace std;

// Terminal visualization using primitive variables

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
    cout << "Time     : " << time << "/" << MAX_ENERGY << endl;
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