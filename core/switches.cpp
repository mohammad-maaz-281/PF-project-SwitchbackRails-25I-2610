#include "switches.h"
#include "simulation_state.h"
#include "grid.h"
#include "io.h"
#include "trains.h"
#include<iostream>
using namespace std;

// ============================================================================
// SWITCHES.CPP - Switch management
// ============================================================================

// ----------------------------------------------------------------------------
// UPDATE SWITCH COUNTERS (PHASE 3)
// ----------------------------------------------------------------------------
void updateSwitchCounters(int switch_id,int from_dir) {

    if (switch_id < 0 || switch_id >= max_switch) 
        return;
    
    int dir_idx = from_dir;

    if (dir_idx < 0 || dir_idx >= 4) 
        dir_idx = 0;

    int mode = switch_mode[switch_id];
    // If mode is 0 (Global), always use index 0. If mode > 0 (Directional), use direction index.
    int idx = (mode == 0) ? 0 : dir_idx; 

    switch_counters[switch_id][idx]++;

}

// ----------------------------------------------------------------------------
// QUEUE SWITCH FLIPS (PHASE 4)
// ----------------------------------------------------------------------------
// Queue flips when counters hit K. This happens BEFORE movement, but the flip
// is only APPLIED after movement, ensuring deterministic routing.
// ----------------------------------------------------------------------------
void queueSwitchFlips() {

    const int NUM_DIR = 4;

    for (int i = 0; i <  max_switch; ++i)
    {
        for (int d = 0; d < NUM_DIR; ++d)
        {
            // Check if K is set for this direction/mode and the counter has been hit
            if (k_value[i][d] > 0 && switch_counters[i][d] >= k_value[i][d])
            {
                switch_flip[i] =true; // Queue the flip
                switch_counters[i][d] = 0; // Reset the counter
                // Break after the first flip condition is met for switch 'i'
                if (switch_mode[i] == 0) break; 
            }
        }
        
    }
    
}

// ----------------------------------------------------------------------------
// APPLY DEFERRED FLIPS (PHASE 9 - LAST STEP)
// ----------------------------------------------------------------------------
// Apply queued flips after movement and other effects.
// ----------------------------------------------------------------------------
void applyDeferredFlips() {

    for (int i = 0; i < max_switch; ++i)
    {
        if (switch_flip[i])
        {
            switch_state[i]=1- switch_state[i]; // Toggle 0 <-> 1
            switch_flip[i] = false; // Reset the queue flag

        }
    }
    
}

// ----------------------------------------------------------------------------
// UPDATE SIGNAL LIGHTS (PHASE 4)
// ----------------------------------------------------------------------------
void updateSignalLights() {

    for (int s=0;s < max_switch; s++)
    {
        int sw_r = -1,sw_c = -1;
        bool found = false;

        // Find the switch location
        for(int r = 0;r< row && !found;r++) {
            for (int c =0;c < col;c++) {
                if(grid[r][c] == (char)('A'+ s)){
                    sw_r = r;
                    sw_c = c;
                    found = true;
                    break;
                }
            }

        }

        if (!found) {
            signal_color[s]=2; // SIGNAL_GREEN (assuming 0=Red, 1=Yellow, 2=Green)
            continue;
        }


        int best_dist = 1000;
        for (int t = 0; t < schedule_train; t++)
        {
            if(!train_active[t])continue;
            
            int dr = abs(train_row[t]- sw_r);
            int dc = abs(train_col[t]- sw_c);
            int cheb = (dr > dc) ? dr : dc; // Chebyshev distance
            
            if (cheb < best_dist) best_dist = cheb;
            if (best_dist == 0) break;    // Train is on the switch
        }

        // Signal color based on Chebyshev distance
        // Assuming 0=RED, 1=YELLOW, 2=GREEN based on standard signals
        if (best_dist == 0){
            signal_color[s] = 0;    // RED: Train is on the switch
        }else if (best_dist <= 2) {   
            signal_color[s] = 1;    // YELLOW: Train is within 2 tiles (3x3 zone)
        } else {
             signal_color[s] = 2;   // GREEN: Train is far away
        }
        
    }
}

// ----------------------------------------------------------------------------
// TOGGLE SWITCH STATE (Manual)
// ----------------------------------------------------------------------------
void toggleSwitchState(int switch_id) {
    if(switch_id <0 || switch_id>=max_switch){           
        return;
    }

    switch_state[switch_id] = 1 - switch_state[switch_id];      
     
    halt_timer[switch_id] = 3; // triger halt [ticks 3]
    
    cout << "MANUAL OVERRIDE : SWITCH "<<(char)('A'+ switch_id)<< "Flipped! Emergency Halt Active" << endl;


} 

// ----------------------------------------------------------------------------
// GET SWITCH STATE FOR DIRECTION
// ----------------------------------------------------------------------------
int getSwitchStateForDirection(int switch_id , int train_dir) {

     if (switch_id < 0 || switch_id >= max_switch) {        
        return 0;  
    }

     return switch_state[switch_id];      // Returns 0 (Straight) or 1 (Turn)

}

