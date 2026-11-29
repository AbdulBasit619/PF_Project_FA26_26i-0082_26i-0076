#include "switches.h"
#include "util.h"

// Door lock mechanics, lifts, and cabinet verification without structures

bool canUseLift1(int fromFloor, int toFloor)
{
    return (fromFloor == 0 && toFloor == 1) || (fromFloor == 1 && toFloor == 0);
}

bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft)
{
    bool fromValid = (fromFloor == 1 || fromFloor == 3 || fromFloor == 4);
    bool toValid = (toFloor == 1 || toFloor == 3 || toFloor == 4);

    if (!fromValid || !toValid || fromFloor == toFloor)
    {
        return false;
    }

    return lift2Operational || emergencyTripsLeft > 0;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount)
{
    for (int i = 0; i < inventoryCount && i < MAX_INVENTORY_CAPACITY; i++)
    {
        if (inventory[i] == ENT_MASTER_KEY)
        {
            return true;
        }
    }

    return false;
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int &score)
{
    if (objectives[OBJ_FUSE_INSTALLED])
    {
        return false;
    }

    for (int i = 0; i < inventoryCount && i < MAX_INVENTORY_CAPACITY; i++)
    {
        if (inventory[i] == ENT_FUSE)
        {
            for (int j = i; j < inventoryCount - 1; j++)
            {
                inventory[j] = inventory[j + 1];
            }

            inventoryCount--;
            objectives[OBJ_FUSE_INSTALLED] = true;
            objectives[OBJ_LIFT2_ACTIVE] = true;
            score += SCORE_INSTALL_FUSE;

            return true;
        }
    }

    return false;
}

bool verifyCabinetCode(const char *enteredCode, const bool objectives[NUM_OBJECTIVES])
{
    if (enteredCode == nullptr)
    {
        return false;
    }

    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7])
    {
        return false;
    }

    return stringEquals(enteredCode, "427");
}