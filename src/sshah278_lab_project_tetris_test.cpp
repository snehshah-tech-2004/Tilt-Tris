#include <avr/io.h>
#include <util/delay.h>
#include <serialATmega.h>
#include "max7219.h"
#include "tetris.h"

int main(void) {
    ledmatrix8x8_init();
    setIntensity(1);
    serial_init(9600);

    // uint16_t result = 0;
    // uint8_t screen[32] = {0};

    // clearScreen(screen);
    drawBorder(board);
    curBitmap = PIECE_T;
    curRow = 5;
    curCol = 2;
    renderScreen();
    updateDisplay(screen);
    _delay_ms(2000);
    curRow = 12;
    renderScreen();
    updateDisplay(screen);


    // if (canPlace(board, PIECE_T, 30, -1)){
    //     serial_println("True");
    // }
    // else{
    //     serial_println("False");
    // }

    while (1) {
    }
}