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
