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

   