#include <avr/io.h>
#include <util/delay.h>
#include "max7219.h"
#include "tetris.h"

int main(void) {
    ledmatrix8x8_init();
    setIntensity(1);

    uint16_t result = 0;
    uint8_t screen[32] = {0};

    clearScreen(screen);
    drawPiece(screen, PIECES[2], 0, 2);
    result = rotateRight3(PIECES[2]);
    drawPiece(screen, result, 4, 2);
    result = rotateRight3(result);
    drawPiece(screen, result, 8, 2);
    result = rotateRight3(result);
    drawPiece(screen, result, 12, 2);
    result = rotateLeft3(result);
    drawPiece(screen, result, 16, 2);
    result = rotateLeft3(result);
    drawPiece(screen, result, 20, 2);
    result = rotateLeft3(result);
    drawPiece(screen, result, 24, 2);
    result = rotateLeft3(result);
    drawPiece(screen, result, 28, 2);
    updateDisplay(screen);
    

    while (1) {
    }
}