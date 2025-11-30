#ifndef SIMULATION_STATE_H
#define SIMULATION_STATE_H


// ============================================================================
// SIMULATION_STATE.H - Global constants and state
// ============================================================================
// Global constants and arrays used by the game.
// ============================================================================

// ----------------------------------------------------------------------------
// GRID CONSTANTS
// ----------------------------------------------------------------------------
   const int max_row = 100;
   const int max_col = 100;

// ----------------------------------------------------------------------------
// TRAIN CONSTANTS
// ----------------------------------------------------------------------------
   const int max_train = 100;

// ----------------------------------------------------------------------------
// SWITCH CONSTANTS
// ----------------------------------------------------------------------------
   const int max_switch = 26;
   const int direction = 4; 

// ----------------------------------------------------------------------------
// WEATHER CONSTANTS
// ----------------------------------------------------------------------------


// ----------------------------------------------------------------------------
// SIGNAL CONSTANTS
// ----------------------------------------------------------------------------


// ----------------------------------------------------------------------------
// GLOBAL STATE: GRID
// ----------------------------------------------------------------------------
   extern char grid[max_row][max_col];

// ----------------------------------------------------------------------------
// GLOBAL STATE: TRAINS
// ----------------------------------------------------------------------------
   extern int train_id[max_train]; //unique of id of eah train
   extern int train_row[max_train]; //store unique x cordinate for each train          
   extern int train_col[max_train]; //store unique y cordinate for each train         
   extern int train_direction[max_train]; //define where train will move
   extern int train_spawn[max_train]; //define where train will spawn
   extern bool train_active[max_train]; // will check the train is active or not
   extern int train_destination_row[max_train]; // will check the x cordinate of train destination
   extern int train_destination_col[max_train]; // will check the y cordinate of train destination
   extern int train_color[max_train];
   extern int train_delay[max_train]; // Safety buffer delay counter (1 tick delay on = tiles)
   extern int count_crashed;

// ----------------------------------------------------------------------------
// GLOBAL STATE: SWITCHES (A-Z mapped to 0-25)
// ----------------------------------------------------------------------------
   extern int switch_mode[max_switch]; // check the switch mode it's per_dir or global
   extern int k_value[max_switch][direction]; 
   extern int switch_counters[max_switch][direction]; // Added: Counts entries
   extern bool switch_flip[max_switch]; //check the switch fliped or not
   extern int switch_state[max_switch]; 
   extern int signal_color[max_switch];   //will store color of signl  o for red 1 for yellow and 2 for green   
 
// ----------------------------------------------------------------------------
// GLOBAL STATE: SPAWN POINTS
// ----------------------------------------------------------------------------


// ----------------------------------------------------------------------------
// GLOBAL STATE: DESTINATION POINTS
// ----------------------------------------------------------------------------


// ----------------------------------------------------------------------------
// GLOBAL STATE: SIMULATION PARAMETERS
// ----------------------------------------------------------------------------
   extern int dir_up ;
   extern int dir_right ;
   extern int dir_down ;
   extern int dir_left ;
   extern int row ; //define actual rows by reading data from files
   extern int col ; //define actual rows by reading data from files
   extern int seed ; //random number genrator will define the starting point by rading data from file
   extern int tick ; //will increment every time when train move by 1 tick
   extern int count_finish ; // will count how much trains were cross finish line
   extern int schedule_train; //will load the number of trains from lvl file

// ----------------------------------------------------------------------------
// GLOBAL STATE: METRICS
// ----------------------------------------------------------------------------


// ----------------------------------------------------------------------------
// GLOBAL STATE: EMERGENCY HALT
// ----------------------------------------------------------------------------


extern int halt_timer[max_switch];

// ----------------------------------------------------------------------------
// INITIALIZATION FUNCTION

// ----------------------------------------------------------------------------
// Resets all state before loading a new level.
void initializeSimulationState();



#endif
