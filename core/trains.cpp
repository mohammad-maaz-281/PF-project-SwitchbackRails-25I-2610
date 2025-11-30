#include "trains.h"
#include "simulation_state.h"
#include "grid.h"
#include "switches.h"
#include <cstdlib>
#include <iostream>
#include <unistd.h> //for sleep
#include <cmath>
using namespace std;

// ============================================================================
// TRAINS.CPP - Train logic
// ============================================================================

// Static arrays for planned moves and movement signal
static int next_rows[max_train];    
static int next_cols[max_train];
static int next_dirs[max_train]; 
static bool should_move[max_train]; // Signal for train when to move or when not to move

// Calculates Manhattan Distance from current position to destination
int getDistance(int i) {       
    return abs(train_row[i] - train_destination_row[i]) + abs(train_col[i] - train_destination_col[i]);
}
// ----------------------------------------------------------------------------
// SPAWN TRAINS FOR CURRENT TICK
// ----------------------------------------------------------------------------
void spawnTrainsForTick() {
    for (int i = 0; i < schedule_train; i++) {
        if (train_active[i]) continue; 
        if (train_spawn[i] == tick) {   
            int spawn_r = train_row[i]; 
            int spawn_c = train_col[i];
            
            bool occupied = false;    
            for (int t = 0; t < schedule_train; t++) {
                if (train_active[t] && train_row[t] == spawn_r && train_col[t] == spawn_c) {
                    occupied = true; break;
                }
            }
            if (!occupied) {   
                train_active[i] = true;
                // cout << "Train " << i << " Spawned at " << spawn_r << "," << spawn_c << endl;
            } else {  
                train_spawn[i]++; 
            }
        }
    }
}
// ----------------------------------------------------------------------------
// GET NEXT DIRECTION based on current tile and direction
// ----------------------------------------------------------------------------
int getNextDirection(int current_dir, char tile) {
    if (tile == '/') {
        if (current_dir == 0) return 1; if (current_dir == 1) return 0;
        if (current_dir == 2) return 3; if (current_dir == 3) return 2;
    }
    else if (tile == '\\') {
        if (current_dir == 0) return 3; if (current_dir == 1) return 2;
        if (current_dir == 2) return 1; if (current_dir == 3) return 0;
    }
    else if (tile >= 'A' && tile <= 'Z') {
        int sw_idx = tile - 'A';
        if (sw_idx >= 0 && sw_idx < max_switch && switch_state[sw_idx] == 1) { 
            if (current_dir == 0) return 1; if (current_dir == 1) return 2;
            if (current_dir == 2) return 3; if (current_dir == 3) return 0;
        }
    } 
    return current_dir;
}

// ----------------------------------------------------------------------------
// SMART ROUTING AT CROSSING
// ----------------------------------------------------------------------------
int getSmartDirectionAtCrossing(int i, int nr, int nc) {
    int best_dir = train_direction[i]; 
    int min_dist = 99999;         
    
    for (int d = 0; d < 4; d++) {
        if (abs(d - train_direction[i]) == 2) continue; // No U-Turns

        int dr = 0, dc = 0;     
        if (d == 0) dr = -1; else if (d == 1) dc = 1;
        else if (d == 2) dr = 1; else if (d == 3) dc = -1;

        int target_r = nr + dr;
        int target_c = nc + dc;  

        if (target_r >= 0 && target_r < row && target_c >= 0 && target_c < col) {
            char target_tile = grid[target_r][target_c];
            // Check if target is valid track
            if (target_tile != ' ' && target_tile != '\0' && target_tile != '\n' && target_tile != '\r') {
                
                int dist = abs(target_r - train_destination_row[i]) + abs(target_c - train_destination_col[i]); 
                
                // Add small penalty to turns to prefer straight lines when distances are equal
                if (d != train_direction[i]) dist += 1; 

                if (dist < min_dist) {   
                    min_dist = dist;
                    best_dir = d; 
                }
            }
        }
    }
    return best_dir;
}
// ----------------------------------------------------------------------------
// DETERMINE NEXT POSITION for a train
// ----------------------------------------------------------------------------
bool determineNextPosition(int i) {
    int current_r = train_row[i];
    int current_c = train_col[i];
    int dir = train_direction[i];
    char current_tile = grid[current_r][current_c];

    int dr = 0, dc = 0;
    if (dir == 0) dr = -1; else if (dir == 1) dc = 1;
    else if (dir == 2) dr = 1; else if (dir == 3) dc = -1;

    int proposed_dir = dir;

    // Note: Passing CURRENT coordinates to smart routing, logic inside handles lookahead
    if (current_tile == '+') {
        proposed_dir = getSmartDirectionAtCrossing(i, current_r, current_c);
    } else {
        proposed_dir = getNextDirection(dir, current_tile);
    }

    // Calculate Target based on PROPOSED direction
    int check_dr = 0, check_dc = 0;
    if (proposed_dir == 0) check_dr = -1; else if (proposed_dir == 1) check_dc = 1;
    else if (proposed_dir == 2) check_dr = 1; else if (proposed_dir == 3) check_dc = -1;

    int target_r = current_r + check_dr;
    int target_c = current_c + check_dc;

    // Safety Override: If Switch sends us to void, force Straight
    bool target_is_valid = false;
    if (target_r >= 0 && target_r < row && target_c >= 0 && target_c < col) {
        char t = grid[target_r][target_c];
        if (t != ' ' && t != '\0' && t != '\n' && t != '\r') target_is_valid = true;
    }

    if (!target_is_valid && (current_tile >= 'A' && current_tile <= 'Z')) {
        proposed_dir = dir; 
        target_r = current_r + dr;
        target_c = current_c + dc;
    }

    // Final Commit
    if (target_r >= 0 && target_r < row && target_c >= 0 && target_c < col) {
        char t = grid[target_r][target_c];
        if (t != ' ' && t != '\0' && t != '\n' && t != '\r') {
            next_rows[i] = target_r;
            next_cols[i] = target_c;
            next_dirs[i] = proposed_dir;
            return true;
        }
    }
    return false;    
}

      
// ----------------------------------------------------------------------------
// DETERMINE ALL ROUTES (PHASE 2)
// ----------------------------------------------------------------------------
void determineAllRoutes() {
    for (int i = 0; i < schedule_train; i++) {  
        if (!train_active[i]) { should_move[i] = false; continue; }
        
        // Check if train is on safety buffer (=) - wait 1 extra tick
        char current_tile = grid[train_row[i]][train_col[i]];
        if (current_tile == '=') {
            if (train_delay[i] == 0) {
                train_delay[i] = 1; // First tick on safety tile - set delay
                should_move[i] = false; // Don't move this tick
                continue;
            } else {
                train_delay[i] = 0; // Second tick - reset delay, can move
            }
        } else {
            train_delay[i] = 0; // Reset if not on safety tile
        }
        
        if(determineNextPosition(i)){
            should_move[i] = true; 
        } else {      
            train_active[i] = false; should_move[i] = false;
            count_crashed++;
            cout << "CRASH: Train " << i << " went off track at " << train_row[i] << "," << train_col[i] << endl;
        }
    }
}

// ----------------------------------------------------------------------------
// DETECT COLLISIONS WITH PRIORITY SYSTEM (PHASE 6)
// ----------------------------------------------------------------------------
void detectCollisions() {
    for (int i = 0; i < schedule_train; i++) {   
        if (!train_active[i] || !should_move[i]) continue;           

        for (int j = i+1 ; j < schedule_train; j++) {          
            if (!train_active[j] || !should_move[j]) continue;    
            
            bool collision = false; 
             if (next_rows[i] == next_rows[j] && next_cols[i] == next_cols[j]) collision = true;
             else if (next_rows[i] == train_row[j] && next_cols[i] == train_col[j] &&    
                     next_rows[j] == train_row[i] && next_cols[j] == train_col[i]) collision = true;
             else if (next_rows[i] == train_row[j] && next_cols[i] == train_col[j]) collision = true; // Rear end I->J
             else if (next_rows[j] == train_row[i] && next_cols[j] == train_col[i]) collision = true; // Rear end J->I

            if (collision) {         
                int d_i = getDistance(i); int d_j = getDistance(j); //function to calculate manhattan distance

                // REAR END
                if (next_rows[i] == train_row[j] && next_cols[i] == train_col[j]) should_move[i] = false;
                else if (next_rows[j] == train_row[i] && next_cols[j] == train_col[i]) should_move[j] = false;
                // PRIORITY
                else if (d_i > d_j) should_move[j] = false;    
                else if (d_j > d_i) should_move[i] = false;
                else {         
                    train_active[i] = false; train_active[j] = false; 
                    should_move[i] = false; should_move[j] = false;
                    count_crashed += 2;
                    cout << "CRASH: trains " << i << " and " << j << endl;
                    break;
                }
            }
        }
    }
}

// ----------------------------------------------------------------------------
// UPDATE SWITCH COUNTERS (PHASE 3)
// ----------------------------------------------------------------------------
void updateSwitchesForScheduledMoves() {
    for (int i = 0; i < schedule_train; i++) {
        if (train_active[i] && should_move[i]) {
            char tile = grid[next_rows[i]][next_cols[i]]; // Check Entered Tile
            if (tile >= 'A' && tile <= 'Z') {
                // Calculate direction train is approaching switch from
                int dr = next_rows[i] - train_row[i];
                int dc = next_cols[i] - train_col[i];
                int approach_dir = train_direction[i]; // Default to current direction
                
                // Determine approach direction from movement vector
                if (dr == -1 && dc == 0) approach_dir = 0; // UP
                else if (dr == 0 && dc == 1) approach_dir = 1; // RIGHT
                else if (dr == 1 && dc == 0) approach_dir = 2; // DOWN
                else if (dr == 0 && dc == -1) approach_dir = 3; // LEFT
                
                updateSwitchCounters(tile-'A', approach_dir); 
            }
        }
    }
}

// ----------------------------------------------------------------------------
// MOVE ALL TRAINS (PHASE 7 - AFTER COLLISIONS ARE RESOLVED)
// ----------------------------------------------------------------------------
void moveAllTrains() {
    applyEmergencyHalt();
     for (int i = 0; i < schedule_train; i++) {
        if (train_active[i] && should_move[i]) {
             train_row[i] = next_rows[i];          
            train_col[i] = next_cols[i]; 
            train_direction[i] = next_dirs[i];
        }
    }
}


// ----------------------------------------------------------------------------
// CHECK ARRIVALS (PHASE 8)
// ----------------------------------------------------------------------------
void checkArrivals() {
    for(int i=0; i<schedule_train; i++){
        if (train_active[i] && grid[train_row[i]][train_col[i]] == 'D') {
            train_active[i] = false; count_finish++;         
        }
    }
}

// ----------------------------------------------------------------------------
// APPLY EMERGENCY HALT (PHASE 5)
// ----------------------------------------------------------------------------
void applyEmergencyHalt() {
     for (int s = 0; s < max_switch; s++) {
        if (halt_timer[s] > 0) {
            int sw_r = -1, sw_c = -1;
            for (int r = 0; r < row && sw_r==-1; r++) 
                for (int c = 0; c < col; c++) 
                    if (grid[r][c] == (char)('A' + s)) { sw_r = r; sw_c = c; }
            
             if(sw_r != -1) for (int i = 0; i < schedule_train; i++) {
                if (train_active[i] && abs(train_row[i]-sw_r)<=1 && abs(train_col[i]-sw_c)<=1) should_move[i] = false;
            }
        }
    }
}
// ----------------------------------------------------------------------------
// UPDATE EMERGENCY HALT (PHASE 4)
// ----------------------------------------------------------------------------
void updateEmergencyHalt() {
    for (int i = 0; i < max_switch; i++) if (halt_timer[i] > 0) halt_timer[i]--;
}
