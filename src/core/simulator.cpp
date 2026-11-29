#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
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
                        clearScreen();
                        renderDashboard(playerFloor, playerRoom, energy, time, score,
                                        inventory, inventoryCount,emergencyTripsLeft);
                        renderAsciiBuilding(playerFloor, playerRoom);
                        cout<<"COMMAND MENU"<<endl;
                        cout<<"M = Move"<<endl;
                        cout<<"I = Inspect"<<endl; 
                        cout<<"C = Collect"<<endl;
                        cout<<"U = Use"<<endl;
                        cout<<"B = Cabinet Code"<<endl;
                        cout<<"S = Save"<<endl;
                        cout<<"L = Load"<<endl;
                        cout<<"Q = Quit"<<endl;
                        
                        char command;
                        if (!(cin >> command)) break;

                        if (command=='q' || command=='Q')
                            running=false;
                        else if (command=='m' || command=='M') {
                            // Movement handler will go here
                        }
                        else if (command=='i' || command=='I') {
                            // Inspection handler will go here
                        }
                        else if (command=='c' || command=='C') {
                            // Collection handler will go here
                        }
                        else if (command=='u' || command=='U') {
                            // Item usage handler will go here
                        }
                        else if (command=='b' || command=='B') {
                            // Cabinet code handler will go here
                        }
                        else if (command=='s' || command=='S') {
                            // Save handler will go here
                        }
                        else if (command=='l' || command=='L') {
                            // Load handler will go here
                        }
                        else {
                            cout<<"Invalid command."<<endl;
                        }

                        if (running) {
                            cout<<endl<<"Press Enter to continue...";
                            cin.ignore(10000, '\n');
                            cin.get();
                        }
                        

                    }

                   }

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES]) {
    if (currentFloor < 0 || currentFloor >= NUM_FLOORS ||
        currentRoom < 0 || currentRoom >= ROOMS_PER_FLOOR ||
        objectives == nullptr || inventory == nullptr) {
        return false;
    }

    if (!hasItem(inventory, inventoryCount, itemSymbol)) {
        return false;
    }

    if (itemSymbol == ENT_FUSE) {
        if (currentFloor == 2 && currentRoom == 3 && !objectives[OBJ_FUSE_INSTALLED]) {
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
        if (currentFloor == 3 && currentRoom == 0 && !objectives[OBJ_PASSENGER_RESCUED]) {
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
        if (currentFloor == 2 && currentRoom == 2 && !objectives[OBJ_CAT_SECURED]) {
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
        if (currentFloor == 4 && currentRoom == 1 && !objectives[OBJ_TRAIN_PREPARED]) {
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
    if (code == nullptr || objectives == nullptr || roomEntities == nullptr) {
        return false;
    }
    if (currentFloor < 0 || currentFloor >= NUM_FLOORS || currentRoom < 0 || currentRoom >= ROOMS_PER_FLOOR) {
        return false;
    }

    if (currentFloor != 4 || currentRoom != 0) {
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

    if (entityCount < 0) {
        entityCount = 0;
    }
    if (entityCount < MAX_ENTITIES_PER_ROOM) {
        roomEntities[currentFloor][currentRoom][entityCount] = ENT_CABINET_TRAIN_KEY;
        ++entityCount;
    }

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