#include "logger.h"
#include "util.h"

#include <fstream>
#include <string>

using namespace std;

// File persistence for savegame.txt and game_summary.txt using primitive variables

bool saveGameStateToFile(const char *filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ofstream savegame(filename);

    if (!savegame.is_open())
    {
        return false;
    }

    savegame << "PLAYER_FLOOR : " << playerFloor << endl;
    savegame << "PLAYER_ROOM : " << playerRoom << endl;
    savegame << "ENERGY : " << energy << endl;
    savegame << "TIME : " << time << endl;
    savegame << "SCORE : " << score << endl;
    savegame << "INVENTORY_COUNT : " << inventoryCount << endl;

    savegame << "INVENTORY :";
    for (int i = 0; i < inventoryCount; i++)
    {
        savegame << " " << inventory[i];
    }
    savegame << endl;

    savegame << "OBJECTIVES : ";
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        savegame << (objectives[i] ? '1' : '0');
    }
    savegame << endl;

    savegame << "EMERGENCY_TRIPS_LEFT : " << emergencyTripsLeft << endl;

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            int count = entityCounts[f][r];

            if (count < 0 || count > MAX_ENTITIES_PER_ROOM)
            {
                savegame.close();
                return false;
            }

            savegame << "ROOM_ENTITY : " << f << " " << r << " " << count;

            for (int e = 0; e < count; e++)
            {
                savegame << " " << roomEntities[f][r][e];
            }

            savegame << endl;
        }
    }

    savegame.close();

    return true;
}

bool loadGameStateFromFile(const char *filename, int &playerFloor, int &playerRoom, int &energy, int &time, int &score, char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount, bool objectives[NUM_OBJECTIVES], int &emergencyTripsLeft, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ifstream loadFile(filename);

    if (!loadFile.is_open())
    {
        return false;
    }

    try
    {

        string line;

        while (getline(loadFile, line))
        {
            if (line.empty())
                continue;

            size_t separator = line.find(':');

            if (separator == string::npos)
                return false;

            string label = line.substr(0, separator);
            string value = line.substr(separator + 1);

            while (!label.empty() && label.back() == ' ')
                label.pop_back();

            if (label == "PLAYER_FLOOR")
                playerFloor = stoi(value);
            else if (label == "PLAYER_ROOM")
                playerRoom = stoi(value);
            else if (label == "ENERGY")
                energy = stoi(value);
            else if (label == "TIME")
                time = stoi(value);
            else if (label == "SCORE")
                score = stoi(value);
            else if (label == "INVENTORY_COUNT")
                inventoryCount = stoi(value);
            else if (label == "INVENTORY")
            {
                inventoryCount = 0;

                for (size_t i = 0; i < value.length(); i++)
                {
                    if (value[i] != ' ')
                    {
                        if (inventoryCount >= MAX_INVENTORY_CAPACITY)
                            return false;
                        inventory[inventoryCount] = value[i];
                        inventoryCount++;
                    }
                }
            }
            else if (label == "OBJECTIVES")
            {
                int objectiveIndex = 0;

                for (size_t i = 0; i < value.length(); i++)
                {
                    if (objectiveIndex >= NUM_OBJECTIVES)
                        return false;

                    if (value[i] == '1')
                    {
                        objectives[objectiveIndex] = true;
                        objectiveIndex++;
                    }
                    else if (value[i] == '0')
                    {
                        objectives[objectiveIndex] = false;
                        objectiveIndex++;
                    }
                }

                if (objectiveIndex != NUM_OBJECTIVES)
                    return false;
            }
            else if (label == "EMERGENCY_TRIPS_LEFT")
                emergencyTripsLeft = stoi(value);
            else if (label == "ROOM_ENTITY")
            {
                int values[3], numberCount = 0;
                size_t start = 0, i = 0;

                for (; i < value.length() && numberCount < 3; i++)
                {
                    if (value[i] != ' ')
                    {
                        start = i;

                        while (i < value.length() && value[i] != ' ')
                        {
                            i++;
                        }

                        values[numberCount] = stoi(value.substr(start, i - start));
                        numberCount++;
                    }
                }

                if (numberCount != 3)
                    return false;

                int floorIndex = values[0];
                int roomIndex = values[1];
                int count = values[2];

                if (floorIndex < 0 || floorIndex >= NUM_FLOORS ||
                    roomIndex < 0 || roomIndex >= ROOMS_PER_FLOOR ||
                    count < 0 || count > MAX_ENTITIES_PER_ROOM)
                {
                    return false;
                }

                entityCounts[floorIndex][roomIndex] = count;

                int entityIndex = 0;

                // Skip spaces after the third number
                while (i < value.length() && value[i] == ' ')
                {
                    i++;
                }

                // Read the remaining entities
                while (i < value.length() && entityIndex < count)
                {
                    if (value[i] != ' ')
                    {
                        roomEntities[floorIndex][roomIndex][entityIndex] = value[i];
                        entityIndex++;
                    }

                    i++;
                }

                if (entityIndex != count)
                    return false;
            }
        }
    }
    catch (...)
    {
        loadFile.close();
        return false;
    }

    return true;
}

void writeGameSummaryReport(const char *filename, int score, int remainingEnergy, int remainingTime, const bool objectives[NUM_OBJECTIVES], bool victory)
{
    ofstream gamesummary(filename);

    if (!gamesummary.is_open())
    {
        return;
    }

    gamesummary << "+++++++++++++++++++++\n";
    gamesummary << "   THE LAST TRAIN\n";
    gamesummary << "    GAME SUMMARY\n";
    gamesummary << "+++++++++++++++++++++\n\n";

    gamesummary << "=> Final Score = " << score << "\n";
    gamesummary << "=> Remaining Energy = " << remainingEnergy << "\n";
    gamesummary << "=> Remaining Time = " << remainingTime << "\n\n";

    if (victory)
        gamesummary << "=> Result = VICTORY\n\n";
    else
        gamesummary << "=> Result = DEFEAT\n\n";

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        gamesummary << "Status of Objective " << i << " = " << (objectives[i] ? "COMPLETED" : "INCOMPLETE") << "\n";
    }

    gamesummary.close();
}