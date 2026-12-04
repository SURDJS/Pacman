#include <stm32f031x6.h>
#include <stdlib.h> // Random number
#include <stdint.h> 
#include "display.h" // Display
#include "font5x7.h"
#include "sound.h" // Sound
#include "musical_notes.h" // Music notes

#define SCREEN_WIDTH 128 // Screen width in pixels
#define SCREEN_HEIGHT 160 // Screen height in pixels

void initClock(void);
void initSysTick(void);
void SysTick_Handler(void);
void delay(volatile uint32_t dly);
void setupIO();
void enablePullUp(GPIO_TypeDef *Port, uint32_t BitNumber);
void pinMode(GPIO_TypeDef *Port, uint32_t BitNumber, uint32_t Mode);

int isInside(uint16_t x1, uint16_t y1, uint16_t w, uint16_t h, uint16_t px, uint16_t py); // Check if player is inside wall
int hitMaze(uint16_t playerx, uint16_t playery, uint16_t w, uint16_t h); // Check player collision with both horizontal and vertical maze walls
void redrawWalls(uint16_t x, uint16_t y); // Maze walls redrawn if overlapping
void playGame(void); // Run game
int upPressed(void); // ((GPIOA->IDR & (1 << 8)) == 0);
int downPressed(void); // ((GPIOA->IDR & (1 << 11)) == 0);
int leftPressed(void); // ((GPIOB->IDR & (1 << 5)) == 0);
int rightPressed(void); // ((GPIOB->IDR & (1 << 4)) == 0);

#define FOOD_COUNT 7 // Number of food items
#define HORIZONTAL (sizeof(horizontalX) / sizeof(horizontalX[0])) // Number of horizontal walls
#define VERTICAL   (sizeof(verticalX) / sizeof(verticalX[0])) // Number of vertical walls

volatile uint32_t milliseconds;

// X coordinates of horizontal walls
const uint16_t horizontalX[] =
{
    // Top wall 
    10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110,

    // Bottom wall 
    10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110,

    // Upper-left 
    34, 44, 52,

    // Upper-right 
    62, 72, 82, 90,

    // Lower-left 
    12, 22, 32, 40,

    // Lower-middle 
    30, 40, 50, 60, 70, 80, 88
};

// Y coordinates of horizontal walls
const uint16_t horizontalY[] =
{
    // Top wall
    14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14,

    // Bottom wall
    140, 140, 140, 140, 140, 140, 140, 140, 140, 140, 140,

    // Upper-left 
    38, 38, 38,

    // Upper-right 
    54, 54, 54, 54,

    // Lower-left 
    92, 92, 92, 92,

    // Lower-middle 
    120, 120, 120, 120, 120, 120, 120
};

// X coordinates of vertical walls
const uint16_t verticalX[] =
{
    // Left wall 
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,

    // Right wall 
    110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110,

    // Upper-left  
    24,

    // Upper-center
    52, 52, 52,

    // Lower-center 
    56, 56, 56,56
};

// Y coordinates of vertical walls
const uint16_t verticalY[] =
{
    // Left wall 
    28, 38, 48, 58, 68, 78, 88, 98, 108, 118, 128, 138,

    // Right wall 
    28, 38, 48, 58, 68, 78, 88, 98, 108, 118, 128, 138,

    // Upper-left 
    52,

    // Upper-center  
    28, 40, 53,

    // Lower-center 
    106, 118, 130, 138
};

// X coordinates of food items
uint16_t foodX[FOOD_COUNT] =
{
   44, 82, 42, 16, 80,76,42
};

// Y coordinates of food items
uint16_t foodY[FOOD_COUNT] =
{
    32, 44, 56, 122, 118, 138, 138
};

// Keep track if food items have been eaten. Initially set to 0, changes to 1 after eaten.
int foodEaten[FOOD_COUNT] =
{
    0,0,0,0,0,0,0
};

// Pacman mouth opened: left/right
const uint16_t deco1[] =
{
    0, 0, 0, 0, 16142, 16142, 16142, 16142, 0, 0, 0, 0,
    0, 0, 0, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0, 0,
    0, 0, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0,
    0, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0, 0,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0, 0, 0,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0, 0, 0, 0,
    16142, 16142, 16142, 16142, 16142, 16142, 0, 0, 0, 0, 0, 0,
    16142, 16142, 16142, 16142, 16142, 16142, 0, 0, 0, 0, 0, 0,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0, 0, 0, 0,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0, 0, 0,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0, 0,
    0, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0,
    0, 0, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0,
    0, 0, 0, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0, 0,
    0, 0, 0, 0, 16142, 16142, 16142, 16142, 0, 0, 0, 0
};

// Pacman mouth closed: up/down/left/right
const uint16_t deco2[] =
{
    0, 0, 0, 0, 16142, 16142, 16142, 16142, 0, 0, 0, 0,
    0, 0, 0, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0, 0,
    0, 0, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0,
    0, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142,
    0, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0,
    0, 0, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0,
    0, 0, 0, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0, 0,
    0, 0, 0, 0, 16142, 16142, 16142, 16142, 0, 0, 0, 0
};

// Pacman mouth open: down/up
const uint16_t deco3[] =
{
    0, 0, 0, 0, 16142, 16142, 16142, 16142, 0, 0, 0, 0,
    0, 0, 0, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0, 0,
    0, 0, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0, 0,
    0, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 0,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 16142, 16142, 0, 0, 16142, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 16142, 0, 0, 0, 0, 16142, 16142, 16142, 16142,
    16142, 16142, 16142, 0, 0, 0, 0, 0, 0, 16142, 16142, 16142,
    0, 16142, 0, 0, 0, 0, 0, 0, 0, 0, 16142, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Ghost
const uint16_t deco4[] =
{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 0, 0,
    0, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 0,
    7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936,
    7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936,
    7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936,
    7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936,
    7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936,
    7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936,
    7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936, 7936,
    7936, 7936, 0, 7936, 7936, 7936, 0, 7936, 7936, 7936, 0, 7936,
    7936, 0, 0, 0, 7936, 0, 0, 0, 7936, 0, 0, 7936,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Horizontal wall
const uint16_t dg1[] =
{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1994, 1994, 1994, 1994, 1994, 1994, 1994, 1994, 1994, 1994, 1994, 1994,
    1994, 1994, 1994, 1994, 1994, 1994, 1994, 1994, 1994, 1994, 1994, 1994
};

// Vertical wall
const uint16_t dg2[] =
{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1994, 1994
};

// Food design
const uint16_t dg3[] =
{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 65535, 65535, 65535, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 65535, 65535, 65535, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 65535, 65535, 65535, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

int hitMaze(uint16_t playerx, uint16_t playery, uint16_t w, uint16_t h) // Check player collision with maze
{
    int rvalue = 0; // return 1 if wall collision occurs
    int mazeblock = 0; 

    for (mazeblock = 0; mazeblock < HORIZONTAL; mazeblock++) // Check horizontal walls for player collisions
    {

        // Top and bottom corners
        if (isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery) || // Top left
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery) || // Top right
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 15) || // Bottom right
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 15)) // Bottom left
        {
            rvalue = 1; // Collision detected
            break;            
        }

        // Left edges
        if (isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 1) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 2) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 3) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 4) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 5) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 6) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 7) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 8) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 9) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 10) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 11) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 12) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 13) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx, playery + 14))
            {
                rvalue = 1;  // Collision detected
                break;
            }

        // Right edges
        if (isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 1) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 2) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 3) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 4) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 5) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 6) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 7) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 8) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 9) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 10) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 11) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 12) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 13) ||
            isInside(horizontalX[mazeblock], horizontalY[mazeblock] + 14, 12, 2, playerx + 11, playery + 14))
            {
                rvalue = 1; // Collision detected
                break;
            }

    }

    if (rvalue == 1)
    {
        return rvalue;
    }

    for (mazeblock = 0; mazeblock < VERTICAL; mazeblock++) // Check vertical walls for player collision
    {
        // Top and bottom corners
        if (isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx, playery) || // Top left
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 11, playery) || // Top right
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 11, playery + 15) || // Bottom right
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx, playery + 15)) // Bottom left
        {
            rvalue = 1; // Collision detected
            break;            
        }

        // Top edges
        if (isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 1, playery) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 2, playery) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 3, playery) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 4, playery) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 5, playery) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 6, playery) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 7, playery) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 8, playery) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 9, playery) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 10, playery))
        {
            rvalue = 1; // Collision detected
            break;            
        }

        // Bottom edges
        if (isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 1, playery + 15) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 2, playery + 15) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 3, playery + 15) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 4, playery + 15) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 5, playery + 15) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 6, playery + 15) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 7, playery + 15) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 8, playery + 15) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 9, playery + 15) ||
            isInside(verticalX[mazeblock] + 10, verticalY[mazeblock], 2, 16, playerx + 10, playery + 15))
        {
            rvalue = 1; // Collision detected
            break;            
        }
    } 

    return rvalue;            
}

void redrawWalls(uint16_t x, uint16_t y) // Redraw if wall is erased
{
    for (int i = 0; i < HORIZONTAL; i++) // Horizontal walls
    {
        uint16_t wx = horizontalX[i]; // X coordinate
        uint16_t wy = horizontalY[i] + 14; // Y coordinate

        if ((wx < x + 12) && (wx + 12 > x) && (wy < y + 16) && (wy + 2 > y)) // Find coordinates of wall
        {
            fillRectangle(wx, wy, 12, 2, 1994); // Redraw
        }
    }

    for (int i = 0; i < VERTICAL; i++) // Vertical walls
    {
        uint16_t wx = verticalX[i] + 10; // X coordinate
        uint16_t wy = verticalY[i]; // Y coordinate

        if ((wx < x + 12) && (wx + 2 > x) && (wy < y + 16) && (wy + 16 > y)) // Find coordinates of wall
        {
            fillRectangle(wx, wy, 2, 16, 1994); // Redraw
        }
    }
}

void playGame(void) // Play 1 game
{
    
    // Music variables
    const uint16_t bgNotes[] = { C2, G2, A2, G2, F2, C2, G2, C2 }; // Background music
    const uint8_t bgLen = sizeof(bgNotes) / sizeof(bgNotes[0]);
    uint8_t bgIndex = 0;
    uint8_t bgTick = 0;
    const uint8_t bgTicksPerNote = 6; // ~240 ms per continuous note at 40 ms loop delay
    uint8_t eatSoundTicks = 0; 

    // Player variables
    int hinverted = 0;
    int vinverted = 0;
    int toggle = 0; // Switch between open and closed mouth
    int hmoved = 0; // Horizontal movement
    int vmoved = 0; // Vertical Movement
    uint16_t x = 15; // Current player X coordinate
    uint16_t y = 137; // Current player Y coordinate
    uint16_t oldx = x; // Previous player X coordinate
    uint16_t oldy = y; // Previous player Y coordinate

    // Ghost variables
    uint16_t ghostX = 20; // Current ghost X coordinate
    uint16_t ghostY = 75; // Current ghost Y coordinate
    uint16_t oldGhostX = ghostX; // Previous ghost X coordinate
    uint16_t oldGhostY = ghostY; // Previous ghost Y coordinate
    int ghostDirection = 1; // 1 = positive (right), -1 = negative (left)
    int touchGhost = 0; // Check player collision with ghost
    int ghostSpeed;

    // count, timer, and game state variables
    int count = 0; // Number of food items eaten
    int timer = 60; // Countdown
    uint32_t oldTime = milliseconds; // Last 1 second tick
    int gameOver = 0; // End game then restart 

    for (int i = 0; i < FOOD_COUNT; i++) // Loop through food items
    {
        foodEaten[i] = 0; // Set all food items to 0 (not eaten)
    }

    fillRectangle(0, 0, 128, 160, 0); // Black screen

    // HUD: Display "Time" and timer
    printText("Time:", 0, 2, RGBToWord(255, 255, 0), 0);
    printNumber(timer, 35, 2, RGBToWord(255, 255, 0), 0);

    // Draw horizontal maze blocks
    for (int i = 0; i < HORIZONTAL; i++)
    {
        fillRectangle(horizontalX[i], horizontalY[i] + 14, 12, 2, 1994);
    }

    // Draw vertical maze walls 
    for (int i = 0; i < VERTICAL; i++)
    {
        fillRectangle(verticalX[i] + 10, verticalY[i], 2, 16, 1994);
    }

    // Draw border
    fillRectangle(10, 28, 112, 2, 1994);
    fillRectangle(10, 154, 112, 2, 1994);
    fillRectangle(10, 28, 2, 128, 1994);
    fillRectangle(120, 28, 2, 128, 1994);

    // Draw food items
    for (int i = 0; i < FOOD_COUNT; i++)
    {
        putImage(foodX[i], foodY[i], 12, 16, dg3, 0, 0);
    }

    // Draw pacman
    putImage(x, y, 12, 16, deco1, 0, 0);

    // Draw ghost
    putImage(ghostX, ghostY, 12, 16, deco4, 0, 0);

    // Currently playing
    while (!gameOver)
    {
        hmoved = vmoved = 0; 
        hinverted = vinverted = 0;

        if (rightPressed()) // Right pressed
        {
            if (x < 110 && !hitMaze(x + 1, y, 12, 16)) // Check wall collision and update player X coordinate
            {
                x++; // Positive: move right
                hmoved = 1; // Horizontal movement
                hinverted = 0;
            }
        }

        if (leftPressed()) // Left pressed
        {
            if (x > 10 && !hitMaze(x - 1, y, 12, 16)) // Check wall collision and update player X coordinate
            {
                x--; // Negative: move left
                hmoved = 1; // Horizontal movement
                hinverted = 1; // Invert deco1
            }
        }

        if (downPressed()) // Down pressed
        {
            if (y < 140 && !hitMaze(x, y + 1, 12, 16)) // Check wall collision and update player Y coordinate
            {
                y++; // Positive: move down
                vmoved = 1; // Vertical movement
                vinverted = 0;
            }
        }

        if (upPressed()) // Up pressed
        {
            if (y > 16 && !hitMaze(x, y - 1, 12, 16)) // Check wall collision and update player Y coordinate
            {
                y--; // Negative: move up
                vmoved = 1; // Vertical movement
                vinverted = 1; // Invert deco3
            }
        }

        // Vertical or horizontal movement
        if ((vmoved) || (hmoved))
        {
            // Redraw if there has been some movement (reduces flicker)
            fillRectangle(oldx, oldy, 12, 16, 0);
            redrawWalls(oldx, oldy);

            for (int i = 0; i < FOOD_COUNT; i++) // Check if food items overlap 
            {
                if (foodEaten[i] == 0 && (oldx < foodX[i] + 12) && (oldx + 12 > foodX[i]) && (oldy < foodY[i] + 16) && (oldy + 16 > foodY[i]))
                {
                    putImage(foodX[i], foodY[i], 12, 16, dg3, 0, 0); // Redraw overlapped food
                }
            }

            oldx = x; // Update player X coordinate
            oldy = y; // Update player Y coordinate

            if (hmoved) // Moved horizontally
            {
                if (toggle)
                {
                    putImage(x, y, 12, 16, deco1, hinverted, 0); // Pacman open mouth
                }

                else
                {
                    putImage(x, y, 12, 16, deco2, hinverted, 0); // Pacman closed mouth
                }

                toggle = toggle ^ 1; // Switch between open and closed mouth
            }

            else // Moved vertically
            {
                if (toggle)
                {
                    putImage(x, y, 12, 16, deco3, 0, vinverted); // Pacman open mouth
                }
                else
                {
                    putImage(x, y, 12, 16, deco2, 0, vinverted); // Pacman closed mouth
                }

                toggle = toggle ^ 1; // Switch between open and closed mouth
            }

            // Check if food eaten
            for (int i = 0; i < FOOD_COUNT; i++)
            {
                if (foodEaten[i] == 0)
                {
                    if (isInside(foodX[i], foodY[i], 12, 16, x + 6, y + 8)) // Check if player is inside food item
                    {
                        foodEaten[i] = 1; // 1 = eaten
                        fillRectangle(foodX[i], foodY[i], 12, 16, 0); // Remove food
                        putImage(x, y, 12, 16, deco2, hinverted, vinverted); // Draw Pacman
                        count++; // Increment if food eaten
                
                        playNote(E5); // Short sound when food eaten
                        eatSoundTicks = 2; 
                    }
                }
            }
        }

        fillRectangle(oldGhostX, oldGhostY, 12, 16, 0); // Remove oldGhost
        redrawWalls(oldGhostX, oldGhostY); // Redraw walls removed by oldGhost

        for (int i = 0; i < FOOD_COUNT; i++) // Check if food items overlap with oldGhost coordinates
        {
            if (foodEaten[i] == 0 && (oldGhostX < foodX[i] + 12) && (oldGhostX + 12 > foodX[i]) && (oldGhostY < foodY[i] + 16) && (oldGhostY + 16 > foodY[i]))
            {
                putImage(foodX[i], foodY[i], 12, 16, dg3, 0, 0); // Draw food items
            }
        }

        ghostSpeed = 1 + rand() % 2; // Randomised ghost speed
        ghostX = ghostX + (ghostDirection * ghostSpeed); // Horizontal movement
    
        // Maximum X is 105
        if (ghostX >= 105)
        {
            ghostX = 105;
            ghostDirection = -1; // Move left
        }

        // Minimum X is 15
        if (ghostX <= 15)
        {
            ghostX = 15;
            ghostDirection = 1; // Move right
        }

        oldGhostX = ghostX; // Update ghostX coordinate
        oldGhostY = ghostY; // Update ghostY coordinate

        putImage(ghostX, ghostY, 12, 16, deco4, 0, 0); // Draw ghost at updated coordinates

        if ((x < ghostX + 12) && (x + 12 > ghostX) && (y < ghostY + 16) && (y + 16 > ghostY)) // Check player collision with ghost
        {
            touchGhost = 1; // Collision: Game Over
        }

        if (timer > 0) // Timer not over
        {
            if (milliseconds - oldTime >= 1000)
            {
                timer--; // Decrement by 1 second
                oldTime = milliseconds; 
                printNumber(timer, 35, 2, RGBToWord(255, 255, 0), 0); // Display timer
            }
        }

        else // Time over
        {
            timer = 0; // Time over: Game Over
        }

        if (count == FOOD_COUNT && timer != 0) // Win game: All food collected, time spared
        {
            // Victory melody using frequencies from musical_notes.h
            playNote(E5);
            delay(110);
            playNote(D5);
            delay(110);
            playNote(G5);
            delay(110);
            playNote(F4);
            delay(130);
            playNote(E4);
            delay(220);

            // Stop victory tone briefly before displaying "GAME OVER" and buzzer
            playNote(0);
            delay(100);

            fillRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0); // Black screen
            printTextX2("WINNER", 30, 70, RGBToWord(0, 255, 0), 0); // Display "WINNER"
            playNote(F4); // Buzzer output high pitch tone
            delay(4000); // Display "WINNER" and play tone for 4 seconds
            gameOver = 1; // Exit loop, restart game
        }

        else if (count < FOOD_COUNT && timer == 0) // Lose game: Not all food collected, time ran out
        {
            // Dying melody using frequencies from musical_notes.h
            playNote(E5);
            delay(110);
            playNote(D5);
            delay(110);
            playNote(C5);
            delay(110);
            playNote(G4);
            delay(130);
            playNote(C4);
            delay(220);

            // Stop dying tone briefly before displaying "GAME OVER" and buzzer
            playNote(0);
            delay(100);

            fillRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0); // Black screen
            printTextX2("GAME OVER", 10, 70, RGBToWord(255, 0, 0), 0); // Display "GAME OVER"
            playNote(E1); // Buzzer output deep tone
            delay(4000); // Play tone for 4 seconds
            gameOver = 1; // Exit loop, restart game
        }

        else if (touchGhost) // Lose game: Player collided with ghost
        {
            // Dying melody using frequencies from musical_notes.h
            playNote(E5);
            delay(110);
            playNote(D5);
            delay(110);
            playNote(C5);
            delay(110);
            playNote(G4);
            delay(130);
            playNote(C4);
            delay(220);

            // Stop dying tone briefly before displaying "GAME OVER" and buzzer
            playNote(0);
            delay(100);

            fillRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0); // Black screen
            printTextX2("GAME OVER", 10, 70, RGBToWord(255, 0, 0), 0); // Display "GAME OVER"
            playNote(E1); // Buzzer output deep tone
            delay(4000); /// Play tone for 4 seconds
            gameOver = 1; // Exit loop, restart game
        }

        if (!gameOver) // Game running
        {
            if (eatSoundTicks > 0) // Check if the food eating sound is playing
            {
                eatSoundTicks--; // Decrement eatSoundTicks to remaining frames

                if (eatSoundTicks == 0) // Check if food eating sound is finished
                {
                    bgTick = 0; // Reset background note timer to continue background music
                }
            }

            else // Play background music
            {
                if (bgTick == 0) // Play new note at the start of each note interval
                {
                    playNote(bgNotes[bgIndex]); // Play the current note from the background music
                    bgIndex = (bgIndex + 1) % bgLen; // Play next note
                }

                bgTick = (bgTick + 1) % bgTicksPerNote; // Increment frame counter and wrap around after bgTicksPerNote ticks
            }
            
            delay(40); // 40 ms delay to sync with game speed 
        }
    }
}

int main(void)
{
    initClock();
    initSysTick();
    setupIO();
    initSound();

    while (1)
    {
        TIM14->CR1 &= ~(1u << 0); // Disable buzzer

        // Start screen
        fillRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0);
        printTextX2("START GAME", 5, 70, RGBToWord(0xff, 0xff, 0), 0);

        while (upPressed() || downPressed() || leftPressed() || rightPressed()); // Wait for buttons to be released from previous game
        delay(50);
        while (!upPressed() && !downPressed() && !leftPressed() && !rightPressed()); // Wait for any button to be pressed to start new game

        playGame(); // Start game
    }
}

void initSysTick(void)
{
    SysTick->LOAD = 48000;
    SysTick->CTRL = 7;
    SysTick->VAL = 10;
    __asm(" cpsie i "); // enable interrupts
}

void SysTick_Handler(void)
{
    milliseconds++;
}

void initClock(void)
{
    RCC->CR &= ~(1u << 24); // Disable PLL
    while ((RCC->CR & (1 << 25))); // Wait for PLL ready to be cleared
    FLASH->ACR |= (1 << 0);
    FLASH->ACR &= ~((1u << 2) | (1u << 1));
    // Turn on FLASH prefetch buffer
    FLASH->ACR |= (1 << 4);
    // set PLL multiplier to 12 (yielding 48MHz)
    RCC->CFGR &= ~((1u << 21) | (1u << 20) | (1u << 19) | (1u << 18));
    RCC->CFGR |= ((1 << 21) | (1 << 19));
    // Need to limit ADC clock to below 14MHz so will change ADC prescaler to 4
    RCC->CFGR |= (1 << 14);
    // Turn on PLL
    RCC->CR |= (1 << 24);
    // Set PLL as system clock source 
    RCC->CFGR |= (1 << 1);
}

void delay(volatile uint32_t dly)
{
    uint32_t end_time = dly + milliseconds;
    while (milliseconds != end_time)
        __asm(" wfi "); // sleep
}

void enablePullUp(GPIO_TypeDef *Port, uint32_t BitNumber)
{
    Port->PUPDR = Port->PUPDR & ~(3u << BitNumber * 2); // clear pull-up resistor bits
    Port->PUPDR = Port->PUPDR | (1u << BitNumber * 2); // set pull-up bit
}

void pinMode(GPIO_TypeDef *Port, uint32_t BitNumber, uint32_t Mode)
{
    uint32_t mode_value = Port->MODER;
    Mode = Mode << (2 * BitNumber);
    mode_value = mode_value & ~(3u << (BitNumber * 2));
    mode_value = mode_value | Mode;
    Port->MODER = mode_value;
}

int isInside(uint16_t x1, uint16_t y1, uint16_t w, uint16_t h, uint16_t px, uint16_t py)
{
	// checks to see if point px,py is within the rectange defined by x,y,w,h
	uint16_t x2,y2;
	x2 = x1+w;
	y2 = y1+h;
	int rvalue = 0;
	if ( (px >= x1) && (px <= x2))
	{
		// ok, x constraint met
		if ( (py >= y1) && (py <= y2))
			rvalue = 1;
	}
	return rvalue;
}

void setupIO(void)
{
    RCC->AHBENR |= (1 << 18) + (1 << 17); // enable Ports A and B
    display_begin();
    pinMode(GPIOB, 4, 0); // PB4: right button
    pinMode(GPIOB, 5, 0); // PB5: left button
    pinMode(GPIOA, 8, 0); // PA8: up button
    pinMode(GPIOA, 11, 0); // PA11: down button
    enablePullUp(GPIOB, 4);
    enablePullUp(GPIOB, 5);
    enablePullUp(GPIOA, 11);
    enablePullUp(GPIOA, 8);
}

int upPressed(void)
{
    return ((GPIOA->IDR & (1 << 8)) == 0);
}

int downPressed(void)
{
    return ((GPIOA->IDR & (1 << 11)) == 0);
}

int leftPressed(void)
{
    return ((GPIOB->IDR & (1 << 5)) == 0);
}

int rightPressed(void)
{
    return ((GPIOB->IDR & (1 << 4)) == 0);
}



