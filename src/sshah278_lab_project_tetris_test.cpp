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
#include <stdlib.h>
#include <time.h>

#include "timerISR.h"
#include "max7219.h"
#include "helper.h"
#include "tetris.h"
#include "periph.h"

//TODO: declare variables for cross-task communication
uint8_t board[32] = {0};
uint8_t screen[32] = {0};
unsigned int JOY_X = 0;
unsigned int JOY_Y = 0;
unsigned int JOY_SW = 0;
uint16_t score = 0;
uint8_t paused = 0;
Piece cur;

// TODO: Change this depending on which exercise you are doing.
#define NUM_TASKS 7

//Task struct for concurrent synchSMs implmentations
typedef struct _task{
	int state; 		//Task's current state
	unsigned long period; 		//Task period
	unsigned long elapsedTime; 	//Time elapsed since last task tick
	int (*TickFct)(int); 		//Task tick function
} task;

//TODO: Define Periods for each task
const unsigned long DISPLAY_PERIOD = 50;
const unsigned long ADC_PERIOD = 50;
const unsigned long GRAVITY_PERIOD = 500;
const unsigned long LRSHIFT_PERIOD = 100;
const unsigned long ROTATE_PERIOD = 100;
const unsigned long DROP_PERIOD = 100;
const unsigned long PAUSED_PERIOD = 50;
const unsigned long GCD_PERIOD = findGCD(findGCD(findGCD(findGCD(findGCD(findGCD(DISPLAY_PERIOD, GRAVITY_PERIOD), ADC_PERIOD), LRSHIFT_PERIOD), ROTATE_PERIOD), DROP_PERIOD), PAUSED_PERIOD);

task tasks[NUM_TASKS]; // declared task array with NUM_TASKS amount of tasks

//TODO: Define, for each task:
// (1) enums and
// (2) tick functions

enum Display_States {display_init, display_update} display_state;
int Display_Tick(int state);

enum Gravity_States {grav_init, grav_fall} gravity_state;
int Gravity_Tick(int state);

enum ADC_States {adc_init, adc_read} adc_state;
int ADC_Tick(int state);

enum LRShift_States {in_wait, in_left, in_right, in_hold} lrshift_state;
int LRShift_Tick(int state);

enum Rotate_States {rot_wait, rot_do, rot_hold} rotate_state;
int Rotate_Tick(int state);

enum Drop_States {drop_init, drop_run} Drop_state;
int Drop_Tick(int state);

enum Pause_States {pa_wait, pa_toggle, pa_hold} Pause_state;
int Pause_Tick(int state);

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
    DDRC |= 0b00000000;   // Vrx, Vry, Sw
    DDRB |= 0b00101100;   // CLK, CS Din
    DDRD |= 0b00000000;   // 

    PORTC |= 0b00000000;  //
    PORTB |= 0b00000000;  //
    PORTD |= 0b00010100;  // Internal pull ups for Pause/Reset buttons

    unsigned char i = 0;

    ledmatrix8x8_init();
    setIntensity(1);
    ADC_init();

    unsigned int seed = 0;
    for (uint8_t k = 0; k < 8; k++){
        seed ^= (ADC_read(3) << k);      // floating pin noise
    }
    srand(seed);

    spawnPiece(board, &cur);

    //TODO: Initialize tasks here
    // e.g. tasks[0].period = TASK1_PERIOD
    // tasks[0].state = ...
    // tasks[0].elapsedTime = ...
    // tasks[0].TickFct = &task1_tick_function;

    tasks[i].state = adc_init;
    tasks[i].period = ADC_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &ADC_Tick;
    ++i;
    tasks[i].state = pa_wait;
    tasks[i].period = PAUSED_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &Pause_Tick;
    ++i;
    tasks[i].state = in_wait;
    tasks[i].period = LRSHIFT_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &LRShift_Tick;
    ++i;
    tasks[i].state = drop_init;
    tasks[i].period = DROP_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &Drop_Tick;
    ++i;
    tasks[i].state = rot_wait;
    tasks[i].period = ROTATE_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &Rotate_Tick;
    ++i;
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
    if (paused) return state;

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
                score += clearFullRows(board);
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

int ADC_Tick(int state){
    switch (state){
        case adc_init:
            state = adc_read;
            break;
        case adc_read:
            state = adc_read;
            break;
        default:
            state = adc_init;
            break;
    }

    switch (state){
        case adc_init:
            break;
        case adc_read:
            JOY_X = ADC_read(0);
            JOY_Y = ADC_read(1);
            JOY_SW = ADC_read(2);
            break;
    }
    return state;
}

int LRShift_Tick(int state){
    if (paused) return state;

    switch (state){
        case in_wait:
            if (JOY_X >= 300 && JOY_X <= 700){
                state = in_wait;
            }
            else if (JOY_X < 300){
                state = in_left;
            }
            else if (JOY_X > 700){
                state = in_right;
            }
            break;
        case in_left:
            state = in_hold;
            break;
        case in_right:
            state = in_hold;
            break;
        case in_hold:
            if (JOY_X >= 300 && JOY_X <= 700){
                state = in_wait;
            }
            else if (JOY_X < 300){
                state = in_hold;
            }
            else if (JOY_X > 700){
                state = in_hold;
            }
            break;
        default:
            state = in_wait;
            break;
    }

    switch (state){
        case in_wait:
            break;
        case in_left:
            if (canPlace(board, cur.bitmap, cur.row, cur.col - 1)){
                cur.col = cur.col - 1;
            }
            break;
        case in_right:
            if (canPlace(board, cur.bitmap, cur.row, cur.col + 1)){
                cur.col = cur.col + 1;
            }
            break;
        case in_hold:
            break;
        default:
            break;
    }

    return state;
}

int Rotate_Tick(int state){
    if (paused) return state;

    switch(state){
        case rot_wait: 
            if (JOY_Y >= 300 && JOY_Y <= 700){
                state = rot_wait;
            }
            else if (JOY_Y < 300){
                state = rot_do;
            }
            break;
        case rot_do:
            state = rot_hold;
            break;
        case rot_hold:
            if (JOY_Y >= 300 && JOY_Y <= 700){
                state = rot_wait;
            }
            else {
                state = rot_hold;
            }
            break;
        default:
            state = rot_wait;
            break;
    }

    switch (state){
        case rot_wait:
            break;
        case rot_do:
        {
            uint16_t newBitmap = rotatePiece(cur.index, cur.bitmap);
            if (canPlace(board, newBitmap, cur.row, cur.col)){
                cur.bitmap = newBitmap;
            }
            break;
        }
        case rot_hold:
            break;
        default:
            break;
    }
    return state;
}

int Drop_Tick(int state){
    if (paused) return state;
    
    switch (state){
        case drop_init:
            state = drop_run;
            break;
        case drop_run:
            state = drop_run;
            break;
        default:
            state = drop_init;
            break;
    }

    switch (state){
        case drop_init:
            break;
        case drop_run:
            if (JOY_Y > 700 && canPlace(board, cur.bitmap, cur.row + 1, cur.col)){
                cur.row = cur.row + 1;
            }
            break;
        default:
            break;
    }
    return state;
}

int Pause_Tick(int state){
    switch (state){
        case pa_wait:
            if (!(PIND & (1 << PD2))){
                state = pa_toggle;
            }
            else{
                state = pa_wait;
            }
            break;
        case pa_toggle:
            state = pa_hold;
            break;
        case pa_hold:
            if (!(PIND & (1 << PD2))){
                state = pa_hold;
            }
            else{
                state = pa_wait;
            }
            break;
        default:
            state = pa_wait;
            break;
    }

    switch (state){
        case pa_wait:
            break;
        case pa_toggle:
            paused = !paused;
            break;
        case pa_hold:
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