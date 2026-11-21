#ifndef TETRIS_H
#define TETRIS_H

#include <stdint.h>
#include "max7219.h"

const uint16_t PIECE_T = 0x0072;
const uint16_t PIECE_O = 0x0033;
const uint16_t PIECE_S = 0x0036;
const uint16_t PIECE_Z = 0x0063;
const uint16_t PIECE_L = 0x0311;
const uint16_t PIECE_J = 0x0322;
const uint16_t PIECE_I = 0x1111;

const uint16_t PIECES[7] = { PIECE_T, PIECE_O, PIECE_S, PIECE_Z, PIECE_L, PIECE_J, PIECE_I};

void drawPiece(uint8_t* fb, uint16_t bitmap, uint8_t row, uint8_t col){
    for (int i = 0; i <=3; i++){
        for (int j = 0; j <= 3; j++){
            uint8_t index = i*4 + j;
            if ((bitmap >> index) & 1){
                setPixel(fb, row + i, col + j);
            }
        }
    }
}

void rotateRight(uint16_t bitmap){
    uint16_t result = 0;
    for (int i = 0; i <=3; i++){
        for (int j = 0; j <= 3; j++){
            uint8_t index = i*4 + j;
            if ((bitmap >> index) & 1){
                result |= (1 << (j*4 + (3 - i)));
            }
        }
    }
    return result;
}

void rotateLeft(uint16_t bitmap){
    uint16_t result = 0;
    for (int i = 0; i <=3; i++){
        for (int j = 0; j <= 3; j++){
            uint8_t index = i*4 + j;
            if ((bitmap >> index) & 1){
                result |= (1 << (((3-j)*4) + i));
            }
        }
    }
    return result;
}


#endif