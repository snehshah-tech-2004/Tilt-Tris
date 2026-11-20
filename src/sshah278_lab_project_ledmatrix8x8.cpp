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

// TODO: Change this depending on which exercise you are doing.
// Exercise 3: 7 tasks
#define NUM_TASKS 1

//Task struct for concurrent synchSMs implmentations
typedef struct _task{
	int state; 		//Task's current state
	unsigned long period; 		//Task period
	unsigned long elapsedTime; 	//Time elapsed since last task tick
	int (*TickFct)(int); 		//Task tick function
} task;

//TODO: Define Periods for each task
// e.g. const unsigned long TASK1_PERIOD = <PERIOD>
const unsigned long PERIOD = 100;
const unsigned long GCD_PERIOD = PERIOD;

task tasks[NUM_TASKS]; // declared task array with NUM_TASKS amount of tasks

//TODO: Define, for each task:
// (1) enums and
// (2) tick functions

enum LCD_States {init, p1, p2} lcd_state;
int LCD_Tick(int state);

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
    DDRC |= 0b00001111;   // vrx, vry, in1, in2, in3, in4
    DDRB |= 0b00111110;   // lcd, servo
    DDRD |= 0b01001100;   // lcd, buttons, buzzer

    PORTC |= 0b00000000;  //
    PORTB |= 0b00000000;  //
    PORTD |= 0b00000000;  //

    unsigned char i = 0;
    ledmatrix8x8_init();
    setIntensity(1);

    //TODO: Initialize tasks here
    // e.g. tasks[0].period = TASK1_PERIOD
    // tasks[0].state = ...
    // tasks[0].elapsedTime = ...
    // tasks[0].TickFct = &task1_tick_function;

    tasks[i].state = init;
    tasks[i].period = LCD_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &LCD_Tick;
    ++i;

    TimerSet(GCD_PERIOD);
    TimerOn();

    set_sleep_mode(SLEEP_MODE_IDLE);

    while (1) {
        sleep_mode();
    }
    return 0;
}

int LCD_Tick(int state) {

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
