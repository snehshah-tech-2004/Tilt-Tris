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
#include "mpu6050.h"
#include "helper.h"
#include "serialATmega.h"

// ---- shared variables ----
long roll_x10 = 0, pitch_x10 = 0, yaw_x10 = 0;   // tenths of a degree
unsigned char mpu_ok = 0;
unsigned char mpu_status = 0;    // 0 = not found, 1 = calibrating, 2 = running

#define NUM_TASKS 2
#define MPU_DT_MS 20
#define CALIB_SAMPLES 150
#define HALF_TURN (180L * 131L * 1000L)
#define FULL_TURN (2L * HALF_TURN)

typedef struct _task{
	int state;
	unsigned long period;
	unsigned long elapsedTime;
	int (*TickFct)(int);
} task;

const unsigned long MPU_PERIOD = MPU_DT_MS;
const unsigned long SER_PERIOD = 200;
const unsigned long GCD_PERIOD = findGCD(MPU_PERIOD, SER_PERIOD);

task tasks[NUM_TASKS];

enum MPU_States {mpu_st_init, mpu_st_probe, mpu_st_calib, mpu_st_run};
int MPU_Tick(int state);
enum SER_States {ser_st_init, ser_st_print};
int SER_Tick(int state);

void TimerISR() {
	for ( unsigned int i = 0; i < NUM_TASKS; i++ ) {
		if ( tasks[i].elapsedTime == tasks[i].period ) {
			tasks[i].state = tasks[i].TickFct(tasks[i].state);
			tasks[i].elapsedTime = 0;
		}
		tasks[i].elapsedTime += GCD_PERIOD;
	}
}

int main(void) {
    _delay_ms(100);            // let the MPU power up
    serial_init(9600);    // <-- your serial.h init call here

    unsigned char i = 0;
    tasks[i].state = mpu_st_init;
    tasks[i].period = MPU_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &MPU_Tick;
    ++i;
    tasks[i].state = ser_st_init;
    tasks[i].period = SER_PERIOD;
    tasks[i].elapsedTime = tasks[i].period;
    tasks[i].TickFct = &SER_Tick;

    TimerSet(GCD_PERIOD);
    TimerOn();
    set_sleep_mode(SLEEP_MODE_IDLE);
    while (1) { sleep_mode(); }
    return 0;
}

int MPU_Tick(int state) {
    static int16_t gx, gy, gz;
    static long sumX, sumY, sumZ;     // calibration sums
    static long offX, offY, offZ;     // bias (raw counts at rest)
    static long accX, accY, accZ;     // angle accumulators (raw * ms)
    static unsigned int n;

    // ---- transitions ----
    switch (state) {
        case mpu_st_init:
            state = mpu_st_probe;
            break;
        case mpu_st_probe:
            if (mpu_ok) {
                n = 0; sumX = 0; sumY = 0; sumZ = 0;
                state = mpu_st_calib;
            }
            else {
                state = mpu_st_probe;
            }
            break;
        case mpu_st_calib:
            if (n >= CALIB_SAMPLES) {
                offX = sumX / CALIB_SAMPLES;
                offY = sumY / CALIB_SAMPLES;
                offZ = sumZ / CALIB_SAMPLES;
                accX = 0; accY = 0; accZ = 0;
                state = mpu_st_run;
            }
            break;
        case mpu_st_run:
            break;
        default:
            state = mpu_st_init;
            break;
    }

    // ---- actions ----
    switch (state) {
        case mpu_st_init:
            break;
        case mpu_st_probe:
            mpu_status = 0;
            mpu_ok = mpu_begin();
            break;
        case mpu_st_calib:
            mpu_status = 1;
            if (mpu_read_gyro(&gx, &gy, &gz)) {
                sumX += gx; sumY += gy; sumZ += gz;
                n++;
            }
            break;
        case mpu_st_run:
            mpu_status = 2;
            if (mpu_read_gyro(&gx, &gy, &gz)) {
                accX += ((long)gx - offX) * MPU_DT_MS;
                accY += ((long)gy - offY) * MPU_DT_MS;
                accZ += ((long)gz - offZ) * MPU_DT_MS;

                if (accX >  HALF_TURN) accX -= FULL_TURN; else if (accX < -HALF_TURN) accX += FULL_TURN;
                if (accY >  HALF_TURN) accY -= FULL_TURN; else if (accY < -HALF_TURN) accY += FULL_TURN;
                if (accZ >  HALF_TURN) accZ -= FULL_TURN; else if (accZ < -HALF_TURN) accZ += FULL_TURN;

                roll_x10  = accX / 13100L;
                pitch_x10 = accY / 13100L;
                yaw_x10   = accZ / 13100L;
            }
            break;
        default:
            break;
    }
    return state;
}

int SER_Tick(int state) {
    static char line[32];

    switch (state) {
        case ser_st_init:  state = ser_st_print; break;
        case ser_st_print: state = ser_st_print; break;
        default:           state = ser_st_init;  break;
    }

    switch (state) {
        case ser_st_init:
            break;
        case ser_st_print:
            if (mpu_status == 2) {
                line[0] = 'R'; line[1] = ':'; fmt_deg(&line[2], roll_x10);
                line[8] = ' ';
                line[9] = 'P'; line[10] = ':'; fmt_deg(&line[11], pitch_x10);
                line[17] = ' ';
                line[18] = 'Y'; line[19] = ':'; fmt_deg(&line[20], yaw_x10);
                line[26] = '\r'; line[27] = '\n'; line[28] = 0;
                serial_println(line);
            }
            else if (mpu_status == 1) serial_println("Calibrating, keep still...\r\n");
            else                      serial_println("MPU6050 not found, check wiring\r\n");
            break;
        default:
            break;
    }
    return state;
}