#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
#include <iomanip>

using namespace std;

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES])
{
    return energy <= 0 || time <= 0 || objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED];
}

bool handleMoveCommand(int targetFloor, int targetRoom, int& currentFloor, int& currentRoom, int& energy, int& time, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int& emergencyTripsLeft, bool lift2Operational)
{
    char connType = CONN_NONE;

    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, connType))
    {
        cout << (connType == CONN_SOLID_WALL ? "Cannot move there: a solid wall blocks the way." : "Cannot move there: no direct path between those rooms.") << endl;
        return false;
    }

    if (!canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational))
    {
        cout << ((connType == CONN_LIFT1 || connType == CONN_LIFT2) ? "Cannot use the lift right now: it is not operational." : "Cannot pass through: the door is locked.") << endl;
        return false;
    }

    int costEnergy = COST_MOVE_ORDINARY_ENERGY;
    int costTime = COST_MOVE_ORDINARY_TIME;

    if (connType == CONN_WINDOW)
    {
        costEnergy = COST_MOVE_WINDOW_ENERGY;
        costTime = COST_MOVE_WINDOW_TIME;
    }
    else if (connType == CONN_LIFT1 || connType == CONN_LIFT2)
    {
        costEnergy = COST_MOVE_LIFT_ENERGY;
        costTime = COST_MOVE_LIFT_TIME;
    }

    if (connType == CONN_LIFT2 && !lift2Operational)
        emergencyTripsLeft--;

    applyResourceDelta(energy, time, costEnergy, costTime);

    currentFloor = targetFloor;
    currentRoom = targetRoom;

    cout << "Moved to F" << currentFloor << "-R" << currentRoom << "." << endl;
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom, int& energy, int& time, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCount, bool objectives[NUM_OBJECTIVES], int& score)
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR)
        return false;

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    int f = currentFloor - 1;
    int r = currentRoom - 1;

    for (int i = 0; i < entityCount; i++)
    {
        char symbol = roomEntities[f][r][i];
        cout << "[" << symbol << "] " << getEntityName(symbol) << endl;

        if (symbol == ENT_CLUE_4 && !objectives[OBJ_CLUE_4])
        {
            objectives[OBJ_CLUE_4] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
        }
        else if (symbol == ENT_CLUE_2 && !objectives[OBJ_CLUE_2])
        {
            objectives[OBJ_CLUE_2] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
        }
        else if (symbol == ENT_CLUE_7 && !objectives[OBJ_CLUE_7])
        {
            objectives[OBJ_CLUE_7] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
        }
    }

    if (entityCount == 0)
        cout << "Nothing here." << endl;

    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time, int& score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES])
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR)
        return false;

    int f = currentFloor - 1;
    int r = currentRoom - 1;
    int idx = -1;

    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[f][r][i] == itemSymbol)
        {
            idx = i;
            break;
        }
    }

    if (idx == -1)
    {
        cout << "Item not found in this room." << endl;
        return false;
    }

    if (itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7 || itemSymbol == ENT_CAT || itemSymbol == ENT_PASSENGER || itemSymbol == ENT_CONTROL_PANEL || itemSymbol == ENT_CABINET_TRAIN_KEY)
    {
        cout << "You cannot collect " << getEntityName(itemSymbol) << "." << endl;
        return false;
    }

    if (itemSymbol == ENT_ENERGY_PACK)
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
    else if (itemSymbol == ENT_EMERGENCY_TOOLKIT)
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
    else if (itemSymbol == ENT_OBSERVATION_TOKEN)
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
    else
    {
        if (inventoryCount >= MAX_INVENTORY_CAPACITY)
        {
            cout << "Inventory is full." << endl;
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        inventory[inventoryCount++] = itemSymbol;

        if (itemSymbol == ENT_MASTER_KEY)
        {
            objectives[OBJ_MASTER_KEY] = true;
            applyScoreDelta(score, SCORE_KEY_COLLECT);
        }
        else if (itemSymbol == ENT_FUSE)
            objectives[OBJ_FUSE_COLLECTED] = true;
        else if (itemSymbol == ENT_LIFT_PASS)
        {
            objectives[OBJ_LIFT_PASS] = true;
            applyScoreDelta(score, SCORE_LIFT_PASS);
        }
        else if (itemSymbol == ENT_CAT_CARRIER)
            objectives[OBJ_CAT_CARRIER] = true;
    }

    for (int i = idx; i < entityCount - 1; i++)
        roomEntities[f][r][i] = roomEntities[f][r][i + 1];

    roomEntities[f][r][--entityCount] = ENT_NONE;

    cout << "Collected " << getEntityName(itemSymbol) << "." << endl;
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES])
{
    if (!hasItem(inventory, inventoryCount, itemSymbol))
    {
        cout << "You do not have that item." << endl;
        return false;
    }

    bool used = false;

    if (itemSymbol == ENT_MEDICAL_KIT && currentFloor == 4 && currentRoom == 1)
    {
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        removeItem(inventory, inventoryCount, itemSymbol);
        used = true;
        cout << "The passenger is treated and safe." << endl;
    }
    else if (itemSymbol == ENT_CAT_CARRIER && currentFloor == 3 && currentRoom == 3)
    {
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        removeItem(inventory, inventoryCount, itemSymbol);
        used = true;
        cout << "The cat is secured in the carrier." << endl;
    }
    else if (itemSymbol == ENT_FUSE && currentFloor == 3 && currentRoom == 4)
    {
        used = installFuseControlPanel(inventory, inventoryCount, objectives, score);

        if (used)
            cout << "The fuse is installed." << endl;
    }
    else if (itemSymbol == ENT_CABINET_TRAIN_KEY && currentFloor == 5 && currentRoom == 2)
    {
        if (objectives[OBJ_PASSENGER_RESCUED] && objectives[OBJ_CAT_SECURED])
        {
            objectives[OBJ_TRAIN_PREPARED] = true;
            objectives[OBJ_MISSION_WON] = true;
            applyScoreDelta(score, SCORE_PREPARE_TRAIN);
            applyScoreDelta(score, SCORE_MISSION_VICTORY);
            used = true;
            cout << "You start the train." << endl;
        }
        else
        {
            cout << "Rescue the passenger and the cat first." << endl;
            return false;
        }
    }

    if (!used)
    {
        cout << "You cannot use that here." << endl;
        return false;
    }

    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    return true;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom, bool objectives[NUM_OBJECTIVES], int& score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount)
{
    if (currentFloor != 5 || currentRoom != 1)
    {
        cout << "The cabinet is in F5-R1." << endl;
        return false;
    }

    if (objectives[OBJ_CABINET_UNLOCKED])
    {
        cout << "The cabinet is already open." << endl;
        return false;
    }

    if (!verifyCabinetCode(code, objectives))
    {
        cout << "Wrong code, or you have not found all three clues." << endl;
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    objectives[OBJ_TRAIN_KEY] = true;

    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    applyScoreDelta(score, SCORE_TRAIN_KEY);

    int f = currentFloor - 1;
    int r = currentRoom - 1;

    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[f][r][i] == ENT_CABINET_TRAIN_KEY)
        {
            for (int j = i; j < entityCount - 1; j++)
                roomEntities[f][r][j] = roomEntities[f][r][j + 1];

            roomEntities[f][r][--entityCount] = ENT_NONE;
            break;
        }
    }

    cout << "The cabinet opens." << endl;
    return true;
}

void runSimulation(int& playerFloor, int& playerRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    char command;

    while (true)
    {
        cout << "Choose your starting floor and room : " << endl;

        if (!(cin >> playerFloor >> playerRoom))
        {
            if (cin.eof())
                return;

            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Please type two numbers." << endl;
        }
        else if (validateStartingRoom(playerFloor, playerRoom, horizontalConn))
            break;
        else
            cout << "You could not start there. Choose another room." << endl;
    }

    while (true)
    {
        cout << "\n----------------------------------------------------------------------------------------------------\n";

        bool lift2Operational = objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];
        objectives[OBJ_LIFT2_ACTIVE] = lift2Operational;

        int& roomCount = entityCounts[playerFloor - 1][playerRoom - 1];

        renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
        renderAsciiBuilding(playerFloor, playerRoom);
        renderRoomDetails(playerFloor, playerRoom, roomEntities, roomCount);
        renderObjectivesChecklist(objectives);

        cout << "Commands: m <f> <r> | i | c <sym> | u <sym> | k <code> | s | l | h | q (h = help)" << endl << "> ";

        if (!(cin >> command))
            break;
        
            clearScreen();

        if (command == 'm')
        {
            int floor, room;

            if (cin >> floor >> room)
                handleMoveCommand(floor, room, playerFloor, playerRoom, energy, time, horizontalConn, inventory, inventoryCount, emergencyTripsLeft, lift2Operational);
            else
            {
                cin.clear();
                cin.ignore(1000, '\n');
                cout << "Invalid move command." << endl;
            }
        }
        else if (command == 'i')
            handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities, roomCount, objectives, score);
        else if (command == 'c')
        {
            char symbol;

            if (cin >> symbol && handleCollectCommand(symbol, playerFloor, playerRoom, energy, time, score, roomEntities, roomCount, inventory, inventoryCount, objectives) && symbol == ENT_EMERGENCY_CARD)
                emergencyTripsLeft = 3;
        }
        else if (command == 'u')
        {
            char symbol;

            if (cin >> symbol)
                handleUseCommand(symbol, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives);
        }
        else if (command == 'k')
        {
            char code[MAX_NAME_LEN];

            if (cin >> setw(MAX_NAME_LEN) >> code && handleUnlockCabinetCommand(code, playerFloor, playerRoom, objectives, score, roomEntities, roomCount))
            {
                addItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY);
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            }
        }
        else if (command == 's')
            cout << (saveGameStateToFile("out/savegame.txt", playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts) ? "Game saved." : "Save failed.") << endl;
        else if (command == 'l')
            cout << (loadGameStateFromFile("out/savegame.txt", playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts) ? "Game loaded." : "Load failed.") << endl;
        else if (command == 'h')
        {
            cout << "  m <floor> <room>  - move to another room" << endl
                 << "  i                 - inspect the room" << endl
                 << "  c <symbol>        - collect an item" << endl
                 << "  u <symbol>        - use an item" << endl
                 << "  k <code>          - unlock the cabinet" << endl
                 << "  s                 - save game" << endl
                 << "  l                 - load game" << endl
                 << "  h                 - help" << endl
                 << "  q                 - quit" << endl;
        }
        else if (command == 'q')
            break;
        else
        {
            cout << "Unknown command. Type h for help ." << endl;
        }

        if (checkEndConditions(energy, time, objectives))
            break;
    }

        bool victory = objectives[OBJ_MISSION_WON];

    if (!victory)
        objectives[OBJ_MISSION_FAILED] = true;

    cout << "\n====================================================================================================\n";

    if (victory)
        cout << "The train pulls out with the passenger and the cat on board.\nMISSION COMPLETE!\n";
    else if (energy <= 0)
        cout << "You ran out of Energy before the train was ready.\nMISSION FAILED.\n";
    else if (time <= 0)
        cout << "You ran out of Time before the train was ready.\nMISSION FAILED.\n";
    else
        cout << "You left the mission unfinished.\nMISSION FAILED.\n";

    cout << "Final score: " << score << "   Energy left: " << energy << "   Time left: " << time << endl;
    renderObjectivesChecklist(objectives);
    cout << "Full report saved to out/game_summary.txt" << endl;

    writeGameSummaryReport("out/game_summary.txt", score, energy, time, objectives, victory);
}