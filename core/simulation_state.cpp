#include "simulation_state.h"
#include <string>
using namespace std;

// ============================================================================
// SIMULATION_STATE.CPP - Global state definitions
// ============================================================================

// ----------------------------------------------------------------------------
// GRID
// ----------------------------------------------------------------------------

char grid[max_row][max_col]; // layout of my map
int row = 0;                 // rows of my map reading by lvl file
int col = 0;                 // col of my map reading by lvl file
int seed = 0;




// ----------------------------------------------------------------------------
// TRAINS
// ----------------------------------------------------------------------------
int train_id[max_train];
bool train_active[max_train];
int train_destination_row[max_train];
int train_destination_col[max_train];
int train_spawn[max_train];
int train_direction[max_train];
int train_row[max_train];        
int train_col[max_train];
int train_color[max_train];
int train_delay[max_train]; // Safety buffer delay counter
int count_crashed = 0;

// ----------------------------------------------------------------------------
// SWITCHES
// ----------------------------------------------------------------------------
int switch_mode[max_switch];
bool switch_flip[max_switch]; // Using the queued name from the plan
int switch_counters[max_switch][direction];
int k_value[max_switch][direction];
int switch_state[max_switch];
int halt_timer[max_switch]; 
int signal_color[max_switch];


// ----------------------------------------------------------------------------
// SPAWN AND DESTINATION POINTS
// ----------------------------------------------------------------------------

// ----------------------------------------------------------------------------
// SIMULATION PARAMETERS
// ----------------------------------------------------------------------------
int tick = 0;
int count_finish = 0;
int schedule_train = 0;
int dir_up = 0;
int dir_right = 1; // using  different values because they all point to different indexes
int dir_down = 2;
int dir_left = 3;
// ----------------------------------------------------------------------------
// METRICS
// ----------------------------------------------------------------------------

// ----------------------------------------------------------------------------
// EMERGENCY HALT
// ----------------------------------------------------------------------------

// ============================================================================
// INITIALIZE SIMULATION STATE
// ============================================================================
// ----------------------------------------------------------------------------
// Resets all global simulation state.
// ----------------------------------------------------------------------------
// Called before loading a new level.
// ----------------------------------------------------------------------------
void initializeSimulationState()
{
    // reseting variables
    row = 0;
    col = 0;
    tick = 0;
    schedule_train= 0;
    count_finish = 0;

    // reseting map
    for (int r = 0; r < max_row; r++)
    {
        for (int c = 0; c < max_col; c++)
        {
            grid[r][c] = ' '; // assign ' ' to each index to remove garbage value
        }
    }
    // reseting trains
    count_crashed = 0;
    for (int i = 0; i < max_train; i++)
    {
        train_active[i] = false; // will tell which index is not active
        train_id[i] = -1;        // will give idea that which indexes are unassigned
        train_color[i] = 0;
        train_delay[i] = 0;     // reset safety buffer delay

    }

    for (int i = 0; i < max_switch; i++)
    {
        switch_state[i] = 0; // assign 0 to each state
        switch_flip[i] = false;
          halt_timer[i] = 0;  //reseting the timer

          signal_color[i] = 2; // default to green hi hoga naw

        // Reset counters and K-values
        for (int d = 0; d < direction; d++)
        {
            switch_counters[i][d] = 0;
        }
    }
}