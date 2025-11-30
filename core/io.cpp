#include <iostream>
#include "io.h"
#include "simulation_state.h"
#include "grid.h"
#include <fstream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace std;

// ============================================================================
// IO.CPP - Level I/O and logging
// ============================================================================

// ----------------------------------------------------------------------------
// LOAD LEVEL FILE
// ----------------------------------------------------------------------------
// Load a .lvl file into global state.
// ----------------------------------------------------------------------------

// ----------------------------------------------------------------------------
// AUTO-ASSIGN DESTINATIONS (IMPROVED)
// ----------------------------------------------------------------------------
void assignDestinations() {
    
    // 1. Find all 'S' (Spawn) points
    int s_rows[50], s_cols[50];
    int s_count = 0;

    for (int r = 0; r < row; r++) {
        for (int c = 0; c < col; c++) {
            if (grid[r][c] == 'S') {
                if (s_count < 50) {
                    s_rows[s_count] = r;
                    s_cols[s_count] = c;
                    s_count++;
                }
            }
        }
    }

    // 2. Assign Trains
    for (int i = 0; i < schedule_train; i++) {
        
        // A. Distribute trains across all Spawn points (Round Robin)
        if (s_count > 0) {
            int s_idx = i % s_count;
            train_row[i] = s_rows[s_idx];
            train_col[i] = s_cols[s_idx];
        } else {
            train_row[i] = train_destination_row[i];
            train_col[i] = train_destination_col[i];
        }

        // B. Find the CLOSEST 'D' for this specific start point
        int start_r = train_row[i];
        int start_c = train_col[i];
        int best_d_r = -1;
        int best_d_c = -1;
        int min_dist = 99999;

        for(int r = 0; r < row; r++) {
            for(int c = 0; c < col; c++) {
                if (grid[r][c] == 'D') {
                    // Full Manhattan Distance (Row + Col) to find geographically closest D
                    int dist = abs(r - start_r) + abs(c - start_c);
                    
                    // Only pick a D that is to the RIGHT (valid flow)
                    if (c > start_c && dist < min_dist) {
                        min_dist = dist;
                        best_d_r = r;
                        best_d_c = c;
                    }
                }
            }
        }

        // Apply Destination
        if (best_d_r != -1) {
            train_destination_row[i] = best_d_r;
            train_destination_col[i] = best_d_c;
        }
    }
}




bool loadLevelFile(string filename)
{
    ifstream file(filename);
    if (!file.is_open()) {
        cout << "Error opening file: " << filename << endl;
        return false;
    }

    string line;
    int step = 0;     
    int grid_row = 0; 
    int train_idx = 0;
    
    // Reset Globals
    row = 0; col = 0; schedule_train = 0; seed = 0;
    count_finish = 0; count_crashed = 0; tick = 0;
    for(int r=0; r<max_row; r++) for(int c=0; c<max_col; c++) grid[r][c] = ' ';
    for(int i=0; i<max_train; i++) { train_active[i]=false; train_id[i]=-1; }
    for(int i=0; i<max_switch; i++) { 
        switch_mode[i]=0; switch_state[i]=0; switch_flip[i]=false; 
        halt_timer[i]=0; signal_color[i]=2;
        for(int d=0; d<direction; d++) { k_value[i][d]=0; switch_counters[i][d]=0; }
    }

    while (getline(file, line))
    {
        // Skip empty lines
        if (line.length() == 0 || line[0] == '\r') continue;

        // -------------------------------------------------------
        // STEP 1: MAP PARSING (CRITICAL: DO NOT TRIM SPACES!)
        // -------------------------------------------------------
        if (step == 1) {
            // Check if we hit the next section
            if (line.find("SWITCHES") != string::npos) { 
                step = 2; 
                continue; 
            }
            
            // Read the map line exactly as is, preserving spaces
            if (grid_row < max_row) {
                for (size_t c = 0; c < line.length() && c < max_col; c++) {
                    // Only ignore newline chars, keep spaces!
                    if (line[c] != '\r' && line[c] != '\n') {
                        grid[grid_row][c] = line[c];
                    }
                }
                grid_row++;
            }
            continue;
        }

        // -------------------------------------------------------
        // TRIM SPACES (Only for Config, Switches, Trains)
        // -------------------------------------------------------
        size_t first = 0;
        while (first < line.length() && (line[first] == ' ' || line[first] == '\t')) first++;
        if (first >= line.length()) continue;

        // STEP 0: HEADERS
        if (step == 0) {
            if (line.find("ROWS") != string::npos) { getline(file, line); row = atoi(line.c_str()); }
            else if (line.find("COLS") != string::npos) { getline(file, line); col = atoi(line.c_str()); }
            else if (line.find("SEED") != string::npos) { getline(file, line); seed = atoi(line.c_str()); }
            else if (line.find("MAP") != string::npos) step = 1;
        }

        // STEP 2: SWITCHES
        else if (step == 2) {
            if (line.find("TRAINS") != string::npos) { step = 3; continue; }
            
            if (line[first] >= 'A' && line[first] <= 'Z') {
                int sw_idx = line[first] - 'A';
                if (sw_idx >= 0 && sw_idx < max_switch) {
                    if (line.find("PER_DIR") != string::npos) switch_mode[sw_idx] = 1;
                    
                    int current_val = 0, k_count = 0;
                    bool reading_k = false;
                    // Parse numbers
                    for (size_t i = 10; i < line.length() && k_count < direction; i++) {
                        if (line[i] >= '0' && line[i] <= '9') {
                            current_val = current_val * 10 + (line[i] - '0');
                            reading_k = true;
                        } else if (reading_k) {
                            k_value[sw_idx][k_count++] = current_val;
                            current_val = 0; reading_k = false;
                        }
                    }
                    if (reading_k && k_count < direction) k_value[sw_idx][k_count] = current_val;
                }
            }
        }

        // STEP 3: TRAINS
        else if (step == 3) {
             if (line[first] >= '0' && line[first] <= '9') {
                int values[5]; int count = 0; int val = 0; bool reading = false;
                
                for (size_t i = first; i <= line.length(); i++) {
                     if (i < line.length() && line[i] >= '0' && line[i] <= '9') {
                        val = val * 10 + (line[i] - '0');
                        reading = true;
                    } else if (reading) {
                        if (count < 5) values[count++] = val;
                        val = 0; reading = false;
                    }
                }

                if (count >= 4) {
                    train_spawn[train_idx] = values[0];
                    train_destination_row[train_idx] = values[1];
                    train_destination_col[train_idx] = values[2];
                    train_direction[train_idx] = values[3];
                    train_color[train_idx] = (count >= 5) ? values[4] : 0; 
                    train_id[train_idx] = train_idx;
                    schedule_train++;
                    train_idx++;
                }
            }
        }
    }
    file.close();

    if (row > 0) {
        // Find all spawn points
        int s_rows[50], s_cols[50];
        int s_count = 0;
        for (int r = 0; r < row; r++) {
            for (int c = 0; c < col; c++) {
                if (grid[r][c] == 'S' && s_count < 50) {
                    s_rows[s_count] = r;
                    s_cols[s_count] = c;
                    s_count++;
                }
            }
        }
        
        // Find all destination points
        int d_rows[50], d_cols[50];
        int d_count = 0;
        for (int r = 0; r < row; r++) {
            for (int c = 0; c < col; c++) {
                if (grid[r][c] == 'D' && d_count < 50) {
                    d_rows[d_count] = r;
                    d_cols[d_count] = c;
                    d_count++;
                }
            }
        }
        
        // Assign spawn positions to trains (distribute across all spawn points)
        for (int i = 0; i < schedule_train; i++) {
            if (s_count > 0) {
                int s_idx = i % s_count;
                train_row[i] = s_rows[s_idx];
                train_col[i] = s_cols[s_idx];
            }
        }
        
        // Assign destinations - check if file destinations are valid, otherwise auto-assign
        // Use random distribution to different destinations to avoid all going to same place
        srand(seed); // Use level seed for deterministic randomness
        
        for (int i = 0; i < schedule_train; i++) {
            bool need_assign = false;
            if (train_destination_row[i] < 0 || train_destination_row[i] >= row ||
                train_destination_col[i] < 0 || train_destination_col[i] >= col ||
                grid[train_destination_row[i]][train_destination_col[i]] != 'D') {
                need_assign = true;
            }
            
            if (need_assign && d_count > 0) {
                // Assign to a different destination for each train (round robin with offset)
                int d_idx = (i + (rand() % d_count)) % d_count;
                train_destination_row[i] = d_rows[d_idx];
                train_destination_col[i] = d_cols[d_idx];
            }
        }
        
        cout << "Level Loaded Correctly." << endl;
        return true;
    }
    return false;
}

// ----------------------------------------------------------------------------
// INITIALIZE LOG FILES
// ----------------------------------------------------------------------------
// Create/clear CSV logs with headers.
// ----------------------------------------------------------------------------
void initializeLogFiles() {
    ofstream f1("out/trace.csv"); f1<<"Tick,TrainID,Row,Col,Dir,State\n"; f1.close();
    ofstream f2("out/switches.csv"); f2<<"Tick,ID,State\n"; f2.close();
    ofstream f3("out/signals.csv"); f3<<"Tick,ID,Color\n"; f3.close();
}

// ----------------------------------------------------------------------------
// LOG TRAIN TRACE
// ----------------------------------------------------------------------------
// Append tick, train id, position, direction, state to trace.csv.
// ----------------------------------------------------------------------------
void logTrainTrace() {
    // Try to open file
    ofstream f("out/trace.csv", ios::app);
    
    // DEBUG CHECK
    if (!f.is_open()) {
        cout << "CRITICAL ERROR: Cannot write to out/trace.csv! Does the 'out' folder exist?" << endl;
        return;
    }

    for(int i=0; i<schedule_train; i++) {
        if(train_active[i]) {
            f << tick << "," << i << "," << train_row[i] << "," << train_col[i] 
              << "," << train_direction[i] << ",ACTIVE" << endl;
        }
    }
    f.close();
}
// ----------------------------------------------------------------------------
// LOG SWITCH STATE
// ----------------------------------------------------------------------------
// Append tick, switch id/mode/state to switches.csv.
// ----------------------------------------------------------------------------
void logSwitchState() {
    ofstream f("out/switches.csv", ios::app);
    if (f.is_open()) {
        for(int i=0; i<max_switch; i++) if(k_value[i][0]>0) 
            f<<tick<<","<<(char)('A'+i)<<","<<(switch_state[i]==0?"STRAIGHT":"TURN")<<"\n";
       
        f.close();
    }
}

// ----------------------------------------------------------------------------
// LOG SIGNAL STATE
// ----------------------------------------------------------------------------
// Append tick, switch id, signal color to signals.csv.
// ----------------------------------------------------------------------------
void logSignalState() {
    ofstream f("out/signals.csv", ios::app);
    if (f.is_open()) {
        for(int i=0; i<max_switch; i++) if(k_value[i][0]>0) {
            string c="RED"; if(signal_color[i]==1)c="YELLOW"; if(signal_color[i]==2)c="GREEN";
            f<<tick<<","<<(char)('A'+i)<<","<<c<<"\n";
        }
       
        f.close();
    }
}

// ----------------------------------------------------------------------------
// WRITE FINAL METRICS
// ----------------------------------------------------------------------------
// Write summary metrics to metrics.txt.
// ----------------------------------------------------------------------------
void writeMetrics() {
    ofstream f("out/metrics.txt");
    if (f.is_open()) {
        f<<"Total Ticks: "<<tick<<"\nArrived: "<<count_finish<<"\nCrashed: "<<count_crashed<<"\n";
        f.flush();
        f.close();
    }
}


