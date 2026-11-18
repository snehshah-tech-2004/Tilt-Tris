#include <avr/io.h>
#include <util/delay.h>
#include "max7219.h"

int main(void) {
    // 1. Initialize display
    ledmatrix8x8_init();
    setIntensity(8);

    // 2. 32x8 screen buffer (8 rows x 4 modules = 32 bytes)
    uint8_t screen[32] = {0};

    screen[0] = 0b00000001;  // Row 0, Column 0
    screen[4] = 0b00000001;  // Row 0, Column 1
    screen[8] = 0b00000001;  // Row 0, Column 2
    screen[12] = 0b00000001; // Row 0, Column 3

    // 3. Push buffer to LED matrix
    updateDisplay(screen);
    while (1) {

    }
}
