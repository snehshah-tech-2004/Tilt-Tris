<<<<<<< HEAD
/*        Your Name & E-mail: Sneh Ashish Shah, sshah278@ucr.edu

*         Assignment: Lab Project - MPU 6050 Readings

*         Exercise Description: // TO BE DONE

*         I acknowledge all content contained herein, excluding template or example code, is my own original work.

*         Demo Link: <URL>
*/

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <avr/sleep.h>

#include "timerISR.h"
#include "periph.h"
#include "LCD.h"
#include "helper.h"

//TODO: declare variables for cross-task communication
unsigned short joystick_value_x = 0;
unsigned short joystick_value_y = 0;
int phases[8] = {0b0001, 0b0011, 0b0010, 0b0110, 0b0100, 0b1100, 0b1000, 0b1001};
unsigned char stepper_direction = 0;
unsigned char rbutton_pressed = 0;
unsigned char lbutton_pressed = 0;

#define STEPPER_SHIFT 0          // PortC
#define STEPPER_MASK  (0x0F << STEPPER_SHIFT)

// TODO: Change this depending on which exercise you are doing.
// Exercise 3: 7 tasks
#define NUM_TASKS 7

//Task struct for concurrent synchSMs implmentations
typedef struct _task{
	int state; 		//Task's current state
	unsigned long period; 		//Task period
	unsigned long elapsedTime; 	//Time elapsed since last task tick
	int (*TickFct)(int); 		//Task tick function
} task;

//TODO: Define Periods for each task
// e.g. const unsined long TASK1_PERIOD = <PERIOD>
const unsigned long LCD_PERIOD = 50;
const unsigned long JOYSTICK_PERIOD = 100;
unsigned long STEPPER_PERIOD = 5;
const unsigned long SERVO_PERIOD = 20;
const unsigned long RIGHT_BUTTON_PERIOD = 50;
const unsigned long LEFT_BUTTON_PERIOD = 50;
const unsigned long BUZZER_PERIOD = 150;
const unsigned long GCD_PERIOD = findGCD(findGCD(findGCD(findGCD(findGCD(findGCD(LCD_PERIOD, JOYSTICK_PERIOD), STEPPER_PERIOD), SERVO_PERIOD), BUZZER_PERIOD), RIGHT_BUTTON_PERIOD), LEFT_BUTTON_PERIOD);

void servo_init_fn(void) {
    TCCR1A |= (1 << WGM11) | (1 << COM1A1);
    TCCR1B |= (1 << WGM12) | (1 << WGM13) | (1 << CS11);
    ICR1 = 39999;
    OCR1A = 2999;
}

void buzzer_init_fn(void) {
    OCR0A = 255;
    TCCR0A |= (1 << COM0A1);// use Channel A
    TCCR0A |= (1 << WGM01) | (1 << WGM00);// set fast PWM Mode
    TCCR0B = (TCCR0B & 0xF8) | 0x03;
}

void buzzer_tone_on(unsigned char tone) {
    OCR0A = 128;
    if (tone >= 1 && tone <=4) {
        TCCR0B = (TCCR0B & 0xF8) | (0x01 + tone); // set prescaler to 8
    }
}

void buzzer_tone_off(void) {
    OCR0A = 255;
}

task tasks[NUM_TASKS]; // declared task array with NUM_TASKS amount of tasks

//TODO: Define, for each task:
// (1) enums and
// (2) tick functions

enum LCD_States {init, p1, p2} lcd_state;
int LCD_Tick(int state);

enum JOYSTICK_States {joystick_init, joystick_read} joystick_state;
int JOYSTICK_Tick(int state);

enum STEPPER_States {stepper_init, stepper_idle, stepper_cw, stepper_ccw} stepper_state;
int STEPPER_Tick(int state);

enum SERVO_States {servo_init, servo_move} servo_state;
int SERVO_Tick(int state);

enum RIGHT_BUTTON_States {right_init, right_wait, right_pressed, right_released} right_button_state;
int RIGHT_BUTTON_Tick(int state);

enum LEFT_BUTTON_States {left_init, left_wait, left_pressed, left_released} left_button_state;
int LEFT_BUTTON_Tick(int state);

enum BUZZER_States {buzzer_init, buzzer_idle, buzzer_inc1, buzzer_inc2, buzzer_dec1, buzzer_dec2} buzzer_state;
int BUZZER_Tick(int state);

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
    _delay_ms(50);
    lcd_init();
    servo_init_fn();
    ADC_init();
    buzzer_init_fn();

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
    tasks[i].state = joystick_init;
    tasks[i].period = JOYSTICK_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &JOYSTICK_Tick;
    ++i;
    tasks[i].state = stepper_init;
    tasks[i].period = STEPPER_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &STEPPER_Tick;
    ++i;
    tasks[i].state = servo_init;
    tasks[i].period = SERVO_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &SERVO_Tick;
    ++i;
    tasks[i].state = right_init;
    tasks[i].period = RIGHT_BUTTON_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &RIGHT_BUTTON_Tick;
    ++i;
    tasks[i].state = left_init;
    tasks[i].period = LEFT_BUTTON_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &LEFT_BUTTON_Tick;
    ++i;
    tasks[i].state = buzzer_init;
    tasks[i].period = BUZZER_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &BUZZER_Tick;

    TimerSet(GCD_PERIOD);
    TimerOn();

    set_sleep_mode(SLEEP_MODE_IDLE);

    while (1) {
        sleep_mode();
    }
    return 0;
}

int LCD_Tick(int state) {
    static int lastT = -1, lastS = -1;

    switch (state) {
        case init:
            state = p1;
            break;
        case p1:
            state = p2;
            break;
        case p2:
            state = p1;
            break;
        default:
            state = init;
            break;
    }

    switch (state) {
        case init:
            break;
        case p1: 
            if ((stepper_direction != 0) != lastT) {
                lastT = (stepper_direction != 0);
                lcd_goto_xy(0, 0);
                lcd_write_str(lastT ? (char*)"Stepper Active  " : (char*)"                ");
            }
            break;
        case p2: 
            if ((joystick_value_x < 400 || joystick_value_x > 600) != lastS) {
                lastS = (joystick_value_x < 400 || joystick_value_x > 600);
                lcd_goto_xy(1, 0);
                lcd_write_str(lastS ? (char*)"Servo Active    " : (char*)"                ");
            }
            break;
        default:
            break;
    }
    return state;
}

int JOYSTICK_Tick(int state) {
    switch (state) {
        case joystick_init:
            state = joystick_read;
            break;
        case joystick_read:
            state = joystick_read;
            break;
        default:
            state = joystick_init;
            break;
    }
    switch (state) {
        case joystick_init:
            break;
        case joystick_read:
            joystick_value_x = ADC_read(4);
            joystick_value_y = ADC_read(5);
            if (joystick_value_y < 400) {
                stepper_direction = 1;
            }
            else if (joystick_value_y > 600) {
                stepper_direction = 2;
            }
            else {
                stepper_direction = 0;
            }
            break;
        default:
            break;
    }
    return state;
}

int STEPPER_Tick(int state) {
    static signed char idx = 0;
    switch (state) {
        case stepper_init:
            state = stepper_idle;
            break;
        case stepper_idle:
            if (stepper_direction == 1) {
                state = stepper_cw;
            }
            else if (stepper_direction == 2) {
                state = stepper_ccw;
            }
            else {
                state = stepper_idle;
            }
            break;
        case stepper_cw:
            if (stepper_direction != 1) {
                state = stepper_idle;
            }
            break;
        case stepper_ccw:
            if (stepper_direction != 2) {
                state = stepper_idle;
            }
            break;
        default:
            state = stepper_init;
            break;
    }

    switch (state) {
        case stepper_init:
            break;
        case stepper_idle:
            PORTC = (PORTC & ~STEPPER_MASK);
            break;
        case stepper_cw:
            PORTC = (PORTC & ~STEPPER_MASK) | (phases[idx] << STEPPER_SHIFT);
            if (++idx > 7) {
                idx = 0;
            }
            break;
        case stepper_ccw:
            PORTC = (PORTC & ~STEPPER_MASK) | (phases[idx] << STEPPER_SHIFT);
            if (--idx < 0) {
                idx = 7;
            }
            break;
        default:
            break;
    }
    return state;
}

int SERVO_Tick(int state) {
    switch (state) {
        case servo_init:
            state = servo_move;
            break;
        case servo_move:
            state = servo_move;
            break;
        default:
            state = servo_init;
            break;
    }

    switch (state) {
        case servo_init:
            break;
        case servo_move:
            OCR1A = 999 + (unsigned long)joystick_value_x * 4000UL / 1023;
            break;
        default:
            break;
    }
    return state;
}

int RIGHT_BUTTON_Tick(int state) {
    switch (state) {
        case right_init:
            state = right_wait;
            break;
        case right_wait:
            if (PIND & 0b00100000) {
                state = right_pressed;
            }
            else {
                state = right_wait;
            }
            break;
        case right_pressed:
            if (PIND & 0b00100000) {
                state = right_pressed;
            }
            else {
                state = right_released;
            }
            break;
        case right_released:
            if (PIND & 0b00100000) {
                state = right_pressed;
            }
            else {
                state = right_wait;
            }
            break;
        default:
            state = right_init;
            break;
    }

    switch (state) {
        case right_init:
            break;
        case right_wait:
            break;
        case right_pressed:
            break;
        case right_released:
            if (STEPPER_PERIOD > 5) {
                STEPPER_PERIOD -= 5;
                tasks[2].period = STEPPER_PERIOD;
                tasks[2].elapsedTime = 0;
                rbutton_pressed = 1;
            }
            break;
        default:
            break;
    }
    return state;
}

int LEFT_BUTTON_Tick(int state) {
    switch (state) {
        case left_init:
            state = left_wait;
            break;
        case left_wait:
            if (PIND & 0b00010000) {
                state = left_pressed;
            }
            else {
                state = left_wait;
            }
            break;
        case left_pressed:
            if (PIND & 0b00010000) {
                state = left_pressed;
            }
            else {
                state = left_released;
            }
            break;
        case left_released:
            if (PIND & 0b00010000) {
                state = left_pressed;
            }
            else {
                state = left_wait;
            }
            break;
        default:
            state = left_init;
            break;
    }

    switch (state) {
        case left_init:
            break;
        case left_wait:
            break;
        case left_pressed:
            break;
        case left_released:
            if (STEPPER_PERIOD < 30) {
                STEPPER_PERIOD += 5;
                tasks[2].period = STEPPER_PERIOD;
                tasks[2].elapsedTime = 0;
                lbutton_pressed = 1;
            }
            break;
        default:
            break;
    }
    return state;
}

int BUZZER_Tick(int state) {
    switch (state) {
        case buzzer_init:
            state = buzzer_idle;
            break;
        case buzzer_idle:
            if (rbutton_pressed) {
                rbutton_pressed = 0;
                state = buzzer_inc1;
            }
            else if (lbutton_pressed) {
                lbutton_pressed = 0;
                state = buzzer_dec1;
            }
            break;
        case buzzer_inc1:
            state = buzzer_inc2;
            break;
        case buzzer_inc2:
            state = buzzer_idle;
            break;
        case buzzer_dec1:
            state = buzzer_dec2;
            break;
        case buzzer_dec2:
            state = buzzer_idle;
            break;
        default:
            state = buzzer_init;
            break;
    }

    switch (state) {
        case buzzer_idle:
            buzzer_tone_off();
            break;
        case buzzer_inc1:
            buzzer_tone_on(2);   // 977 Hz
            break;
        case buzzer_inc2:
            buzzer_tone_on(1);   // 7812 Hz
            break;
        case buzzer_dec1:
            buzzer_tone_on(2);   // 977 Hz
            break;
        case buzzer_dec2:
            buzzer_tone_on(3);   // 244 Hz
            break;
        default:
            break;
    }
    return state;
=======
#include <Arduino.h>

// put function declarations here:
int myFunction(int, int);

void setup() {
  // put your setup code here, to run once:
  int result = myFunction(2, 3);
}

void loop() {
  // put your main code here, to run repeatedly:
}

// put function definitions here:
int myFunction(int x, int y) {
  return x + y;
>>>>>>> 0be37ddabe2190abdfec3dc424ad368d0abaaa95
}