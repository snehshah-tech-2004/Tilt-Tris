/*        Your Name & E-mail: Sneh Ashish Shah, sshah278@ucr.edu

*         Assignment: Lab Project  Exercise #3

            Exercise Description: 

*         I acknowledge all content contained herein, excluding template or example code, is my own original work.

*         Demo Link: <URL>
*/

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <avr/sleep.h>
#include <stdlib.h>

#include "timerISR.h"
#include "max7219.h"
#include "helper.h"
#include "tetris.h"
#include "adc.h"
#include "buzzer.h"
#include "mpu6050.h"

//TODO: declare variables for cross-task communication
uint8_t board[32] = {0};
uint8_t screen[32] = {0};
unsigned int JOY_X = 0;
unsigned int JOY_Y = 0;
unsigned int JOY_SW = 0;
int8_t moveDir = 0;
uint8_t mpuOK = 0;     

#define TILT_STEP 10     
#define TILT_HYST 2 
#define TILT_CENTER_COL 2   
#define ROLL_SIGN       -1    
#define ROLL_DROP_ON    20    
#define ROLL_DROP_OFF   12    
#define FLICK_DELTA     12    
#define ROLL_FLICK_MIN   6    
#define ROLL_REARM       4  

uint8_t stackH = 0;
#define DANGER1 12     // stack height where the music starts to speed up
#define DANGER2 18
#define DANGER3 24  

int16_t rollFilt = 0;
uint8_t mpuDrop = 0;          
uint8_t mpuRotate = 0; 
uint8_t joyOwns = 0;       

uint16_t rowsCleared = 0;
uint8_t level = 1;
unsigned int gravityInterval = 500;
uint8_t sfxRequest = 0;
Piece cur;

uint16_t hi[3] = {0, 0, 0};
uint16_t score = 0;
uint8_t lastRank = 0;
uint16_t overTicks = 0;

enum {GS_START, GS_PLAY, GS_PAUSED, GS_OVER, GS_LEVEL};
uint8_t gameState = GS_START;
uint8_t levelTicks = 0;

// TODO: Change this depending on which exercise you are doing.
#define NUM_TASKS 10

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
const unsigned long GRAVITY_PERIOD = 50;
const unsigned long LRSHIFT_PERIOD = 100;
const unsigned long ROTATE_PERIOD = 100;
const unsigned long DROP_PERIOD = 100;
const unsigned long PAUSED_PERIOD = 50;
const unsigned long RESET_PERIOD = 50;
const unsigned long BUZZER_PERIOD = 50;
const unsigned long MPU_PERIOD = 50;
const unsigned long GCD_PERIOD = findGCD(findGCD(findGCD(findGCD(findGCD(findGCD(findGCD(findGCD(findGCD(DISPLAY_PERIOD, GRAVITY_PERIOD), ADC_PERIOD), LRSHIFT_PERIOD), ROTATE_PERIOD), DROP_PERIOD), PAUSED_PERIOD), RESET_PERIOD), BUZZER_PERIOD), MPU_PERIOD);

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

enum Reset_States {re_wait, re_do, re_hold} Reset_state;
int Reset_Tick(int state);

enum Buzz_States {bz_wait, bz_play} Buzzer_state;
int Buzzer_Tick(int state);

enum MPU_States {mt_init, mt_run} mpu_state;
int MPU_Tick(int state);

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

void resetGame(){
    clearScreen(board);
    score = 0;
    gameState = GS_START;
    rowsCleared = 0;
    level = 1;
    gravityInterval = 500;
    levelTicks = 0;
    sfxRequest = 0;
    lastRank = 0;
    overTicks = 0;
    stackH = 0;
    spawnPiece(board, &cur);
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

    mpuOK = mpu_init();
    if (mpuOK){
        mpu_calibrate();
    } 

    buzzerInit();
    loadHighScores(hi);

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
    tasks[i].state = mt_init;
    tasks[i].period = MPU_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &MPU_Tick;
    ++i;
    tasks[i].state = pa_wait;
    tasks[i].period = PAUSED_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &Pause_Tick;
    ++i;
    tasks[i].state = re_wait;
    tasks[i].period = RESET_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &Reset_Tick;
    ++i;
    tasks[i].state = bz_wait;
    tasks[i].period = BUZZER_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &Buzzer_Tick;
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
    static uint8_t blink = 0;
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
            if (gameState == GS_PLAY || gameState == GS_PAUSED){
                renderScreen(board, screen, cur.bitmap, cur.row, cur.col);
            }
            else if (gameState == GS_START){
                blink++;
                if (blink >= 40){
                    blink = 0;
                }
                clearScreen(screen);
                if (blink < 20){
                    drawWord(screen, WORD_TILT);
                }
                else {
                    drawWord(screen, WORD_TRIS);
                }
            }
            else if (gameState == GS_LEVEL){
                uint8_t lv[4] = {9, 5, 21, (uint8_t)(11 + level)};
                clearScreen(screen);
                drawWord(screen, lv);
                levelTicks++;
                if (levelTicks >= 40){
                    levelTicks = 0;
                    gameState = GS_PLAY;
                }
            }
            else{
                uint8_t w[4];
                clearScreen(screen);
                if (overTicks < 20){
                    drawWord(screen, WORD_GAME);
                }
                else if (overTicks < 40){
                    drawWord(screen, WORD_OVER);
                }
                else if (overTicks < 80){
                    scoreWord(score, w);
                    drawWord(screen, w);
                }
                else if (overTicks < 260){
                    uint8_t t = overTicks - 80;  
                    uint8_t r = t / 60;                
                    if ((t % 60) < 20){
                        w[0] = 21; w[1] = 21; w[2] = 11 + r + 1; w[3] = 21; 
                    }
                    else{
                        scoreWord(hi[r], w);
                    }
                    drawWord(screen, w);
                }
                else if (lastRank == 1 && overTicks < 300){
                    drawWord(screen, WORD_WIN);                       // 2 sec
                }
                else if (lastRank >= 2 && overTicks < 300){
                    if (overTicks < 280) drawWord(screen, WORD_GOOD); 
                    else                 drawWord(screen, WORD_GAME);
                }
                else if (lastRank <= 1){                             
                    uint16_t start = (lastRank == 1) ? 300 : 260;
                    const uint8_t* msg = (lastRank == 1) ? MSG_NEWHI : MSG_LUCK;
                    uint8_t len = (lastRank == 1) ? MSG_NEWHI_LEN : MSG_LUCK_LEN;
                    uint16_t p = (overTicks - start) / 2; 
                    if (p >= (uint16_t)len * 8 + 32){
                        overTicks = 0;                                
                    }
                    else{
                        drawScroll(screen, msg, len, p);
                    }
                }
                else{
                    overTicks = 0;                                   
                }
                overTicks++;
            }
            updateDisplay(screen);
            break;
        default:
            break;
    }
    return state;
}

int Gravity_Tick(int state){
    static unsigned int gravCount = 0;
    if (gameState != GS_PLAY) return state;

    gravCount += GRAVITY_PERIOD;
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
            if (gravCount >= gravityInterval){
                gravCount = 0;
                if (canPlace(board, cur.bitmap, cur.row + 1, cur.col)){
                    cur.row = cur.row + 1;
                }
                else{
                    lockPiece(board, cur.bitmap, cur.row, cur.col);
                    uint8_t n = clearFullRows(board);
                    stackH = stackHeight(board);

                    if (n > 0) {
                        sfxRequest = (n == 4) ? 2 : 1;
                    }

                    rowsCleared += n;
                    static const uint8_t pts[5] = {0, 1, 3, 5, 8};
                    score += pts[n > 4 ? 4 : n];

                    uint8_t oldLevel = level;
                    level = 1 + (rowsCleared / 3);
                    if (level > 5){
                        level = 5;
                    }

                    gravityInterval = 500 - ((level - 1) * 100);
                    if (gravityInterval < 100){
                        gravityInterval = 100;
                    }
                    if (!spawnPiece(board, &cur)){
                        lastRank = insertScore(hi, score);
                        saveHighScores(hi);
                        overTicks = 0;
                        gameState = GS_OVER;
                    }
                    else if (level > oldLevel){
                        levelTicks = 0;
                        gameState = GS_LEVEL;
                    }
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
    if (gameState != GS_PLAY) return state;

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
    if (gameState != GS_PLAY) return state;

    switch(state){
        case rot_wait: 
            if (JOY_Y < 300 || mpuRotate){
                state = rot_do;
            }
            else{
                state = rot_wait;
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
            mpuRotate = 0;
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
    if (gameState != GS_PLAY) return state;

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
            if ((JOY_Y > 700 || mpuDrop) && canPlace(board, cur.bitmap, cur.row + 1, cur.col)){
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
            if (gameState == GS_START){
                levelTicks = 0;
                gameState = GS_LEVEL;
            }
            else if (gameState == GS_PLAY){
                gameState = GS_PAUSED;
            }
            else if (gameState == GS_PAUSED){
                gameState = GS_PLAY;
            }
            break;
        case pa_hold:
            break;
        default:
            break;
    }
    return state;
}

int Reset_Tick(int state){
    static uint8_t lowCount = 0;
    switch (state){
        case re_wait:
            if (!(PIND & (1 << PD4))){
                lowCount++;
                if (lowCount >= 3){
                    lowCount = 0;
                    state = re_do;
                }
            }
            else{
                lowCount = 0;
            }
            break;
        case re_do:
            state = re_hold;
            break;
        case re_hold:
            if (!(PIND & (1 << PD4))){
                state = re_hold;
            }
            else{
                state = re_wait;
            }
            break;
        default:
            state = re_wait;
            break;
    }

    switch (state){
        case re_wait:
            break;
        case re_do:
            if (gameState != GS_START){
                resetGame();
            }
            break;
        case re_hold:
            break;
        default:
            break;
    }
    return state;
}

int Buzzer_Tick(int state){
    static const Note* song = 0;
    static uint8_t len = 0, loop = 0, idx = 0, left = 0, lastMode = 255, tempo = 1;
    static const Note* sfx = 0;
    static uint8_t sfxLen = 0, sfxIdx = 0, sfxLeft = 0;

    switch (state){
        case bz_wait: 
            state = bz_play; 
            break;
        case bz_play:  
            state = bz_play; 
            break;
        default:      
            state = bz_wait; 
            break;
    }

    switch (state){
        case bz_play:
            if (gameState != lastMode){
                sfx = 0;                                  
                if (gameState == GS_PAUSED){
                    buzzerOff();                       
                }
                else if (lastMode == GS_PAUSED && gameState == GS_PLAY){
                    left = 0;                         
                }
                else{
                    idx = 0; left = 0;
                    buzzerOff();
                    switch (gameState){
                        case GS_START: 
                            song = TITLE_TUNE; len = TITLE_LEN; loop = 1; tempo = 2; 
                            break;
                        case GS_PLAY:  
                            song = PLAY_TUNE;  len = PLAY_LEN;  loop = 1; tempo = 1; 
                            break;
                        case GS_LEVEL: 
                            song = LEVEL_TUNE; len = LEVEL_LEN; loop = 0; tempo = 1; 
                            break;
                        case GS_OVER:  
                            song = OVER_TUNE;  len = OVER_LEN;  loop = 0; tempo = 1; 
                            break;
                    }
                }
                lastMode = gameState;
            }

            if (sfxRequest){                               
                if (gameState == GS_PLAY){
                    sfx = (sfxRequest == 2) ? BIG_SFX : LINE_SFX;
                    sfxLen = (sfxRequest == 2) ? BIG_LEN : LINE_LEN;
                    sfxIdx = 0; sfxLeft = 0;
                }
                sfxRequest = 0;
            }

            if (sfx != 0){                                
                if (sfxLeft == 0){
                    if (sfxIdx >= sfxLen){
                        sfx = 0;                           
                        left = 0;                          
                        buzzerOff();
                        break;
                    }
                    Note n = sfx[sfxIdx++];
                    if (n.ocr == REST){
                        buzzerOff();
                    }
                    else{
                        buzzerOn(n.ocr);
                    }
                    sfxLeft = n.ticks;
                }
                sfxLeft--;
                break;
            }

            if (gameState == GS_PAUSED || song == 0){
                break;
            }
            if (left == 0){
                if (idx >= len){
                    if (loop){ 
                        idx = 0; 
                    }
                    else { 
                        buzzerOff(); 
                        song = 0; 
                        break; 
                    }
                }
                Note n = song[idx++];
                uint8_t ocr = n.ocr;
                uint8_t ticks = n.ticks * tempo;

                if (song == PLAY_TUNE){
                    static const uint8_t pctT[4]   = {100, 85, 70, 55};   // note length in %
                    static const uint8_t pitchN[4] = {64, 60, 57, 54};    // /64: 1, 2, 3 semitones up
                    uint8_t danger = 0;
                    if (stackH >= DANGER3)      danger = 3;
                    else if (stackH >= DANGER2) danger = 2;
                    else if (stackH >= DANGER1) danger = 1;

                    ticks = (n.ticks * pctT[danger] + 50) / 100;
                    if (ticks < 1) ticks = 1;
                    if (ocr != REST) ocr = (ocr * pitchN[danger]) / 64;
                }

                if (ocr == REST) {
                    buzzerOff(); 
                }
                else {
                    buzzerOn(ocr);
                }
                left = ticks;
            }
            left--;
            break;
        default:
            break;
    }
    return state;
}

int MPU_Tick(int state){
    static int16_t filt = 0;
    static int8_t slot = 0;
    static int8_t lastSlot = 0;

    static int16_t prev1 = 0, prev2 = 0;
    static uint8_t armed = 1;

    switch (state){
        case mt_init:
            state = mt_run;
            break;
        case mt_run:
            state = mt_run;
            break;
        default:
            state = mt_init;
            break;
    }

    switch (state){
        case mt_init:
            break;
                case mt_run:
            if (mpuOK){
                int16_t raw;
                if (mpu_read_pitch(&raw)){
                    raw -= pitch_offset;
                    filt = (filt + raw) / 2;

                    while (slot < 4 && filt > slot * TILT_STEP + TILT_STEP / 2 + TILT_HYST){
                        slot++;
                    }
                    while (slot > -4 && filt < slot * TILT_STEP - TILT_STEP / 2 - TILT_HYST){
                        slot--;
                    }
                    if (slot != lastSlot){
                        lastSlot = slot;
                        joyOwns = 0;         
                    }
                }

                int16_t rr;
                if (mpu_read_roll(&rr)){
                    int16_t roll = ROLL_SIGN * (rr - roll_offset);
                    rollFilt = (rollFilt + roll) / 2;

                    if (gameState == GS_PLAY && JOY_Y >= 300 && JOY_Y <= 700){
                        if (!mpuDrop && rollFilt >= ROLL_DROP_ON){
                            mpuDrop = 1;
                        }
                        else if (mpuDrop && rollFilt <= ROLL_DROP_OFF){
                            mpuDrop = 0;
                        }

                        if (!armed && roll > -ROLL_REARM){
                            armed = 1;
                        }
                        if (armed && !mpuDrop && roll < -ROLL_FLICK_MIN && (roll - prev2) <= -FLICK_DELTA){
                            mpuRotate = 1;
                            armed = 0;
                        }
                    }
                    else{
                        mpuDrop = 0;       
                        mpuRotate = 0;
                    }
                    prev2 = prev1;
                    prev1 = roll;
                }

                if (JOY_X < 300 || JOY_X > 700){
                    joyOwns = 1;              
                }

                if (gameState == GS_PLAY && !joyOwns){
                    int8_t target = TILT_CENTER_COL - slot;
                    if (cur.col > target && canPlace(board, cur.bitmap, cur.row, cur.col - 1)){
                        cur.col = cur.col - 1;
                    }
                    else if (cur.col < target && canPlace(board, cur.bitmap, cur.row, cur.col + 1)){
                        cur.col = cur.col + 1;
                    }
                }
            }
            break;
        default:
            break;
    }
    return state;
}