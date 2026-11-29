#include "physics.h"
#include "switches.h"
#include "util.h"

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType) {
    outConnType = CONN_NONE;

    
    if (fromF < 1 || fromF > NUM_FLOORS || fromR < 1 || fromR > ROOMS_PER_FLOOR) {
        return false;
    }
    if (toF < 1 || toF > NUM_FLOORS || toR < 1 || toR > ROOMS_PER_FLOOR) {
        return false;
    }
    
    if (fromF == toF && fromR == toR) {
        return false;
    }

    
    bool lift1Origin = (fromF == 1 || fromF == 2) && (fromR == 2 || fromR == 3);
    bool lift1Dest = (toF == 1 || toF == 2) && (toR == 2 || toR == 3);

    if (lift1Origin && lift1Dest) {
        outConnType = '1';
        return true;
    }

    if (fromF == toF) {
        int step = toR - fromR;
        if (step == 1 || step == -1) {
            
            int wallIndex = (step == 1) ? fromR - 1 : toR - 1;
            char link = horizontalConn[fromF - 1][wallIndex];
            if (link == CONN_DOOR || link == CONN_WINDOW ||  link == CONN_LOCKED_DOOR || link == CONN_SOLID_WALL || link == '1' || link == '2') {
                outConnType = link;
                return true;
            }
        }
        return false;
    }

    
    bool stairLink =
        ((fromF == 1 && fromR == 1 && toF == 2 && toR == 1) ||
         (fromF == 2 && fromR == 1 && toF == 1 && toR == 1)) ||
        ((fromF == 2 && fromR == 1 && toF == 3 && toR == 1) ||
         (fromF == 3 && fromR == 1 && toF == 2 && toR == 1)) ||
        ((fromF == 4 && fromR == 1 && toF == 5 && toR == 1) ||
         (fromF == 5 && fromR == 1 && toF == 4 && toR == 1));

    if (stairLink) {
        outConnType = CONN_DOOR;
        return true;
    }

    bool lift2Origin = (fromF == 2 && fromR == 4) ||
                       (fromF == 4 && fromR == 4) ||
                       (fromF == 5 && fromR == 4);
    bool lift2Dest = (toF == 2 && toR == 4) ||
                     (toF == 4 && toR == 4) ||
                     (toF == 5 && toR == 4);

    if (lift2Origin && lift2Dest) {
        outConnType = '2';
        return true;
    }

    return false;
}


bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational) {
    if (targetFloor < 1 || targetFloor > NUM_FLOORS ||
        targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR) {
        return false;
    }

   
    if (connType == CONN_NONE || connType == CONN_SOLID_WALL) {
        return false;
    }

    
    if (connType == CONN_DOOR || connType == CONN_WINDOW || connType == '1') {
        return true;
    }

    
    if (connType == CONN_LOCKED_DOOR) {
        return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
    }


    if (connType == '2') {
        if (targetRoom != 4 ||
            (targetFloor != 2 && targetFloor != 4 && targetFloor != 5)) {
            return false;
        }
        if (lift2Operational && !hasItem(inventory, inventoryCount, ENT_LIFT_PASS)) {
            return false;
        }
        
        int originFloor = (targetFloor == 2) ? 4 : 2;
        return canUseLift2(originFloor, targetFloor,
                           lift2Operational, emergencyTripsLeft);
    }

    return false;
}


void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time = clampInt(time + deltaTime, 0, MAX_TIME);
}


void applyScoreDelta(int& score, int deltaScore) {
    score += deltaScore;
    if (score < 0) {
        score = 0;
    }
}


bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
    if (inventory == nullptr || inventoryCount <= 0) {
        return false;
    }
    int count = (inventoryCount > MAX_INVENTORY_CAPACITY) ? MAX_INVENTORY_CAPACITY : inventoryCount;
    for (int idx = 0; idx < count; ++idx) {
        if (inventory[idx] == itemSymbol) {
            return true;
        }
    }
    return false;
}


bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    if (inventory == nullptr || itemSymbol == ENT_NONE) {
        return false;
    }
    if (inventoryCount < 0) {
        inventoryCount = 0;
    }
    if (inventoryCount >= MAX_INVENTORY_CAPACITY) {
        return false;
    }
    inventory[inventoryCount] = itemSymbol;
    ++inventoryCount;
    return true;
}


bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    if (inventory == nullptr || inventoryCount <= 0 || itemSymbol == ENT_NONE) {
        return false;
    }
    int count = (inventoryCount > MAX_INVENTORY_CAPACITY) ? MAX_INVENTORY_CAPACITY : inventoryCount;
    for (int idx = 0; idx < count; ++idx) {
        if (inventory[idx] == itemSymbol) {
            
            for (int shift = idx; shift < count - 1; ++shift) {
                inventory[shift] = inventory[shift + 1];
            }
            inventory[count - 1] = ENT_NONE;
            --inventoryCount;
            return true;
        }
    }
    return false;
}