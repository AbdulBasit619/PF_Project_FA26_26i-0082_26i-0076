#include "level.h"
#include "util.h"
#include <fstream>
using namespace std;

bool loadBuildingMap(const char *filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]);

bool loadInitialState(const char *filename,
                      int &playerFloor, int &playerRoom,
                      int &energy, int &time, int &score,
                      char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int &emergencyTripsLeft);

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]);

const char *getEntityName(char entitySymbol);

// Modular implementation using primitive arrays for map parsing and verification
bool loadBuildingMap(const char *filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    for (int f = 0; f < NUM_FLOORS; f++)
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                roomEntities[f][r][e] = ENT_NONE;
            if (r < ROOMS_PER_FLOOR - 1)
                horizontalConn[f][r] = CONN_NONE;
        }

    ifstream fin(filename);
    if (!fin)
        return false;

    char rows[16][MAX_LINE_LEN];
    int n = 0;
    while (n < 16 && fin.getline(rows[n], MAX_LINE_LEN))
    {
        trimWhitespace(rows[n]);
        n++;
    }
    fin.close();
    if (n < 16)
        return false;

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        int lab = 2 + 3 * (NUM_FLOORS - 1 - f), ent = lab + 1, lenl = 0, lene = 0;
        while (rows[lab][lenl] != '\0')
            lenl++;
        while (rows[ent][lene] != '\0')
            lene++;
        if (lenl <= 44)
            return false;

        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++)
        {
            char c = rows[lab][20 + 12 * r];
            if (c == 'D')
                horizontalConn[f][r] = CONN_DOOR;
            else if (c == 'W')
                horizontalConn[f][r] = CONN_WINDOW;
            else if (c == 'L')
                horizontalConn[f][r] = CONN_LOCKED_DOOR;
            else if (c == '#')
                horizontalConn[f][r] = CONN_SOLID_WALL;
        }
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            for (int c = 9 + 12 * r; c <= 19 + 12 * r && c < lene; c++)
                if (rows[ent][c] != ' ')
                {
                    if (entityCounts[f][r] >= MAX_ENTITIES_PER_ROOM)
                        return false;
                    roomEntities[f][r][entityCounts[f][r]] = rows[ent][c];
                    entityCounts[f][r]++;
                }
    }
    return true;
}

bool loadInitialState(const char *filename,
                      int &playerFloor, int &playerRoom,
                      int &energy, int &time, int &score,
                      char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int &emergencyTripsLeft)
{
    for (int i = 0; i < NUM_OBJECTIVES; i++)
        objectives[i] = false;
    inventoryCount = 0;
    emergencyTripsLeft = 0;

    ifstream fin(filename);
    if (!fin)
        return false;

    char line[MAX_LINE_LEN], key[MAX_LINE_LEN], val[MAX_LINE_LEN];
    while (fin.getline(line, MAX_LINE_LEN))
    {
        trimWhitespace(line);
        if (line[0] == '\0')
            continue;
        int i = 0, k = 0, v = 0;
        while (line[i] != '\0' && line[i] != ':')
        {
            key[k] = line[i];
            k++;
            i++;
        }
        key[k] = '\0';
        if (line[i] == ':')
            i++;
        while (line[i] == ' ')
            i++;
        while (line[i] != '\0')
        {
            val[v] = line[i];
            v++;
            i++;
        }
        val[v] = '\0';
        trimWhitespace(key);

        int num = 0;
        bool isnum = (val[0] != '\0');
        for (int j = 0; val[j] != '\0'; j++)
        {
            if (val[j] < '0' || val[j] > '9' || j >= 9)
                isnum = false;
            else
                num = num * 10 + (val[j] - '0');
        }

        if ((stringEquals(key, "INITIAL_ENERGY") || stringEquals(key, "INITIAL_TIME") || stringEquals(key, "INITIAL_SCORE")) && !isnum)
            return false;
        if (stringEquals(key, "INITIAL_ENERGY"))
            energy = num;
        else if (stringEquals(key, "INITIAL_TIME"))
            time = num;
        else if (stringEquals(key, "INITIAL_SCORE"))
            score = num;

        if (stringEquals(key, "PASSENGER_RESCUED"))
            objectives[OBJ_PASSENGER_RESCUED] = stringEquals(val, "YES");
        else if (stringEquals(key, "CAT_RESCUED"))
            objectives[OBJ_CAT_SECURED] = stringEquals(val, "YES");
        else if (stringEquals(key, "CABINET_UNLOCKED"))
            objectives[OBJ_CABINET_UNLOCKED] = stringEquals(val, "YES");
        else if (stringEquals(key, "TRAIN_KEY_COLLECTED"))
            objectives[OBJ_TRAIN_KEY] = stringEquals(val, "YES");
        else if (stringEquals(key, "FUSE_INSTALLED"))
            objectives[OBJ_FUSE_INSTALLED] = stringEquals(val, "YES");
        else if (stringEquals(key, "LIFT_PASS_COLLECTED"))
            objectives[OBJ_LIFT_PASS] = stringEquals(val, "YES");
        else if (stringEquals(key, "TRAIN_PREPARED"))
            objectives[OBJ_TRAIN_PREPARED] = stringEquals(val, "YES");

        if (stringEquals(key, "START_ROOM"))
        {
            playerFloor = 0;
            playerRoom = 0;
            if (val[0] == 'F' && val[2] == '-' && val[3] == 'R')
            {
                playerFloor = val[1] - '0';
                playerRoom = val[4] - '0';
            }
        }
        if (stringEquals(key, "CLUES_COLLECTED"))
        {
            for (int j = 0; val[j] != '\0'; j++)
            {
                if (val[j] == '4')
                    objectives[OBJ_CLUE_4] = true;
                if (val[j] == '2')
                    objectives[OBJ_CLUE_2] = true;
                if (val[j] == '7')
                    objectives[OBJ_CLUE_7] = true;
            }
        }
        if (stringEquals(key, "INITIAL_INVENTORY") && !stringEquals(val, "NONE"))
        {
            for (int j = 0; val[j] != '\0'; j++)
                if (val[j] != ' ' && val[j] != ',' && inventoryCount < MAX_INVENTORY_CAPACITY)
                {
                    inventory[inventoryCount] = val[j];
                    inventoryCount++;
                }
        }
    }
    fin.close();
    energy = clampInt(energy, 0, MAX_ENERGY);
    time = clampInt(time, 0, MAX_TIME);
    return true;
}

bool validateStartingRoom(int startFloor, int startRoom, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
    if (startFloor < 1 || startFloor > NUM_FLOORS)
        return false;
    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR)
        return false;
    int f = startFloor - 1, r = startRoom - 1;
    if (r > 0 && (horizontalConn[f][r - 1] == CONN_DOOR || horizontalConn[f][r - 1] == CONN_WINDOW || horizontalConn[f][r - 1] == CONN_LOCKED_DOOR))
        return true;
    if (r < ROOMS_PER_FLOOR - 1 && (horizontalConn[f][r] == CONN_DOOR || horizontalConn[f][r] == CONN_WINDOW || horizontalConn[f][r] == CONN_LOCKED_DOOR))
        return true;
    return false;
}

const char *getEntityName(char entitySymbol)
{
    switch (entitySymbol)
    {
    case '<':
        return "Master Key";
    case ')':
        return "Energy Pack";
    case '\\':
        return "Emergency Toolkit";
    case '4':
        return "Clue Digit 4";
    case '*':
        return "Fuse";
    case '~':
        return "Cat";
    case ';':
        return "Control Panel";
    case '(':
        return "Lift Pass";
    case '!':
        return "Injured Passenger";
    case '%':
        return "Medical Kit";
    case '$':
        return "Emergency Access Card";
    case '2':
        return "Clue Digit 2";
    case '7':
        return "Clue Digit 7";
    case '^':
        return "Cabinet / Train Key";
    case '@':
        return "Cat Carrier";
    case '&':
        return "Observation Token";
    default:
        return "Unknown Item";
    }
}