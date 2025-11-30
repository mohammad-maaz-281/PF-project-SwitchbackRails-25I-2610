#include "app.h"
#include "../core/simulation_state.h"
#include "../core/simulation.h"
#include "../core/grid.h"
#include "../core/switches.h"
#include "../core/io.h"
#include <SFML/Graphics.hpp>
#include <cmath>
#include <iostream>
using namespace std;

static sf::RenderWindow* g_window = nullptr;
static sf::Clock gametime;
static float timeAccumulator = 0.0f;
static float tickSpeed = 1.0f; 
static bool g_isPaused = true;
static float g_cellSize = 32.0f;

// Textures for sprites
static sf::Texture texture_1_signal;  // 1.png
static sf::Texture texture_2_train;   // 2.png
static sf::Texture texture_3_place; // 3.png
static sf::Texture texture_4_switch; // 4.png
static sf::Texture texture_5_track;   // 5.png


bool initializeApp() {
    int window_width = col * g_cellSize;
    int window_height = row * g_cellSize; 
    if (window_width > 1920) window_width = 1920;   //because my computer height does only support this
    if (window_height > 1080) window_height = 1080;

    g_window = new sf::RenderWindow(sf::VideoMode(window_width, window_height), "Switchback Rails");
    g_window->setFramerateLimit(60);

    sf::View view = g_window->getDefaultView();
    view.setCenter((col * g_cellSize) / 2.0f, (row * g_cellSize) / 2.0f);
    g_window->setView(view);

    //sprites section ...loading textures/pictures

    if (!texture_1_signal.loadFromFile("Sprites/1.png")) 
    return false;
    if (!texture_2_train.loadFromFile("Sprites/2.png")) 
    return false;
    if (!texture_3_place.loadFromFile("Sprites/3.png"))
     return false;
    if (!texture_4_switch.loadFromFile("Sprites/4.png")) 
    return false;
    if (!texture_5_track.loadFromFile("Sprites/5.png"))
     return false;


    return true;
}

//  Texture  means picture to use
// r, c are  Grid coordinates
// pic_col and pic_row are How many images are in the grid of the PNG
// idx_col, idx_row Which specific image to pick from the PNG
// rotation means  Rotation in degrees

void sprite(sf::Texture& picture, int r , int c , int pic_col , int pic_row , int idx_col ,int idx_row , float rotation = 0 ){

    if (!g_window)
    {
        return;
    }

    sf::Sprite s(picture);

     // Calculate size of one frame in the sprite sheet
    int width = picture.getSize().x / pic_col;
    int height = picture.getSize().y / pic_row;

     // Select the specific rectangle from the sheet
    s.setTextureRect(sf::IntRect(idx_col * width, idx_row * height, width, height));

    // Scale it to fit our game grid (e.g., 32x32)
    s.setScale(g_cellSize / width, g_cellSize / height);

    // Position and Rotation center
    s.setOrigin(width / 2.0f, height / 2.0f);
    s.setPosition(c * g_cellSize + g_cellSize / 2.0f, r * g_cellSize + g_cellSize / 2.0f);

    s.setRotation(rotation);

       g_window->draw(s);
   
}

void drawTile(int r, int c, char type) {

     switch (type) {
        case '-':
         sprite(texture_5_track, r, c, 3, 3, 0, 0, 90);
          break;
        case '|':
         sprite(texture_5_track, r, c, 3, 3, 1, 0, 0);
          break;
        case '/':
         sprite(texture_5_track, r, c, 3, 3, 0, 1, 0);
          break;
        case '\\':
         sprite(texture_5_track, r, c, 3, 3, 2, 1, 0);
         break;
        case '+':
         sprite(texture_5_track, r, c, 3, 3, 1, 1, 0);
         break;
        case '=':
         sprite(texture_5_track, r, c, 4, 2, 3, 0, 0);
         break; // Safety
        case 'S':
         sprite(texture_3_place, r, c, 4, 2, 0, 0, 0);
         break; // Spawn
        case 'D':
         sprite(texture_3_place, r, c, 4, 2, 2, 0, 0);
         break; // Dest

         default:
            // SWITCHES
            if (type >= 'A' && type <= 'Z') {
                int idx = getSwitchIndex(r, c);
                if (idx != -1) {
                    // Draw Base Switch
                    int state = switch_state[idx]; 
                    sprite(texture_4_switch, r, c, 2, 1, state, 0);
                    
                    // Draw Signal Light Overlay
                    int sig = signal_color[idx]; // 0=Red, 1=Yellow, 2=Green
                    int sig_col = (sig == 2) ? 0 : (sig == 1 ? 1 : 2);
                    sprite(texture_1_signal, r, c, 3, 1, sig_col, 0);
                }
            }
            break;
    }
}

void train(int id){
    if (id < 0 || id >= max_train) return;

    int t_col = 0, t_row = 0;
    int dir = train_direction[id];
    if (dir == 0) 
    { 
        t_col=0; 
        t_row=0;
    }      
    else if (dir == 1) 
    {
        t_col=1; 
        t_row=1; 
    } 
    else if (dir == 2)
    {
        t_col=1;
        t_row=0;
    } 
    else if (dir == 3)
    {
        t_col=0;
        t_row=1;
    } 


   

    // sf::Color colors[] = {
    //     sf::Color(255, 100, 100), sf::Color(100, 255, 100), sf::Color(100, 255, 255),
    //     sf::Color(255, 100, 255), sf::Color(255, 255, 100), sf::Color(255, 150, 50)
    // };
    
    sprite(texture_2_train, train_row[id], train_col[id], 2, 2, t_col, t_row, 0);
    
}

void runApp() {
    while (g_window->isOpen()) {
        sf::Event event;
        while (g_window->pollEvent(event)) {
            if (event.type == sf::Event::Closed) g_window->close();


            // Keyboard Controls
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Space) g_isPaused = !g_isPaused;
                if (event.key.code == sf::Keyboard::Escape) g_window->close();
                if (event.key.code == sf::Keyboard::Period) {
                    // Step one tick when paused
                    if (g_isPaused) {
                        simulateOneTick();
                    }
                }
            }

            // Mouse controls
            if ( event.type == sf::Event::MouseButtonPressed) {

                if (g_isPaused) { // Only allow mouse controls when paused

                    sf::Vector2i mousePos = sf::Mouse::getPosition(*g_window);

                    sf::Vector2f worldPos = g_window->mapPixelToCoords(mousePos);

                    int c = (int)(mousePos.x / g_cellSize);
                    int r = (int)(mousePos.y / g_cellSize);
                    
                    //check bounds

                    if (r >= 0 && r < row && c >= 0 && c < col) {
                        if (event.mouseButton.button == sf::Mouse::Left) {

                            // Left click should  Toggle safety tile

                            toggleSafetyTile(r, c);
                        } else if (event.mouseButton.button == sf::Mouse::Right) {

                            // Right click should  Toggle switch state
                            if (isSwitchTile(r, c)) {
                                int sw_idx = getSwitchIndex(r, c);
                                if (sw_idx >= 0 && sw_idx < max_switch) {
                                    toggleSwitchState(sw_idx);
                                }
                            }
                        }
                    }
                }
            }
        }
        // update the simulation now
        if(!g_isPaused) {
            float dt = gametime.restart().asSeconds();
            timeAccumulator += dt;
            while (timeAccumulator >= tickSpeed) {
                simulateOneTick();
                timeAccumulator -= tickSpeed;
            }
        }

        g_window->clear(sf::Color::Black);
        for(int r = 0; r < row; r++) {
            for(int c = 0; c < col; c++) {
                drawTile(r, c, grid[r][c]);
            }
        }
        for(int i = 0; i < schedule_train; i++) {
            if(train_active[i]) train(i);
        }
        g_window->display();
    }
}

void cleanupApp() {
    if(g_window)
    {
       delete g_window;
       g_window = nullptr;
    }
}