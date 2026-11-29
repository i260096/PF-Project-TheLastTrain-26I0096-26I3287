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
                            handleCollectCommand(itemSymbol, playerFloor, playerRoom, energy, time, score,
                                                roomEntities, entityCounts[playerFloor-1][playerRoom-1],
                                                inventory, inventoryCount, objectives);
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
                        else if (command == 's' || command == 'S') {
                            if (saveGameStateToFile("out/savegame.txt",
                                                    playerFloor, playerRoom, energy, time, score,
                                                    inventory, inventoryCount, objectives,
                                                    emergencyTripsLeft, roomEntities, entityCounts)) {
                                std::cout << "Game saved." << endl;
                            } else {
                                std::cout << "Failed to save game." << endl;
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

                        if (running) {
                            std::cout<<endl<<"Press Enter to continue...";
                            cin.ignore(10000, '\n');
                            cin.get();
                        }
                        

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
                        if (newFloor < 1 || newFloor > NUM_FLOORS ||
                            newRoom < 1 || newRoom > ROOMS_PER_FLOOR) {
                            std::cout << "No room there." << endl;
                            return false;
                        }

                        // Convert game coordinates to array indices
                        int fromF = currentFloor - 1;
                        int fromR = currentRoom - 1;
                        int toF = newFloor - 1;
                        int toR = newRoom - 1;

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
                            std::std::cout << "You cannot pass through this connection." << endl;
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

                        // Update player location only after successful validation
                        currentFloor = newFloor;
                        currentRoom = newRoom;

                        std::std::cout << "Moved successfully to Floor " << currentFloor
                                << ", Room " << currentRoom << "." << endl;

                        return true;
}







bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score) {

                            int f = currentFloor - 1;
                            int r = currentRoom - 1;

                            (void)objectives;
                            (void)score;

                            std::cout << "\nInspecting Floor " << currentFloor
                                << ", Room " << currentRoom << endl;

                            if (entityCount == 0) {
                                std::cout << "Nothing here." << endl;
                            }
                            else {
                                for (int i = 0; i < entityCount; i++) {

                                    char entity = roomEntities[f][r][i];

                                    if (entity != ENT_NONE) {
                                        std::cout << getEntityName(entity) << " (" << entity << ")" << endl;
                                    }
                                }
                            }

                            applyResourceDelta(energy, time,
                                            COST_INSPECT_ENERGY,
                                            COST_INSPECT_TIME);

                            std::cout << "Inspection completed." << endl;

                            return true;
}




bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]) {

                            int f = currentFloor - 1;
                            int r = currentRoom - 1;

                            int foundIndex = -1;

                            // Find the requested item in the room
                            for (int i = 0; i < entityCount; i++) {
                                if (roomEntities[f][r][i] == itemSymbol) {
                                    foundIndex = i;
                                    break;
                                }
                            }

                            if (foundIndex == -1) {
                                std::cout << "That item is not here." << endl;
                                return false;
                            }

                            // Check whether the entity can be collected
                            if (itemSymbol == '~' || itemSymbol == '!' ||
                                itemSymbol == ';' || itemSymbol == '^') {
                                std::cout << "This object cannot be collected." << endl;
                                return false;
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
                            else if (itemSymbol == '4') {
                                objectives[OBJ_CLUE_4] = true;
                                applyScoreDelta(score, SCORE_CLUE_FOUND);
                            }
                            else if (itemSymbol == '2') {
                                objectives[OBJ_CLUE_2] = true;
                                applyScoreDelta(score, SCORE_CLUE_FOUND);
                            }
                            else if (itemSymbol == '7') {
                                objectives[OBJ_CLUE_7] = true;
                                applyScoreDelta(score, SCORE_CLUE_FOUND);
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
                      bool objectives[NUM_OBJECTIVES]);





bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount);





bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]);