#ifndef MAX7219_H
#define MAX7219_H

#include <avr/io.h>
#include <stdint.h>
#include <stdbool.h>
#include <util/delay.h>
#include <string.h>

// MAX7219 register addresses
#define REG_NOOP        0x00
#define REG_DIGIT0      0x01
#define REG_DIGIT1      0x02
#define REG_DIGIT2      0x03
#define REG_DIGIT3      0x04
#define REG_DIGIT4      0x05
#define REG_DIGIT5      0x06
#define REG_DIGIT6      0x07
#define REG_DIGIT7      0x08
#define REG_DECODE      0x09
#define REG_INTENSITY   0x0A
#define REG_SCANLIMIT   0x0B
#define REG_SHUTDOWN    0x0C
#define REG_DISPLAYTEST 0x0F

// SPI Pin Configurations (ATmega328P)
#define MAX_DDR         DDRB
#define MAX_PORT        PORTB
#define MAX_CS          PB2
#define MAX_MOSI        PB3
#define MAX_SCK         PB5

#define NUM_DEVICES     4

// Driver Functions
void SPI_Init(void){
    // Set MOSI, SCK, and CS as output
    MAX_DDR |= (1 << MAX_MOSI) | (1 << MAX_SCK) | (1 << MAX_CS);
    MAX_PORT |= (1 << MAX_CS); // Set CS high (inactive)

    // Enable SPI, Set as Master, and Set Clock Rate (fck/16)
    // SPCR = (1 << SPE) | (1 << MSTR) | (1 << SPR0);

    // Enable SPI, Set as Master, and Set Clock Rate (fck/2)
    SPCR |= 0b01010000;
    SPSR = (1 << SPI2X);
}

void sendByte(uint8_t data){
    SPDR = data; // Load data into the SPI data register
    while (!(SPSR & (1 << SPIF))); // Waiting for transmission to complete
}

void sendAll(uint8_t reg, uint8_t data) {
    MAX_PORT &= ~(1 << MAX_CS); // Set CS low (active)
    for (int i = 0; i < NUM_DEVICES; i++) {
        sendByte(reg);
        sendByte(data);
    }
    MAX_PORT |= (1 << MAX_CS); // Set CS high (latch)
}

void setRow(uint8_t row, const uint8_t* buffer) {
    if (row > 7) return; // Invalid row
    MAX_PORT &= ~(1 << MAX_CS); // Set CS low (active)
    for (int8_t i = NUM_DEVICES - 1; i >= 0; i--) {
        sendByte(row + 1); // MAX7219 rows are 1-indexed
        sendByte(buffer[i]);
    }
    MAX_PORT |= (1 << MAX_CS); // Set CS high (latch)
}

void setIntensity(uint8_t intensity) {
    if (intensity > 15) intensity = 15; // Intensity range is 0-15
    sendAll(REG_INTENSITY, intensity);
}

void clearDisplay(void) {
    uint8_t empty[NUM_DEVICES] = {0};
    for (uint8_t row = 0; row < 8; row++) {
        setRow(row, empty);
    }
}

void ledmatrix8x8_init(void) {
    SPI_Init();
    sendAll(REG_DISPLAYTEST, 0x00); // Normal Mode
    sendAll(REG_DECODE, 0x00); // No BCD decode
    sendAll(REG_SCANLIMIT, 0x07);  // All 8 rows
    sendAll(REG_INTENSITY, 0x0F);   // Max intensity
    sendAll(REG_SHUTDOWN, 0x01);    // Turn on display
    clearDisplay();                 // Clear the display
}

void updateDisplay(const uint8_t* frameBuffer) {
    for (uint8_t r = 0; r < 8; r++) {
        setRow(r, &frameBuffer[r * NUM_DEVICES]);
    }
}

void setPixel(uint8_t* fb, uint8_t row, uint8_t col){
    if (row > 31 || col > 7) return; 
    uint8_t module = 3 - (row / 8);
    uint8_t r = row % 8;
    uint8_t mask   = 1 << (7 - r); 
    uint8_t digit  = 7 - col;
    uint8_t index  = digit * NUM_DEVICES + module;

    fb[index] |= mask;
}

void clearPixel(uint8_t* fb, uint8_t row, uint8_t col){
    if (row > 31 || col > 7) return; 
    uint8_t module = 3 - (row / 8);
    uint8_t r = row % 8;
    uint8_t mask   = 1 << (7 - r); 
    uint8_t digit  = 7 - col;
    uint8_t index  = digit * NUM_DEVICES + module;

    fb[index] &= ~mask;
}

bool getPixel(uint8_t* fb, uint8_t row, uint8_t col){
    if (row > 31 || col > 7) return false; 
    uint8_t module = 3 - (row / 8);
    uint8_t r = row % 8;
    uint8_t mask   = 1 << (7 - r); 
    uint8_t digit  = 7 - col;
    uint8_t index  = digit * NUM_DEVICES + module;

    return (fb[index] & mask) != 0;
}

void clearScreen(uint8_t* fb){
    for (uint8_t i = 0; i < 8 * NUM_DEVICES; i++) fb[i] = 0;
}

void drawBorder(uint8_t* fb){
    for (int i = 0; i <= 31; i++){
        setPixel(fb, i, 0);
        setPixel(fb, i, 7);
    }
    for (int j = 0; j <= 7; j++){
        setPixel(fb, 0, j);
        setPixel(fb, 31, j);
    }
}

void drawRectangle(uint8_t* fb, uint8_t row, uint8_t col, uint8_t width, uint8_t height){
    for (int i = 0; i < width; i++){
        for (int j = 0; j < height; j++){
            setPixel(fb, row + i, col + j);
        }
    }
}

void movePixel(uint8_t* fb, uint8_t frow, uint8_t fcol, uint8_t trow, uint8_t tcol){
    if (getPixel(fb, frow, fcol)){
        setPixel(fb, trow, tcol);
        clearPixel(fb, frow, fcol);
    }
}

void dropDot(uint8_t* fb, uint8_t col){
    while(1){
        for (int i = 0; i <= 31; i++){
            setPixel(fb, i, col);
            updateDisplay(fb);
            _delay_ms(100);
            clearPixel(fb, i, col);
            updateDisplay(fb);
        }
    }
}

void scrollDown(uint8_t* fb){
    for (int i = 30; i >= 0; i--){
        for (int j = 0; j <= 7; j++){
            if (getPixel(fb, i, j)){
                setPixel(fb, i+1, j);
            }
            else {
                clearPixel(fb, i+1, j);
            }
        }
    }
    for (int j = 0; j <= 7; j++){
        clearPixel(fb, 0, j);
    }
}

void scrollUp(uint8_t* fb){
    for (int i = 1; i <= 31; i++){
        for (int j = 0; j <= 7; j++){
            if (getPixel(fb, i, j)){
                setPixel(fb, i-1, j);
            }
            else {
                clearPixel(fb, i-1, j);
            }
        }
    }
    for (int j = 0; j <= 7; j++){
        clearPixel(fb, 31, j);
    }
}

void scrollRight(uint8_t* fb){
    for (int i = 0; i <= 31; i++){
        for (int j = 6; j >= 0; j--){
            if (getPixel(fb, i, j)){
                setPixel(fb, i, j+1);
            }
            else {
                clearPixel(fb, i, j+1);
            }
        }
    }
    for (int i = 0; i <= 31; i++){
        clearPixel(fb, i, 0);
    }
}

void scrollLeft(uint8_t* fb){
    for (int i = 0; i <= 31; i++){
        for (int j = 1; j <= 7; j++){
            if (getPixel(fb, i, j)){
                setPixel(fb, i, j-1);
            }
            else {
                clearPixel(fb, i, j-1);
            }
        }
    }
    for (int i = 0; i <= 31; i++){
        clearPixel(fb, i, 7);
    }
}

void deleteRow(uint8_t* fb, uint8_t row){
    for (int i = 0; i <= 7; i++){
        clearPixel(fb, row, i);
    }
    for (int i = row - 1; i >= 0; i--){
        for (int j = 0; j <= 7; j++){
            if (getPixel(fb, i, j)){
                setPixel(fb, i+1, j);
            }
            else {
                clearPixel(fb, i+1, j);
            }
        }
    }
    for (int j = 0; j <= 7; j++){
        clearPixel(fb, 0, j);
    }
}

#endif