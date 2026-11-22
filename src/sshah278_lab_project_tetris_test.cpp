#include <avr/io.h>
#include <util/delay.h>
#include <serialATmega.h>
#include "max7219.h"
#include "tetris.h"

uint8_t board[32] = {0};
uint8_t screen[32] = {0};
uint16_t curBitmap = 0;
int8_t curRow = 0;
int8_t curCol = 0;

int main(void) {
    ledmatrix8x8_init();
    setIntensity(1);
    serial_init(9600);

    // uint16_t result = 0;
    // uint8_t screen[32] = {0};

    // clearScreen(board);
    // Piece cur;
    // cur.index = 6;

    // spawnPiece(board, &cur);                              // T aave
    // renderScreen(board, screen, cur.bitmap, cur.row, cur.col);
    // updateDisplay(screen);
    // _delay_ms(2000);

    // spawnPiece(board, &cur);                              // O aave
    // renderScreen(board, screen, cur.bitmap, cur.row, cur.col);
    // updateDisplay(screen);

    clearScreen(board);
    for (uint8_t r = 0; r < 0; r++){
        for (uint8_t c = 0; c < 8; c++){
            setPixel(board, r, c);
        }
    }

    Piece cur;
    cur.index = 6;
    bool ok = spawnPiece(board, &cur);

    renderScreen(board, screen, 0, 0, 0);     // bitmap 0 = piece nathi, fakt board
    if (!ok){
        for (uint8_t c = 0; c < 8; c++){
            setPixel(screen, 16, c);          // vachche ek line = game over
        }
    }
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