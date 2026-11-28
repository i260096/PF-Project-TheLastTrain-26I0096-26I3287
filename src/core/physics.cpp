#include "physics.h"
#include "switches.h"
#include "util.h"

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType) {
    outConnType = CONN_NONE;

    
    if (fromF < 0 || fromF >= NUM_FLOORS || fromR < 0 || fromR >= ROOMS_PER_FLOOR) {
        return false;
    }
    if (toF < 0 || toF >= NUM_FLOORS || toR < 0 || toR >= ROOMS_PER_FLOOR) {
        return false;
    }
    
    if (fromF == toF && fromR == toR) {
        return false;
    }

    
    if (fromF == toF) {
        int step = toR - fromR;
        if (step == 1 || step == -1) {
            
            int wallIndex = (step == 1) ? fromR : toR;
            char link = horizontalConn[fromF][wallIndex];
            if (link == CONN_DOOR || link == CONN_WINDOW ||  link == CONN_LOCKED_DOOR || link == CONN_SOLID_WALL || link == '1' || link == '2') {
                outConnType = link;
                return true;
            }
        }
        return false;
    }

    
    bool stairLink =
        ((fromF == 0 && fromR == 0 && toF == 1 && toR == 0) ||
         (fromF == 1 && fromR == 0 && toF == 0 && toR == 0)) ||
        ((fromF == 1 && fromR == 0 && toF == 2 && toR == 0) ||
         (fromF == 2 && fromR == 0 && toF == 1 && toR == 0)) ||
        ((fromF == 3 && fromR == 0 && toF == 4 && toR == 0) ||
         (fromF == 4 && fromR == 0 && toF == 3 && toR == 0));

    if (stairLink) {
        outConnType = CONN_DOOR;
        return true;
    }

    bool lift2Origin = (fromF == 1 && fromR == 3) ||
                       (fromF == 3 && fromR == 3) ||
                       (fromF == 4 && fromR == 3);
    bool lift2Dest = (toF == 1 && toR == 3) ||
                     (toF == 3 && toR == 3) ||
                     (toF == 4 && toR == 3);

    if (lift2Origin && lift2Dest) {
        outConnType = '2';
        return true;
    }

    return false;
}


bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational) {
    if (targetFloor < 0 || targetFloor >= NUM_FLOORS ||
        targetRoom < 0 || targetRoom >= ROOMS_PER_FLOOR) {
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
        if (targetRoom != 3 ||
            (targetFloor != 1 && targetFloor != 3 && targetFloor != 4)) {
            return false;
        }
        if (lift2Operational && !hasItem(inventory, inventoryCount, ENT_LIFT_PASS)) {
            return false;
        }
        
        int originFloor = (targetFloor == 1) ? 3 : 1;
        return canUseLift2(originFloor + 1, targetFloor + 1,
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
    if (score < INITIAL_SCORE) {
        score = INITIAL_SCORE;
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
