#include "simulation.h"
#include "simulation_state.h"
#include "trains.h"
#include "switches.h"
#include "io.h"
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <cmath>
using namespace std;

// ==========================================================================
// SIMULATION.CPP - Implementation of main simulation logic
// ============================================================================


void initializeSimulation(string filename)
{
    initializeSimulationState();

    if (!loadLevelFile(filename)) {
        cout << "Error opening file" << endl;
        exit(1);
    }

    initializeLogFiles();

    srand(seed);
    
}

// ----------------------------------------------------------------------------
// SIMULATE ONE TICK
// ----------------------------------------------------------------------------

void simulateOneTick()
{
    if (row == 0)  //when row 0 hogi toh function khtm hoga kynky row 0 mtlb initialization mein koi glti hai
        return;

    // Phase 1: Spawn trains scheduled for this tick
    spawnTrainsForTick();   

    // Phase 2: Route Determination - calculate next position for each train
    determineAllRoutes(); 

    // Phase 3: Update switch counters for trains entering switches
    updateSwitchesForScheduledMoves();

    // Phase 4: Queue switch flips when counters reach K
    queueSwitchFlips();    

    // Phase 5: Collision Detection - must happen before movement
    detectCollisions();

    // Phase 6: Move all trains (after collisions resolved)
    moveAllTrains();    

    // Phase 7: Check arrivals
    checkArrivals();

    // Phase 8: Apply deferred flips (after movement)
    applyDeferredFlips();   

    // Phase 9: Update systems
    updateEmergencyHalt();
    updateSignalLights();

    // Phase 10: Logging
    logTrainTrace();
    logSwitchState();
    logSignalState();

    tick++;   //tick mein inc kryga toh hi train move hogi naw
}

// ----------------------------------------------------------------------------
// CHECK IF SIMULATION IS COMPLETE
// ----------------------------------------------------------------------------

bool isSimulationComplete()
{
    return ((count_finish + count_crashed) >= schedule_train); // simulation complete hi tb hogi jb finish traiin = hun schedule train ke
}

