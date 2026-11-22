#ifndef TETRIS_H
#define TETRIS_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include "max7219.h"

const uint16_t PIECE_T = 0x0072;
const uint16_t PIECE_O = 0x0066;
const uint16_t PIECE_S = 0x0036;
const uint16_t PIECE_Z = 0x0063;
const uint16_t PIECE_L = 0x0074;
const uint16_t PIECE_J = 0x0071;
const uint16_t PIECE_I = 0x00F0;

const uint16_t PIECES[7] = { PIECE_T, PIECE_O, PIECE_S, PIECE_Z, PIECE_L, PIECE_J, PIECE_I};

typedef struct {
    uint8_t  index;
    uint16_t bitmap;
    int8_t   row;
    int8_t   col;
} Piece;

void drawPiece(uint8_t* fb, uint16_t bitmap, int8_t row, int8_t col){
    for (int i = 0; i <=3; i++){
        for (int j = 0; j <= 3; j++){
            uint8_t index = i*4 + j;
            if ((bitmap >> index) & 1){
                setPixel(fb, row + i, col + j);
            }
        }
    }
}

// ROTATION IMP NOTES
// Piece indexes in PIECES[]: 0=T 1=O 2=S 3=Z 4=L 5=J 6=I
//
// T, S, Z, L, J -> 3x3 box, center at (1,1)
//     rotateRight3() / rotateLeft3()
// I             -> 4x4 box
//     rotateRight() / rotateLeft()
// O             -> never rotate (stays the same)
//
// Bitmap layout: bit index = row*4 + col, row 0 = top, col 0 = left

uint16_t rotateRight(uint16_t bitmap){
    uint16_t result = 0;
    for (int i = 0; i <=3; i++){
        for (int j = 0; j <= 3; j++){
            uint8_t index = i*4 + j;
            if ((bitmap >> index) & 1){
                result |= ((uint16_t)1 << (j*4 + (3 - i)));
            }
        }
    }
    return result;
}

uint16_t rotateLeft(uint16_t bitmap){
    uint16_t result = 0;
    for (int i = 0; i <=3; i++){
        for (int j = 0; j <= 3; j++){
            uint8_t index = i*4 + j;
            if ((bitmap >> index) & 1){
                result |= ((uint16_t)1 << (((3-j)*4) + i));
            }
        }
    }
    return result;
}

uint16_t rotateRight3(uint16_t bitmap){
    uint16_t result = 0;
    for (int i = 0; i <=2; i++){
        for (int j = 0; j <= 2; j++){
            uint8_t index = i*4 + j;
            if ((bitmap >> index) & 1){
                result |= ((uint16_t)1 << (j*4 + (2 - i)));
            }
        }
    }
    return result;
}

uint16_t rotateLeft3(uint16_t bitmap){
    uint16_t result = 0;
    for (int i = 0; i <=2; i++){
        for (int j = 0; j <= 2; j++){
            uint8_t index = i*4 + j;
            if ((bitmap >> index) & 1){
                result |= ((uint16_t)1 << (((2 - j)*4) + i));
            }
        }
    }
    return result;
}

bool canPlace(uint8_t* board, uint16_t bitmap, int8_t row, int8_t col){
    for (int i = 0; i <= 3; i++){
        for (int j = 0; j <= 3; j++){
            uint8_t index = i*4 + j;
            if ((bitmap >> index) & 1){
                int8_t r = row + i;
                int8_t c = col + j;
                if (c < 0 || c > 7 || r > 31){
                    return false;
                }
                if (getPixel(board, r, c)){
                    return false;
                }
            }
        }
    }
    return true;
}

void renderScreen(uint8_t* board, uint8_t* screen, uint16_t bitmap, int8_t row, int8_t col){
    for (int i = 0; i <= 31; i++){
        screen[i] = board[i];
    }
    drawPiece(screen, bitmap, row, col);
}

void lockPiece(uint8_t* board, uint16_t bitmap, int8_t row, int8_t col){
    drawPiece(board, bitmap, row, col);
}

// typedef struct {
//     uint8_t  index;
//     uint16_t bitmap;
//     int8_t   row;
//     int8_t   col;
// } Piece;

bool spawnPiece(uint8_t* board, Piece* p){
    // p->index = (p->index + 1) % 7;
    p->index = rand() % 7;
    p->bitmap = PIECES[p->index];
    p->row = 0;
    p->col = 2;
    if (canPlace(board, p->bitmap, p->row, p->col)){
        return true;
    }
    else{
        return false; // game over
    }
}

uint16_t rotatePiece(uint8_t index, uint16_t bitmap){
    uint16_t result = bitmap;
    if (index == 0 || index == 2 || index == 3 || index == 4 || index == 5){
        result = rotateRight3(bitmap);
    }
    else if (index == 1){
        result = bitmap;
    }
    else if (index == 6){
        result = rotateRight(bitmap);
    }
    return result;
}

bool isRowFull(uint8_t* board, uint8_t row){
    for (int i = 0; i <= 7; i++){
        if (!getPixel(board, row, i)){
            return false;
        }
    }
    return true;
}

uint8_t clearFullRows(uint8_t* board){
    int8_t row = 31;
    uint16_t count = 0;
    while (row >= 0){
        if (isRowFull(board, row)){
            deleteRow(board, row);
            count++;
        }
        else{
            row--;      
        }
    }
    return count;
}

#endif