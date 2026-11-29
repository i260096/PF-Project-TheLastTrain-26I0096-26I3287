#include "logger.h"
#include "util.h"
#include <fstream>
#include <iostream>
using namespace std;

// File persistence for savegame.txt and game_summary.txt using primitive variables

void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory){
                                std::ofstream outFile(filename);
                                if (!outFile.is_open())
                                    return; //return if file cant open
                                
                                const char* objectiveNames[NUM_OBJECTIVES] = {
                                    "Master Key Collected",
                                    "Clue Digit 4 Found",
                                    "Clue Digit 2 Found",
                                    "Clue Digit 7 Found",
                                    "Cabinet Unlocked",
                                    "Train Key Collected",
                                    "Fuse Collected",
                                    "Fuse Installed",
                                    "Lift Pass Collected",
                                    "Lift 2 Activated",
                                    "Passenger Rescued",
                                    "Cat Carrier Collected",
                                    "Cat Secured",
                                    "Train Prepared",
                                    "Mission Won",
                                    "Mission Failed"
                                };

                                outFile<<"            GAME SUMMARY "<<endl;
                                outFile<<"Result: " << (victory ? "VICTORY" : "DEFEAT") << "\n";
                                outFile<<"Final Score: " << score << "\n";
                                outFile<<"Remaining Energy: " << remainingEnergy << "\n";
                                outFile<<"Remaining Time: " << remainingTime << "\n";

                                for (int i=0; i<NUM_OBJECTIVES; i++){
                                    if (objectives[i])
                                        outFile<<"[X]"<<" "<<objectiveNames[i]<<endl;
                                    else 
                                        outFile<<"[ ]"<<" "<<objectiveNames[i]<<endl;
                                }
                                
                                outFile.close();

                            }




bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){

                        std::ofstream file(filename);

                        if (!file.is_open())
                            return false;

                        // saving player stats
                        file<<playerFloor<< " " <<playerRoom<<std::endl;
                        file<<energy<<" "<<time<<" "<<score<<std::endl;
                        file<<emergencyTripsLeft<<std::endl;

                        // inventory save
                        file<<inventoryCount<<std::endl;

                        for (int i = 0; i < inventoryCount; i++)
                            file<<inventory[i]<<" ";

                        file<<std::endl;

                        // save objecttives
                        for (int i=0; i<NUM_OBJECTIVES; i++)
                            file<<objectives[i]<<" ";

                        file<<std::endl;

                        // save entities in every room
                        for (int i=0; i<NUM_FLOORS; i++) {
                            for (int j=0; j<ROOMS_PER_FLOOR; j++) {
                                file<<entityCounts[i][j]<<" ";

                                for (int k=0; k<entityCounts[i][j]; k++)
                                    file<<roomEntities[i][j][k]<<" ";

                                file<<std::endl;
                            }
                        }
                        file.close();
                        return true;
                    }
                         