#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
using namespace std;

// Modular simulation loop using primitive variables

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
                    
                    
                    bool running=true;
                    while (running){
                        bool lift2Operational=objectives[OBJ_LIFT2_ACTIVE];
                        clearScreen();
                        renderDashboard(playerFloor, playerRoom, energy, time, score,
                                        inventory, inventoryCount,emergencyTripsLeft);
                        renderAsciiBuilding(playerFloor, playerRoom);
                        std::cout<<"COMMAND MENU"<<endl;
                        std::cout<<"M = Move"<<endl;
                        std::cout<<"I = Inspect"<<endl; 
                        std::cout<<"C = Collect"<<endl;
                        std::cout<<"U = Use"<<endl;
                        std::cout<<"B = Cabinet Code"<<endl;
                        std::cout<<"S = Save"<<endl;
                        std::cout<<"L = Load"<<endl;
                        std::cout<<"Q = Quit"<<endl;
                        
                        char command;
                        if (!(cin>>command)) break;

                        if (command=='q' || command=='Q')
                            running=false;
                        else if (command=='m' || command=='M') {
                            char direction;
                            int newFloor=playerFloor;   //start from where you are
                            int newRoom=playerRoom;
                            bool validDir=true;

                            std::cout<<"Enter direction (L/R/U/D): ";
                            if (!(cin>>direction)) break;   //break, not return false: exits the while loop

                            if (direction=='L' || direction=='l') newRoom--;
                            else if (direction=='R' || direction=='r') newRoom++;
                            else if (direction=='U' || direction=='u') newFloor++;
                            else if (direction=='D' || direction=='d') newFloor--;
                            else {
                                std::cout<<"Invalid direction."<<endl;
                                validDir=false;           //skip the move instead of returning
                            }
                            
                            // Lift 2 skips Floor 3
                            if (playerRoom == 4) {
                                if (playerFloor == 2 && (direction == 'U' || direction == 'u'))
                                    newFloor = 4;
                                else if (playerFloor == 4 && (direction == 'D' || direction == 'd'))
                                    newFloor = 2;
                            }

                            if (validDir)
                                handleMoveCommand(newFloor, newRoom, playerFloor, playerRoom,
                                                energy, time, horizontalConn, inventory,
                                                inventoryCount, emergencyTripsLeft, lift2Operational);
                        }
                        else if (command=='i' || command=='I') {
                            handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities,
                                                entityCounts[playerFloor-1][playerRoom-1], objectives, score);

                        }
                        else if (command=='c' || command=='C') {
                            char itemSymbol;
                            std::cout<<"Enter item symbol: ";
                            if (!(cin>>itemSymbol)) break;
                            if (handleCollectCommand(itemSymbol, playerFloor, playerRoom, energy, time, score,
                                                roomEntities, entityCounts[playerFloor-1][playerRoom-1],
                                                inventory, inventoryCount, objectives)){
                                                    if (itemSymbol==ENT_EMERGENCY_CARD)
                                                        emergencyTripsLeft=3;
                                                }
                        }
                        else if (command=='u' || command=='U') {
                            char itemSymbol;
                            std::cout<<"Enter item symbol: ";
                            if (!(cin>>itemSymbol)) break;
                            handleUseCommand(itemSymbol, playerFloor, playerRoom, energy, time, score,
                                            inventory, inventoryCount, objectives);
                        }
                        else if (command=='b' || command=='B') {
                            char code[10];
                            std::cout<<"Enter code: ";
                            cin.width(10);          // stops a long entry overflowing the 10-char array
                            if (!(cin>>code)) break;
                            handleUnlockCabinetCommand(code, playerFloor, playerRoom, objectives, score,
                                                    roomEntities, entityCounts[playerFloor-1][playerRoom-1]);
                        }
                        else if (command=='s' || command=='S') {
                            if (saveGameStateToFile("out/savegame.txt",
                                                    playerFloor, playerRoom, energy, time, score,
                                                    inventory, inventoryCount, objectives,
                                                    emergencyTripsLeft, roomEntities, entityCounts)) {
                                std::cout<<"Game saved."<<endl;
                            } else {
                                std::cout<<"Failed to save game."<<endl;
                            }
                        }
                        else if (command=='l' || command=='L') {
                            // Load handler will go here
                            if (loadGameStateFromFile("out/savegame.txt", playerFloor, playerRoom,energy, time, 
                                                        score,inventory, inventoryCount,objectives,
                                                        emergencyTripsLeft,roomEntities,entityCounts)) {
                                                            std::cout<<"GAME LOADED";
                                                        }
                            else {
                                cout<<"FAILED TO LOAD GAME"<<endl;
                            }
                        }
                        else {
                            std::cout<<"Invalid command."<<endl;
                        }

                        if (energy<=0 || time<=0) {
                            objectives[OBJ_MISSION_FAILED]=true;
                            running=false;
                        } else if (objectives[OBJ_PASSENGER_RESCUED] &&
                                objectives[OBJ_CAT_SECURED] &&
                                objectives[OBJ_TRAIN_PREPARED]) {
                            objectives[OBJ_MISSION_WON]=true;
                            applyScoreDelta(score, SCORE_MISSION_VICTORY);
                            running=false;
                        }

                        if (running) {
                            std::cout<<endl<<"Press Enter to continue...";
                            cin.ignore(10000, '\n');
                            cin.get();
                        }
                        

                    }

                    if (objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED]) {
                        writeGameSummaryReport("out/game_summary.txt", score, energy, time,
                       objectives, objectives[OBJ_MISSION_WON]);
                    }
}




bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational) {

                        int newFloor=targetFloor;
                        int newRoom=targetRoom;

                        // Check destination boundaries
                        if (newFloor<1 || newFloor>NUM_FLOORS ||
                            newRoom<1 || newRoom>ROOMS_PER_FLOOR) {
                            std::cout<<"No room there."<<endl;
                            return false;
                        }

                        char connType;

                        // Check whether the two rooms are connected
                        if (!isDirectlyConnected(currentFloor, currentRoom, newFloor, newRoom,
                                                horizontalConn, connType)) {
                            std::cout << "No direct connection between these rooms." << endl;
                            return false;
                        }

                        // Check keys, lift access and other traversal requirements
                        if (!canTraverse(newFloor, newRoom, connType, inventory, inventoryCount,
                                        emergencyTripsLeft, lift2Operational)) {
                            std::cout << "You cannot pass through this connection." << endl;
                            return false;
                        }

                        // Apply movement costs
                        if (connType == CONN_WINDOW) {
                            applyResourceDelta(energy, time,
                                            COST_MOVE_WINDOW_ENERGY,
                                            COST_MOVE_WINDOW_TIME);
                        }
                        else if (connType == '1' || connType == '2') {
                            applyResourceDelta(energy, time,
                                            COST_MOVE_LIFT_ENERGY,
                                            COST_MOVE_LIFT_TIME);
                        }
                        else {
                            applyResourceDelta(energy, time,
                                            COST_MOVE_ORDINARY_ENERGY,
                                            COST_MOVE_ORDINARY_TIME);
                        }

                        if (connType == '2' && !lift2Operational) {
                            --emergencyTripsLeft;
                        }
                        
                        // Update player location only after successful validation
                        currentFloor = newFloor;
                        currentRoom = newRoom;

                        std::cout<<"Moved successfully to Floor "<<currentFloor
                                <<", Room "<<currentRoom << "."<<endl;

                        return true;
}







bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score) {

                            int f=currentFloor - 1;
                            int r=currentRoom - 1;

                            std::cout<<"\nInspecting Floor " <<currentFloor<<", Room "<<currentRoom<<endl;

                            if (entityCount==0) {
                                std::cout<<"Nothing here."<<endl;
                            }
                            else {
                                for (int i=0; i<entityCount; i++) {

                                    char entity=roomEntities[f][r][i];

                                    int clueObjective = -1;

                                    if (entity == ENT_CLUE_4)
                                        clueObjective = OBJ_CLUE_4;
                                    else if (entity == ENT_CLUE_2)
                                        clueObjective = OBJ_CLUE_2;
                                    else if (entity == ENT_CLUE_7)
                                        clueObjective = OBJ_CLUE_7;

                                    if (clueObjective != -1 && !objectives[clueObjective]) {
                                        objectives[clueObjective] = true;
                                        applyScoreDelta(score, SCORE_CLUE_FOUND);
                                    }

                                    if (entity!=ENT_NONE) {
                                        std::cout<<getEntityName(entity)<<" ("<<entity<<")"<<endl;
                                    }
                                }
                            }

                            applyResourceDelta(energy, time,COST_INSPECT_ENERGY,COST_INSPECT_TIME);

                            std::cout<<"Inspection completed."<<endl;

                            return true;
}




bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]) {

                            int f=currentFloor - 1;
                            int r=currentRoom - 1;
                            int foundIndex=-1;

                            // Find the requested item in the room
                            for (int i=0; i<entityCount; i++) {
                                if (roomEntities[f][r][i]==itemSymbol) {
                                    foundIndex=i;
                                    break;
                                }
                            }

                            if (foundIndex==-1) {
                                std::cout<<"That item is not here."<<endl;
                                return false;
                            }

                            // Check whether the entity can be collected
                            if (itemSymbol=='~' || itemSymbol=='!' || itemSymbol==';') {
                                std::cout<<"This object cannot be collected."<<endl;
                                return false;
                            }

                            if (itemSymbol == '^' && !objectives[OBJ_CABINET_UNLOCKED]) {
                                cout << "UNLOCK CABINET FIRST" << endl;
                                return false;
                            }

                            if (itemSymbol == ENT_CLUE_4 ||
                                itemSymbol == ENT_CLUE_2 ||
                                itemSymbol == ENT_CLUE_7) {
                                cout << "Inspect the clue instead." << endl;
                                return false;
                            }

                            // Resource pickups apply immediately
                            if (itemSymbol == ENT_ENERGY_PACK ||
                                itemSymbol == ENT_EMERGENCY_TOOLKIT ||
                                itemSymbol == ENT_OBSERVATION_TOKEN) {

                                if (itemSymbol == ENT_ENERGY_PACK)
                                    energy = clampInt(energy + BONUS_ENERGY_PACK, 0, MAX_ENERGY);
                                else if (itemSymbol == ENT_EMERGENCY_TOOLKIT)
                                    energy = clampInt(energy + BONUS_EMERGENCY_TOOLKIT, 0, MAX_ENERGY);
                                else
                                    time = clampInt(time + BONUS_OBSERVATION_TOKEN, 0, MAX_TIME);

                                for (int i = foundIndex; i < entityCount - 1; ++i)
                                    roomEntities[f][r][i] = roomEntities[f][r][i + 1];

                                roomEntities[f][r][entityCount - 1] = ENT_NONE;
                                --entityCount;
                                cout << "Resource collected." << endl;
                                return true;
                            }

                            // Check inventory capacity
                            if (inventoryCount >= MAX_INVENTORY_CAPACITY) {
                                std::cout << "Inventory full." << endl;
                                return false;
                            }

                            // Add item to inventory
                            inventory[inventoryCount] = itemSymbol;
                            inventoryCount++;

                            // Remove item from room by shifting remaining entities
                            for (int i = foundIndex; i < entityCount - 1; i++) {
                                roomEntities[f][r][i] = roomEntities[f][r][i + 1];
                            }

                            roomEntities[f][r][entityCount - 1] = ENT_NONE;
                            entityCount--;

                            // Update objectives and award points
                            if (itemSymbol == '<') {
                                objectives[OBJ_MASTER_KEY] = true;
                                applyScoreDelta(score, SCORE_KEY_COLLECT);
                            }
                            else if (itemSymbol == '*') {
                                objectives[OBJ_FUSE_COLLECTED] = true;
                            }
                            else if (itemSymbol == '(') {
                                objectives[OBJ_LIFT_PASS] = true;
                                applyScoreDelta(score, SCORE_LIFT_PASS);
                            }
                            else if (itemSymbol == '@') {
                                objectives[OBJ_CAT_CARRIER] = true;
                               }
                            else if (itemSymbol=='^'){
                                objectives[OBJ_TRAIN_KEY]=true;
                                applyScoreDelta(score, SCORE_TRAIN_KEY);
                            }

                            // Apply collection resource cost
                            applyResourceDelta(energy, time,
                                            COST_ITEM_PICKUP_ENERGY,
                                            COST_ITEM_PICKUP_TIME);

                            std::cout << "Collected " << getEntityName(itemSymbol) << "." << endl;

                            return true;
}






bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES]){
                        if (currentFloor < 1 || currentFloor > NUM_FLOORS ||
                            currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR ||
                            objectives == nullptr || inventory == nullptr) {
                            return false;
                        }

                        if (!hasItem(inventory, inventoryCount, itemSymbol)) {
                            return false;
                        }

                        if (itemSymbol == ENT_FUSE) {
                            if (currentFloor == 3 && currentRoom == 4 && !objectives[OBJ_FUSE_INSTALLED]) {
                                if (!removeItem(inventory, inventoryCount, ENT_FUSE)) {
                                    return false;
                                }
                                objectives[OBJ_FUSE_INSTALLED] = true;
                                objectives[OBJ_LIFT2_ACTIVE] = true;
                                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                                applyScoreDelta(score, SCORE_INSTALL_FUSE);
                                return true;
                            }
                            return false;
                        }

                        if (itemSymbol == ENT_MEDICAL_KIT) {
                            if (currentFloor == 4 && currentRoom == 1 && !objectives[OBJ_PASSENGER_RESCUED]) {
                                if (!removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT)) {
                                    return false;
                                }
                                objectives[OBJ_PASSENGER_RESCUED] = true;
                                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                                applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
                                return true;
                            }
                            return false;
                        }

                        if (itemSymbol == ENT_CAT_CARRIER) {
                            if (currentFloor == 3 && currentRoom == 3 && !objectives[OBJ_CAT_SECURED]) {
                                if (!removeItem(inventory, inventoryCount, ENT_CAT_CARRIER)) {
                                    return false;
                                }
                                objectives[OBJ_CAT_CARRIER] = true;
                                objectives[OBJ_CAT_SECURED] = true;
                                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                                applyScoreDelta(score, SCORE_SECURE_CAT);
                                return true;
                            }
                            return false;
                        }

                        if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
                            if (currentFloor == 5 && currentRoom == 2 && !objectives[OBJ_TRAIN_PREPARED]) {
                                if (!removeItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY)) {
                                    return false;
                                }
                                objectives[OBJ_TRAIN_PREPARED] = true;
                                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                                applyScoreDelta(score, SCORE_PREPARE_TRAIN);
                                return true;
                            }
                            return false;
                        }

                        return false;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount) {
                                (void)entityCount;
                                if (code == nullptr || objectives == nullptr || roomEntities == nullptr) {
                                    return false;
                                }
                                if (currentFloor < 1 || currentFloor > NUM_FLOORS ||
                                    currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR) {
                                    return false;
                                }

                                if (currentFloor != 5 || currentRoom != 1) {
                                    return false;
                                }

                                if (objectives[OBJ_CABINET_UNLOCKED]) {
                                    return false;
                                }

                                if (!verifyCabinetCode(code, objectives)) {
                                    return false;
                                }

                                objectives[OBJ_CABINET_UNLOCKED] = true;
                                applyScoreDelta(score, SCORE_CABINET_UNLOCK);

                                return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
                if (energy <= 0 || time <= 0) {
                    return true;
                }

                if (objectives != nullptr) {
                    if (objectives[OBJ_MISSION_FAILED] || objectives[OBJ_MISSION_WON]) {
                        return true;
                    }

                    if (objectives[OBJ_PASSENGER_RESCUED] && objectives[OBJ_CAT_SECURED] && objectives[OBJ_TRAIN_PREPARED]) {
                        return true;
                    }
                }

                return false;
}
