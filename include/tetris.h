#ifndef TETRIS_H
#define TETRIS_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include "max7219.h"
#include "eeprom.h"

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

// index: 0=G 1=A 2=M 3=E 4=O 5=V 6=R 7=T 8=I 9=L 10=S
// 6 rows per letter, bit 5 = left column, bit 0 = right column
const uint8_t FONT[31][6] = {
    {0x1E,0x20,0x27,0x21,0x21,0x1E},   // G
    {0x0C,0x12,0x21,0x3F,0x21,0x21},   // A
    {0x21,0x33,0x2D,0x21,0x21,0x21},   // M
    {0x3E,0x20,0x3C,0x20,0x20,0x3E},   // E
    {0x1E,0x21,0x21,0x21,0x21,0x1E},   // O
    {0x21,0x21,0x12,0x12,0x0C,0x0C},   // V
    {0x3E,0x21,0x21,0x3E,0x22,0x21},   // R
    {0x3F,0x0C,0x0C,0x0C,0x0C,0x0C},   // T
    {0x1E,0x0C,0x0C,0x0C,0x0C,0x1E},   // I
    {0x20,0x20,0x20,0x20,0x20,0x3F},   // L
    {0x1F,0x20,0x1E,0x01,0x01,0x3E},   // S
    
    // 11='0' 12='1' 13='2' 14='3' 15='4' 16='5' 17='6' 18='7' 19='8' 20='9' 21=blank
    {0x1E,0x21,0x21,0x21,0x21,0x1E},   // 0
    {0x0C,0x1C,0x0C,0x0C,0x0C,0x3F},   // 1
    {0x1E,0x21,0x02,0x0C,0x10,0x3F},   // 2
    {0x3E,0x01,0x1E,0x01,0x01,0x3E},   // 3
    {0x12,0x22,0x22,0x3F,0x02,0x02},   // 4
    {0x3F,0x20,0x3E,0x01,0x21,0x1E},   // 5
    {0x1E,0x20,0x3E,0x21,0x21,0x1E},   // 6
    {0x3F,0x01,0x02,0x04,0x08,0x08},   // 7
    {0x1E,0x21,0x1E,0x21,0x21,0x1E},   // 8
    {0x1E,0x21,0x21,0x1F,0x01,0x1E},   // 9
    {0x00,0x00,0x00,0x00,0x00,0x00},    // blank

    {0x3C,0x22,0x21,0x21,0x22,0x3C},   // 22 D
    {0x21,0x21,0x21,0x2D,0x33,0x21},   // 23 W
    {0x21,0x31,0x29,0x25,0x23,0x21},   // 24 N
    {0x21,0x21,0x3F,0x21,0x21,0x21},   // 25 H
    {0x1E,0x21,0x20,0x20,0x21,0x1E},   // 26 C
    {0x3E,0x21,0x3E,0x21,0x21,0x3E},   // 27 B
    {0x21,0x21,0x21,0x21,0x21,0x1E},   // 28 U
    {0x22,0x24,0x38,0x24,0x22,0x21},   // 29 K
    {0x21,0x12,0x0C,0x0C,0x12,0x21}    // 30 X
};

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

void drawLetter(uint8_t* fb, uint8_t letter, uint8_t row, uint8_t col){
    for (int i = 0; i <= 5; i++){
        uint8_t byte = FONT[letter][i];
        for (int j = 0; j <= 5; j++){
            if ((byte >> (5 - j)) & 1){
                setPixel(fb, row + i, col + j);
            }
        }
    }
}

// letter index: 0=G 1=A 2=M 3=E 4=O 5=V 6=R 7=T 8=I 9=L 10=S
const uint8_t WORD_GAME[4] = {0, 1, 2, 3};
const uint8_t WORD_OVER[4] = {4, 5, 3, 6};
const uint8_t WORD_TILT[4] = {7, 8, 9, 7};
const uint8_t WORD_TRIS[4] = {7, 6, 8, 10};
const uint8_t WORD_GOOD[4] = {0, 4, 4, 22};     // G O O D
const uint8_t WORD_WIN[4]  = {23, 8, 24, 21};   // W I N _

void drawWord(uint8_t* fb, const uint8_t* word){
    for (uint8_t k = 0; k < 4; k++){
        drawLetter(fb, word[k], 1 + k*8, 1);
    }
}

const uint8_t MSG_LUCK[]  = {27,3,7,7,3,6,21, 9,28,26,29,21, 24,3,30,7,21, 7,8,2,3};  // BETTER LUCK NEXT TIME
const uint8_t MSG_LUCK_LEN = sizeof(MSG_LUCK);
const uint8_t MSG_NEWHI[] = {24,3,23,21, 25,8,0,25,21, 10,26,4,6,3};                    // NEW HIGH SCORE
const uint8_t MSG_NEWHI_LEN = sizeof(MSG_NEWHI);

void drawScroll(uint8_t* fb, const uint8_t* msg, uint8_t len, uint16_t p){
    for (uint8_t sr = 0; sr < 32; sr++){
        int16_t v = (int16_t)sr + p - 32;     
        if (v < 0) continue;

        uint8_t li = v / 8;                   
        uint8_t rr = v % 8;  

        if (li >= len || rr >= 6) continue;
        
        uint8_t byte = FONT[msg[li]][rr];
        for (uint8_t c = 0; c < 6; c++){
            if ((byte >> (5 - c)) & 1){
                setPixel(fb, sr, 1 + c);
            }
        }
    }
}

void scoreWord(uint16_t s, uint8_t* word){
    if (s > 9999) s = 9999;
    uint8_t d[4];
    d[0] = (s / 1000) % 10;
    d[1] = (s / 100) % 10;
    d[2] = (s / 10) % 10;
    d[3] = s % 10;
    uint8_t leading = 1;
    for (uint8_t k = 0; k < 4; k++){
        if (leading && d[k] == 0 && k < 3){
            word[k] = 21;             
        }
        else{
            leading = 0;
            word[k] = 11 + d[k];      
        }
    }
}

void loadHighScores(uint16_t* hi){
    if (EEPROM_Read(0) != 0x77){
        EEPROM_Update(0, 0x77);
        for (uint8_t i = 0; i < 3; i++){
            hi[i] = 0;
            EEPROM_Update(1 + 2*i, 0);
            EEPROM_Update(2 + 2*i, 0);
        }
    }
    else{
        for (uint8_t i = 0; i < 3; i++){
            hi[i] = EEPROM_Read(1 + 2*i) | ((uint16_t)EEPROM_Read(2 + 2*i) << 8);
        }
    }
}

void saveHighScores(uint16_t* hi){
    for (uint8_t i = 0; i < 3; i++){
        EEPROM_Update(1 + 2*i, hi[i] & 0xFF);
        EEPROM_Update(2 + 2*i, hi[i] >> 8);
    }
}

uint8_t insertScore(uint16_t* hi, uint16_t s){
    if (s > hi[0]){
        hi[2] = hi[1];
        hi[1] = hi[0];
        hi[0] = s;
        return 1;
    }
    else if (s > hi[1]){
        hi[2] = hi[1];
        hi[1] = s;
        return 2;
    }
    else if (s > hi[2]){
        hi[2] = s;
        return 3;
    }
    return 0;
}

uint8_t stackHeight(uint8_t* board){
    for (uint8_t r = 0; r < 32; r++){
        for (uint8_t c = 0; c < 8; c++){
            if (getPixel(board, r, c)) return 32 - r;
        }
    }
    return 0;
}

#endif