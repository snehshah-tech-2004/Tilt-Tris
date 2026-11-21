/*        Your Name & E-mail: Sneh Ashish Shah, sshah278@ucr.edu

*         Assignment: Lab Project  Exercise #1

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

//TODO: declare variables for cross-task communication
uint8_t screen[32] = {0};
static uint8_t col1 = 2;
static uint8_t col2 = 5;
static uint8_t row1 = 0;
static uint8_t row2 = 0;

// TODO: Change this depending on which exercise you are doing.
#define NUM_TASKS 3

//Task struct for concurrent synchSMs implmentations
typedef struct _task{
	int state; 		//Task's current state
	unsigned long period; 		//Task period
	unsigned long elapsedTime; 	//Time elapsed since last task tick
	int (*TickFct)(int); 		//Task tick function
} task;

//TODO: Define Periods for each task
const unsigned long DROP_PERIOD_1 = 200;
const unsigned long DROP_PERIOD_2 = 400;
const unsigned long DISPLAY_PERIOD = 100;

const unsigned long GCD_PERIOD = findGCD(findGCD(DROP_PERIOD_1, DROP_PERIOD_2), DISPLAY_PERIOD);

task tasks[NUM_TASKS]; // declared task array with NUM_TASKS amount of tasks

//TODO: Define, for each task:
// (1) enums and
// (2) tick functions

enum DropDot_States_1 {init1, fall1} dot_state_1;
int DropDot_Tick_1(int state);
enum DropDot_States_2 {init2, fall2} dot_state_2;
int DropDot_Tick_2(int state);
enum Display_States {display_init, display_update} display_state;
int Display_Tick(int state);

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

    //TODO: Initialize tasks here
    // e.g. tasks[0].period = TASK1_PERIOD
    // tasks[0].state = ...
    // tasks[0].elapsedTime = ...
    // tasks[0].TickFct = &task1_tick_function;

    tasks[i].state = init1;
    tasks[i].period = DROP_PERIOD_1;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &DropDot_Tick_1;
    ++i;
    tasks[i].state = init2;
    tasks[i].period = DROP_PERIOD_2;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &DropDot_Tick_2;
    ++i;
    tasks[i].state = display_init;
    tasks[i].period = DISPLAY_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &Display_Tick;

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
            updateDisplay(screen);
            break;
        default:
            break;
    }
    return state;
}

int DropDot_Tick_2(int state){
    switch (state){
        case init2:
            if (col2 <= 7){
                state = fall2;
            }
            break;
        case fall2:
            state = fall2;
            break;
        default:
            state = init2;
            break;
    }

    switch (state){
        case init2:
            break;
        case fall2:
            clearPixel(screen, row2, col2);
            if (row2 <= 30){
                row2 = row2 + 1;
            }
            else{
                row2 = 0;
            }
            setPixel(screen, row2, col2);
            break;
        default:
            break;
    }
    return state;
}

int DropDot_Tick_1(int state){
    switch (state){
        case init1:
            if (col1 <= 7){
                state = fall1;
            }
            break;
        case fall1:
            state = fall1;
            break;
        default:
            state = init1;
            break;
    }

    switch (state){
        case init1:
            break;
        case fall1:
            clearPixel(screen, row1, col1);
            if (row1 <= 30){
                row1 = row1 + 1;
            }
            else{
                row1 = 0;
            }
            setPixel(screen, row1, col1);
            break;
        default:
            break;
    }
    return state;
}

// #include <avr/io.h>
// #include <util/delay.h>
// #include "max7219.h"

// int main(void) {
//     // 1. Initialize display
//     ledmatrix8x8_init();
//     setIntensity(1);

//     // 2. 32x8 screen buffer (8 rows x 4 modules = 32 bytes)
//     uint8_t screen[32] = {0};
//     // drawBorder(screen);
//     // drawRectangle(screen, 2, 2, 28, 4);
//     // setPixel(screen, 2, 3);
//     // movePixel(screen, 2, 3, 5, 6);
//     // dropDot(screen, 4, 100);

//     // 3. Push buffer to LED matrix
//     // updateDisplay(screen);
//     drawRectangle(screen, 2, 2, 4, 4);
    
//     updateDisplay(screen);

//     deleteRow(screen, 3);
//     updateDisplay(screen);

//     while (1) {
        
//         // _delay_ms(1000);
//         // scrollDown(screen);
//         // updateDisplay(screen);
//     }
// }
