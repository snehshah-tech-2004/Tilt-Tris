/*        Your Name & E-mail: Sneh Ashish Shah, sshah278@ucr.edu

*         Assignment: Lab Project  Exercise #2

            Exercise Description: 

*         I acknowledge all content contained herein, excluding template or example code, is my own original work.

*         Demo Link: <URL>
*/

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <avr/sleep.h>

#include "timerISR.h"
#include "max7219.h"
#include "helper.h"
#include "tetris.h"

//TODO: declare variables for cross-task communication
uint8_t board[32] = {0};
uint8_t screen[32] = {0};
Piece cur;

// TODO: Change this depending on which exercise you are doing.
#define NUM_TASKS 2

//Task struct for concurrent synchSMs implmentations
typedef struct _task{
	int state; 		//Task's current state
	unsigned long period; 		//Task period
	unsigned long elapsedTime; 	//Time elapsed since last task tick
	int (*TickFct)(int); 		//Task tick function
} task;

//TODO: Define Periods for each task
const unsigned long DISPLAY_PERIOD = 50;
const unsigned long GRAVITY_PERIOD = 500;
const unsigned long GCD_PERIOD = findGCD(DISPLAY_PERIOD, GRAVITY_PERIOD);

task tasks[NUM_TASKS]; // declared task array with NUM_TASKS amount of tasks

//TODO: Define, for each task:
// (1) enums and
// (2) tick functions

enum Display_States {display_init, display_update} display_state;
int Display_Tick(int state);

enum Gravity_States {grav_init, grav_fall} gravity_state;
int Gravity_Tick(int state);

void TimerISR() {
  //TODO: sample inputs here
	for ( unsigned int i = 0; i < NUM_TASKS; i++ ) {                   // Iterate through each task in the task array
		if ( tasks[i].elapsedTime == tasks[i].period ) {           // Check if the task is ready to tick
			tasks[i].state = tasks[i].TickFct(tasks[i].state); // Tick and set the next state for this task
			tasks[i].elapsedTime = 0;                          // Reset the elapsed time for the next tick
		}
		tasks[i].elapsedTime += GCD_PERIOD;                        // Increment the elapsed time by GCD_PERIOD
	}
}

int main(void) {
    //TODO: initialize all your inputs and ouputs
    DDRC |= 0b00000000;   // 
    DDRB |= 0b00101100;   // CLK, CS Din
    DDRD |= 0b00000000;   // 

    PORTC |= 0b00000000;  //
    PORTB |= 0b00000000;  //
    PORTD |= 0b00000000;  //

    unsigned char i = 0;
    ledmatrix8x8_init();
    setIntensity(5);

    cur.index = 6;
    spawnPiece(board, &cur);

    //TODO: Initialize tasks here
    // e.g. tasks[0].period = TASK1_PERIOD
    // tasks[0].state = ...
    // tasks[0].elapsedTime = ...
    // tasks[0].TickFct = &task1_tick_function;

    tasks[i].state = grav_init;
    tasks[i].period = GRAVITY_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &Gravity_Tick;
    ++i;
    tasks[i].state = display_init;
    tasks[i].period = DISPLAY_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &Display_Tick;
    ++i;

    TimerSet(GCD_PERIOD);
    TimerOn();

    set_sleep_mode(SLEEP_MODE_IDLE);

    while (1) {
        sleep_mode();
    }
    return 0;
}

int Display_Tick(int state){
    switch (state){
        case display_init:
            state = display_update;
            break;
        case display_update:
            state = display_update;
            break;
        default:
            state = display_init;
            break;
    }

    switch (state){
        case display_init: 
            break;
        case display_update:
            renderScreen(board, screen, cur.bitmap, cur.row, cur.col);
            updateDisplay(screen);
            break;
        default:
            break;
    }
    return state;
}

int Gravity_Tick(int state){
    switch (state){
        case grav_init:
            state = grav_fall;
            break;
        case grav_fall:
            state = grav_fall;
            break;
        default:
            state = grav_init;
            break;
    }

    switch (state){
        case grav_init:
            break;
        case grav_fall:
            if (canPlace(board, cur.bitmap, cur.row + 1, cur.col)){
                cur.row = cur.row + 1;
            }
            else{
                lockPiece(board, cur.bitmap, cur.row, cur.col);
                if (!spawnPiece(board, &cur)){
                    clearScreen(board);
                    spawnPiece(board, &cur);
                }
            }
            break;
        default:
            break;
    }
    return state;
}

// #include <avr/io.h>
// #include <util/delay.h>
// #include <serialATmega.h>
// #include "max7219.h"
// #include "tetris.h"

// uint8_t board[32] = {0};
// uint8_t screen[32] = {0};
// uint16_t curBitmap = 0;
// int8_t curRow = 0;
// int8_t curCol = 0;

// int main(void) {
//     ledmatrix8x8_init();
//     setIntensity(1);
//     serial_init(9600);

//     // uint16_t result = 0;
//     // uint8_t screen[32] = {0};

//     // clearScreen(board);
//     // Piece cur;
//     // cur.index = 6;

//     // spawnPiece(board, &cur);                              // T aave
//     // renderScreen(board, screen, cur.bitmap, cur.row, cur.col);
//     // updateDisplay(screen);
//     // _delay_ms(2000);

//     // spawnPiece(board, &cur);                              // O aave
//     // renderScreen(board, screen, cur.bitmap, cur.row, cur.col);
//     // updateDisplay(screen);

//     clearScreen(board);
//     for (uint8_t r = 0; r < 0; r++){
//         for (uint8_t c = 0; c < 8; c++){
//             setPixel(board, r, c);
//         }
//     }

//     Piece cur;
//     cur.index = 6;
//     bool ok = spawnPiece(board, &cur);

//     renderScreen(board, screen, 0, 0, 0);     // bitmap 0 = piece nathi, fakt board
//     if (!ok){
//         for (uint8_t c = 0; c < 8; c++){
//             setPixel(screen, 16, c);          // vachche ek line = game over
//         }
//     }
//     updateDisplay(screen);


//     // if (canPlace(board, PIECE_T, 30, -1)){
//     //     serial_println("True");
//     // }
//     // else{
//     //     serial_println("False");
//     // }

//     while (1) {
//     }
// }