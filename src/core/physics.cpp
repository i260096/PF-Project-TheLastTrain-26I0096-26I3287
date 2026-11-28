#include "physics.h"
#include "switches.h"
#include "util.h"

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType) {
    outConnType = CONN_NONE;

    // Reject out-of-range floor or room indices before indexing arrays.
    if (fromF < 0 || fromF >= NUM_FLOORS || fromR < 0 || fromR >= ROOMS_PER_FLOOR) {
        return false;
    }
    if (toF < 0 || toF >= NUM_FLOORS || toR < 0 || toR >= ROOMS_PER_FLOOR) {
        return false;
    }
    // Moving to the exact same room is not a valid transition.
    if (fromF == toF && fromR == toR) {
        return false;
    }

    // Same-floor movement: only adjacent rooms (difference of 1) can be directly connected.
    if (fromF == toF) {
        int step = toR - fromR;
        if (step == 1 || step == -1) {
            // Between room index r and r+1 sits horizontalConn[floor][r].
            int wallIndex = (step == 1) ? fromR : toR;
            char link = horizontalConn[fromF][wallIndex];
            if (link == CONN_DOOR ||
                link == CONN_WINDOW ||
                link == CONN_LOCKED_DOOR ||
                link == CONN_SOLID_WALL ||
                link == '1' ||
                link == '2') {
                outConnType = link;
                return true;
            }
        }
        return false;
    }

    // Vertical staircases (0-based): S1 (0,0)<->(1,0), S2 (1,0)<->(2,0), S3 (3,0)<->(4,0).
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

    // Lift 2 connects room index 3 (R4) across floors 1, 3, and 4 (F2, F4, F5).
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

// Determines whether the player is allowed to cross connType into (targetFloor, targetRoom).
bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational) {
    if (targetFloor < 0 || targetFloor >= NUM_FLOORS ||
        targetRoom < 0 || targetRoom >= ROOMS_PER_FLOOR) {
        return false;
    }

    // Walls and unconnected slots can never be traversed.
    if (connType == CONN_NONE || connType == CONN_SOLID_WALL) {
        return false;
    }

    // Standard doors, windows, and Lift 1 ('1') have no item/lock gate here.
    if (connType == CONN_DOOR || connType == CONN_WINDOW || connType == '1') {
        return true;
    }

    // Locked doors require the Master Key in the player's inventory.
    if (connType == CONN_LOCKED_DOOR) {
        return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
    }

    // Lift 2 ('2') requires valid shaft stops and either Lift Pass + operational lift or emergency trips.
    if (connType == '2') {
        if (targetRoom != 3 ||
            (targetFloor != 1 && targetFloor != 3 && targetFloor != 4)) {
            return false;
        }
        if (lift2Operational && !hasItem(inventory, inventoryCount, ENT_LIFT_PASS)) {
            return false;
        }
        // switches.h expects 1-based floor numbers (1..5), so convert from 0-based indices.
        int originFloor = (targetFloor == 1) ? 3 : 1;
        return canUseLift2(originFloor + 1, targetFloor + 1,
                           lift2Operational, emergencyTripsLeft);
    }

    return false;
}

// Adjusts energy and time by delta values while clamping both within [0, MAX_*].
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time = clampInt(time + deltaTime, 0, MAX_TIME);
}

// Adds deltaScore to score without letting the total drop below INITIAL_SCORE.
void applyScoreDelta(int& score, int deltaScore) {
    score += deltaScore;
    if (score < INITIAL_SCORE) {
        score = INITIAL_SCORE;
    }
}

