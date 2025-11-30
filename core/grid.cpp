#include "grid.h"
#include "simulation_state.h"
#include<iostream>
using namespace std;


// ============================================================================
// GRID.CPP - Grid utilities
// ============================================================================

// ----------------------------------------------------------------------------
// Check if a position is inside the grid.
// ----------------------------------------------------------------------------
// Returns true if x,y are within bounds.
// ----------------------------------------------------------------------------
bool isInBounds(int r, int c) {
    if (r >=0 && r< row && c>=0 && c<col){
        return true;
    }
    else
       return false;
    
}

// ----------------------------------------------------------------------------
// Check if a tile is a track tile.
// ----------------------------------------------------------------------------
// Returns true if the tile can be traversed by trains.
// ----------------------------------------------------------------------------
bool isTrackTile( int r, int c) {

    if (!isInBounds( r, c)) return false;
    
     char checker = grid[r][c];    //check krein gy ky yeh track ki tile hai yah ni
    
    if (checker != ' ' && checker != '\0' && checker != '\n' && checker != '\r'){
        return true;
    }
    else return false;

    
}

// ----------------------------------------------------------------------------
// Check if a tile is a switch.
// ----------------------------------------------------------------------------
// Returns true if the tile is 'A'..'Z'.
// ----------------------------------------------------------------------------
bool isSwitchTile( int r, int c){
     
    if (!isInBounds(r, c)) return false;
    char checker = grid[r][c];
    if (checker >= 'A' && checker <= 'Z'){
        return true;
    }
    else return false;

}
    


// ----------------------------------------------------------------------------
// Get switch index from character.
// ----------------------------------------------------------------------------
// Maps 'A'..'Z' to 0..25, else -1.
// ----------------------------------------------------------------------------
int getSwitchIndex( int r , int c) {
    
    if (isSwitchTile(r, c)) {
    return grid[r][c] - 'A';
}
else return -1;

    
}

// ----------------------------------------------------------------------------
// Check if a position is a spawn point.
// ----------------------------------------------------------------------------
// Returns true if x,y is a spawn.
// ----------------------------------------------------------------------------
bool isSpawnPoint(int r,int c) {

     if (!isInBounds(r, c)) return false;
    
     if(grid[r][c]=='S') return true;
     else return false;
}

// ----------------------------------------------------------------------------
// Check if a position is a destination.
// ----------------------------------------------------------------------------
// Returns true if x,y is a destination.
// ----------------------------------------------------------------------------
bool isDestinationPoint(int r , int c) {

    if (!isInBounds(r, c)) return false;

    if(grid[r][c]=='D') return true;
    else return false;
}

// ----------------------------------------------------------------------------
// Toggle a safety tile.
// ----------------------------------------------------------------------------
// Returns true if toggled successfully.
// ----------------------------------------------------------------------------
bool toggleSafetyTile(int r,int c) {
    
    if (!isInBounds(r, c)) return false;

    if (grid[r][c] == '=') {
        grid[r][c] = '-'; //toggle successful
        return true;
    } 
    else if (grid[r][c] == '-' || grid[r][c] == '|') {
        grid[r][c] = '='; //toggle normal track
        return true;
    }
    return false;   //toggle unsucssesful
}

void printGrid() {
    cout << "\033[2J\033[1;1H"; // Clear
    cout << "Tick: " << tick << "\n";
    for(int r=0; r<row; r++) {
        for(int c=0; c<col; c++) {
            int t_id = -1;
            for(int i=0; i<schedule_train; i++) 
                if(train_active[i] && train_row[i]==r && train_col[i]==c) t_id=i;
            
            if(t_id != -1) cout << "\033[1;31m" << (t_id%10) << "\033[0m"; // Red Train
            else cout << grid[r][c];
        }
        cout << "\n";
    }
}


              
