#include "mpu6050.h"
#include "SerialAtmega.h"

int main(void) {
    int16_t raw, filt = 0;

    serial_init(9600);
    if (!mpu_init()) { serial_println("MPU init FAIL"); while (1); }

    serial_println("Keep flat...");
    mpu_calibrate();
    serial_println("offset:"); serial_println(pitch_offset);

    while (1) {
        if (mpu_read_pitch(&raw)) {
            raw -= pitch_offset;
            filt = (filt * 3 + raw) / 4;
            int8_t move = tilt_move(tilt_zone(filt));
            if (move != 0) serial_println(move);
        }
        _delay_ms(50);
    }
}