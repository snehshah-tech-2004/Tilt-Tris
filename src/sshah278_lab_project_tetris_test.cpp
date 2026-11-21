#include <avr/io.h>
#include <util/delay.h>
#include "max7219.h"
#include "tetris.h"

int main(void) {
    ledmatrix8x8_init();
    setIntensity(1);

    uint8_t screen[32] = {0};
    clearScreen(screen);
    drawPiece(screen, PIECES[0], 0, 2);
    drawPiece(screen, PIECES[1], 4, 2);
    drawPiece(screen, PIECES[2], 8, 2);
    drawPiece(screen, PIECES[3], 12, 2);
    drawPiece(screen, PIECES[4], 16, 2);
    drawPiece(screen, PIECES[5], 20, 2);
    drawPiece(screen, PIECES[6], 24, 2);
    updateDisplay(screen);

    while (1) {
    }
}