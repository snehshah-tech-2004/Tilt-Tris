#include <avr/io.h>
#include <util/delay.h>
#include "max7219.h"

int main(void) {
    // 1. Initialize display
    ledmatrix8x8_init();
    setIntensity(8);

    // 2. 32x8 screen buffer (8 rows x 4 modules = 32 bytes)
    uint8_t screen[32] = {0};
    setPixel(screen, 0, 0);
    setPixel(screen, 0, 7);
    setPixel(screen, 31, 0);
    setPixel(screen, 31, 7);

    // 3. Push buffer to LED matrix
    updateDisplay(screen);

    while (1) {

    }
}
