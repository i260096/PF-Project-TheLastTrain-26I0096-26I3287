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