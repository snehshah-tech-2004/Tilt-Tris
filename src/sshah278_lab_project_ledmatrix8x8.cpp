#include <avr/io.h>
#include <util/delay.h>
#include "max7219.h"

int main(void) {
    // 1. Initialize display
    ledmatrix8x8_init();
    setIntensity(1);

    // 2. 32x8 screen buffer (8 rows x 4 modules = 32 bytes)
    uint8_t screen[32] = {0};
    // drawBorder(screen);
    // drawRectangle(screen, 2, 2, 28, 4);
    // setPixel(screen, 2, 3);
    // movePixel(screen, 2, 3, 5, 6);
    // dropDot(screen, 4, 100);

    // 3. Push buffer to LED matrix
    // updateDisplay(screen);
    drawRectangle(screen, 2, 2, 4, 4);
    
    updateDisplay(screen);

    deleteRow(screen, 3);
    updateDisplay(screen);

    while (1) {
        
        // _delay_ms(1000);
        // scrollDown(screen);
        // updateDisplay(screen);
    }
}
