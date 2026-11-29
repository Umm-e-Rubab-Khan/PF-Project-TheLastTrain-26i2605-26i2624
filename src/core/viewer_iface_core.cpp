#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
#include <iomanip>

using namespace std;
// Terminal UI and dashboard rendering using primitive parameters

static const char* roomNames[NUM_FLOORS][ROOMS_PER_FLOOR] = { { "Entrance Lobby", "Reception", "Waiting Area", "Utility Room" },{ "Lounge", "Archive", "Lab", "Meeting Room" },{ "Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room" },{ "First Aid Station", "Medical Room", "Maintenance Corridor", "Office" },{ "Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck" }};
static const char* objectiveNames[NUM_OBJECTIVES] = { "Master Key collected", "Clue digit 4 found", "Clue digit 2 found", "Clue digit 7 found", "Cabinet unlocked", "Train Key acquired", "Fuse collected", "Fuse installed", "Lift Pass collected", "Lift 2 active", "Passenger rescued", "Cat Carrier collected", "Cat secured", "Train prepared", "Mission won", "Mission failed" };

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int emergencyTripsLeft)
{
    printHeader("STATUS");
    cout << "Location: F" << playerFloor << "-R" << playerRoom << " " << roomNames[playerFloor - 1][playerRoom - 1] << endl;
    cout << "Energy: " << setw(6) << energy << endl << "Time:   " << setw(6) << time << endl << "Score:  " << setw(6) << score << endl << "Emergency trips left: " << setw(6) << emergencyTripsLeft << endl << "Inventory: ";
    if (inventoryCount == 0)
    {
        cout << "empty" << endl;
    }
    else
    {
    cout << endl;
    for (int i = 0; i < inventoryCount; i++)
        {
            cout << inventory[i] << " - " << getEntityName(inventory[i]) << endl;
        }
    }
}
void renderRoomDetails(int floor, int room, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCount)
{
    cout << "Room:        " << roomNames[floor - 1][room - 1] << endl;
    cout << "Things here: " << entityCount << endl;
        if (entityCount > 0)
    {
        cout << "Entities:" << endl;
        for (int i = 0; i < entityCount; i++)
        {
            char symbol = roomEntities[floor - 1][room - 1][i];
            cout << "  [" << symbol << "] " << getEntityName(symbol) << endl;
        }
    }
}
void renderAsciiBuilding(int playerFloor, int playerRoom)
{
    static char links[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    static bool loaded = false;

    if (!loaded)
    {
        char entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
        int counts[NUM_FLOORS][ROOMS_PER_FLOOR];
        loadBuildingMap("data/building.txt", links, entities, counts);
        loaded = true;
    }

    cout << "   R1    R2    R3    R4\n";

    for (int floor = NUM_FLOORS; floor >= 1; floor--)
    {
        cout << "F" << floor << " ";

        for (int room = 1; room <= ROOMS_PER_FLOOR; room++)
        {
            if (floor == playerFloor && room == playerRoom)
            {
                cout << "[P]";
            }
            else
            {
                cout << "[ ]";
            }

            if (room < ROOMS_PER_FLOOR)
            {
                char c = links[floor - 1][room - 1];

                if (c == CONN_DOOR)
                {
                    cout << " D ";
                }
                else if (c == CONN_WINDOW)
                {
                    cout << " W ";
                }
                else if (c == CONN_SOLID_WALL)
                {
                    cout << " # ";
                }
                else if (c == CONN_LOCKED_DOOR)
                {
                    cout << " X ";
                }
                else
                {
                    cout << "   ";
                }
            }
        }
        cout << "\n";

        if (floor > 1)
        {
            char gap[30];
            for (int i = 0; i < 24; i++)
            {
                gap[i] = ' ';
            }
            gap[24] = '\0';

            if (floor != 4)
            {
                gap[4] = 'S';
            }

            if (floor == 2)
            {
                gap[10] = 'L';
                gap[11] = '1';
                gap[16] = 'L';
                gap[17] = '1';
            }

            if (floor == 5)
            {
                gap[22] = 'L';
                gap[23] = '2';
            }
            else if (floor == 4 || floor == 3)
            {
                gap[22] = ':';
            }

            cout << gap << "\n";
        }
    }

    cout << "D door   W window   # wall   X locked door   S stairs   L1/L2 lifts   P Player \n";
}
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
    printHeader("OBJECTIVES");
    int done = 0;
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        if (objectives[i])
        {
            cout << "[X] ";
            done++;
        }
        else
        {
            cout << "[ ] ";
        }
        cout << objectiveNames[i] << endl;
    }
    cout << "Completed : " << done << " / " << NUM_OBJECTIVES << endl;
}