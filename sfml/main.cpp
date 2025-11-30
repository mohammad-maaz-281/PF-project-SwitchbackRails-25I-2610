#include "app.h"
#include "../core/simulation_state.h"
#include "../core/simulation.h"
#include "../core/io.h"
#include <iostream>
#include <string>

using namespace std;

// ============================================================================
// MAIN.CPP - Graphical User Interface (GUI) Mode
// ============================================================================

int main(int argc, char* argv[]) {
    
    // 1. Handle Arguments
    string levelFile = "data/levels/complex_network.lvl"; // Default
    if (argc > 1) {
        levelFile = argv[1];
    } 

    cout << "--- SWITCHBACK RAILS (GUI MODE) ---" << endl;
    cout << "Loading Level: " << levelFile << endl;

    // 2. Initialize Core Logic (Physics, Map, Trains)
    initializeSimulation(levelFile); 

    if (row == 0) {
        cout << "Error: Failed to load level file." << endl;
        return 1;
    }

    // 3. Initialize Graphics (Window, Sprites)
    if (!initializeApp()) {
        cout << "CRITICAL ERROR: Failed to initialize graphics." << endl;
        cout << "Make sure the 'Sprites' folder is in the same directory as the executable." << endl;
        return 1;
    }

    cout << "Simulation Loaded. Window Opening..." << endl;
    cout << "Controls: [SPACE] Pause/Run, [.] Step, [ESC] Exit" << endl;

    // 4. Start the Visual Loop
    runApp();

    // 5. Cleanup
    cleanupApp();
    
    // 6. Write final metrics before exit
    writeMetrics();
    
    // 7. Print Final Stats to Console
    cout << "---------------------------------" << endl;
    cout << "Simulation Closed." << endl;
    cout << "Arrived: " << count_finish << endl;
    cout << "Crashed: " << count_crashed << endl;
    
    return 0;
}