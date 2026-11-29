#include "physics.h"
#include "util.h"

// Movement validation and resource adjustments without structures

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char &outConnType)
{
    outConnType = CONN_NONE;

    if (fromF < 0 || fromF >= NUM_FLOORS || toF < 0 || toF >= NUM_FLOORS ||
        fromR < 0 || fromR >= ROOMS_PER_FLOOR || toR < 0 || toR >= ROOMS_PER_FLOOR)
    {
        return false;
    }

    if (fromF == toF)
    {
        int roomDifference = toR - fromR;

        if (roomDifference != 1 && roomDifference != -1)
        {
            return false;
        }

        int leftRoom = (fromR < toR) ? fromR : toR;
        char conn = horizontalConn[fromF][leftRoom];

        if (conn == CONN_NONE || conn == CONN_SOLID_WALL)
        {
            return false;
        }

        outConnType = conn;
        return true;
    }

    int lowF = (fromF < toF) ? fromF : toF;
    int lowR = (fromF < toF) ? fromR : toR;
    int highF = (fromF < toF) ? toF : fromF;
    int highR = (fromF < toF) ? toR : fromR;

    if (highF - lowF == 1 && lowR == 0 && highR == 0 && (lowF == 0 || lowF == 1 || lowF == 3))
    {
        outConnType = 'S';
        return true;
    }

    if (lowF == 0 && highF == 1 && lowR >= 1 && lowR <= 2 && highR >= 1 && highR <= 2)
    {
        outConnType = '1';
        return true;
    }

    bool fromLift2 = (fromR == 3 && (fromF == 1 || fromF == 3 || fromF == 4));
    bool toLift2 = (toR == 3 && (toF == 1 || toF == 3 || toF == 4));

    if (fromLift2 && toLift2)
    {
        outConnType = '2';
        return true;
    }

    return false;
}

bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational)
{
    if (targetFloor < 0 || targetFloor >= NUM_FLOORS || targetRoom < 0 || targetRoom >= ROOMS_PER_FLOOR)
    {
        return false;
    }

    if (connType == CONN_DOOR || connType == CONN_WINDOW || connType == 'S' || connType == '1')
    {
        return true;
    }

    if (connType == CONN_LOCKED_DOOR)
    {
        return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
    }

    if (connType == '2')
    {
        if (lift2Operational)
        {
            return hasItem(inventory, inventoryCount, ENT_LIFT_PASS);
        }

        return emergencyTripsLeft > 0;
    }

    return false;
}

void applyResourceDelta(int &energy, int &time, int deltaEnergy, int deltaTime)
{
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time = clampInt(time + deltaTime, 0, MAX_ENERGY);
}

void applyScoreDelta(int &score, int deltaScore)
{
    score += deltaScore;
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol)
{
    for (int i = 0; i < inventoryCount && i < MAX_INVENTORY_CAPACITY; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            return true;
        }
    }

    return false;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount, char itemSymbol)
{
    if (inventoryCount < 0 || inventoryCount >= MAX_INVENTORY_CAPACITY)
    {
        return false;
    }

    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount, char itemSymbol)
{
    for (int i = 0; i < inventoryCount && i < MAX_INVENTORY_CAPACITY; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            for (int j = i; j < inventoryCount - 1; j++)
            {
                inventory[j] = inventory[j + 1];
            }

            inventoryCount--;
            return true;
        }
    }

    return false;
}