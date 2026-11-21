/*        Your Name & E-mail: Sneh Ashish Shah, sshah278@ucr.edu

*         Assignment: Lab Project Demo Video #1

            Exercise Description: 
                I built the display base for my Tetris game. It uses four MAX7219 8x8 LED modules so the screen is 8 wide and 32 tall.
                I control it with an ATmega328P microcontroller using SPI registers and avr.
                I made a buffer in RAM and functions to turn single pixels on, off or read them.
                The video shows a border around the whole screen and a filled square.
                The video also shows the picture scrolling down.
                There are some other functions as well in the .h file which will be used later.
                Next, I will add the Tetris pieces, collision, tilt control and SynchSMs.

*         I acknowledge all content contained herein, excluding template or example code, is my own original work.

*         Demo Link: https://youtu.be/yfCo4Ic8iWc
*/

#include <avr/io.h>
#include <util/delay.h>
#include "max7219.h"

unsigned char count = 0;

int main(void) {
    ledmatrix8x8_init();
    setIntensity(1);

    uint8_t screen[32] = {0};
    drawBorder(screen);
    drawRectangle(screen, 2, 2, 4, 4);
    updateDisplay(screen);

    while (1) {
        if (count <= 30){
            _delay_ms(100);
            scrollDown(screen);
            updateDisplay(screen);
            count = count + 1;
        }
        else {
            drawBorder(screen);
            drawRectangle(screen, 2, 2, 4, 4);
            updateDisplay(screen);
            count = 0;
        }
    }
}