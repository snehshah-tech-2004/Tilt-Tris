#ifndef BUZZER_H
#define BUZZER_H

#include <avr/io.h>

// OCR2A values (prescaler 256): OCR = 31250 / freq - 1
#define REST 0
#define C4 118
#define D4 105
#define E4 94
#define F4 89
#define G4 79
#define A4 70
#define B4 62
#define C5 59
#define D5 52
#define E5 46
#define G5 39
#define B5 31
#define C6 29
#define D6 26
#define FS5 41
#define DS5 49
#define GS4 74
#define FS4 83  
#define F5 44
#define A5 35  

typedef struct {
    uint8_t ocr;     // pitch (REST = shaanti)
    uint8_t ticks;   // lambai, 1 tick = 50 ms
} Note;

const Note TITLE_TUNE[] = {
    {E5,2},{DS5,2},{E5,2},{DS5,2},{E5,2},{B4,2},{D5,2},{C5,2},{A4,6},{REST,2},
    {C4,2},{E4,2},{A4,2},{B4,6},{REST,2},
    {E4,2},{GS4,2},{B4,2},{C5,6},{REST,6}
};
const uint8_t TITLE_LEN = sizeof(TITLE_TUNE) / sizeof(Note);

const Note PLAY_TUNE[] = {
    {G5,8},{REST,4},{D5,4},{G5,8},{REST,4},{D5,4},
    {G5,4},{D5,4},{G5,4},{B5,4},{D6,8},
    {REST,8},{C6,8},{REST,4},{A5,4},{C6,8},{REST,4},{A5,4},
    {C6,4},{A5,4},{FS5,4},{A5,4},{D5,8},
    {REST,8},{G5,4},{REST,4},{G5,12},{B5,4},{A5,4},{G5,4},
    {A5,1},{REST,1},{A5,2},{G5,4},{FS5,12},{A5,4},{C6,4},{FS5,4},
    {A5,4},{G5,3},{REST,1},{G5,12},{B5,4},{A5,4},{G5,4},
    {A5,1},{REST,1},{A5,2},{G5,4},{FS5,12},{A5,4},{C6,4},{FS5,4},
    {G5,3},{REST,1},{G5,4},{FS5,4},{E5,2},{FS5,2},{G5,3},{REST,1},{G5,4},{B5,4},{G5,2},{A5,2},
    {B5,3},{REST,1},{B5,4},{D6,4},{B5,2},{C6,2},{D6,8},
    {REST,8},{D5,16},{E5,14},{D5,2},
    {C5,7},{REST,1},{C5,8},{B4,7},{REST,1},{B4,8},
    {A4,7},{REST,1},{A4,8},{G4,4},{FS4,4},{E4,4},{FS4,4},
    {G4,4},{REST,4},{A4,4},{REST,4},{B4,4}
};
const uint8_t PLAY_LEN = sizeof(PLAY_TUNE) / sizeof(Note);

const Note LEVEL_TUNE[] = { {C5,3},{E5,3},{G5,3},{E5,3},{G5,9} };
const uint8_t LEVEL_LEN = sizeof(LEVEL_TUNE) / sizeof(Note);

const Note OVER_TUNE[] = { {G4,6},{F4,6},{E4,6},{D4,6},{C4,18} };
const uint8_t OVER_LEN = sizeof(OVER_TUNE) / sizeof(Note);

const Note LINE_SFX[] = { {C5,2},{E5,2},{G5,2},{C6,4} };
const uint8_t LINE_LEN = sizeof(LINE_SFX) / sizeof(Note);

const Note BIG_SFX[] = { {C5,2},{E5,2},{G5,2},{C6,2},{G5,2},{C6,2},{E5,2},{C6,8} };
const uint8_t BIG_LEN = sizeof(BIG_SFX) / sizeof(Note);

void buzzerInit(void){
    DDRD |= (1 << PD3);
    TCCR2A = (1 << WGM21);
    TCCR2B = 0;                 
}

void buzzerOn(uint8_t ocr){
    OCR2A  = ocr;                                           // pitch
    TCCR2A = (1 << WGM21) | (1 << COM2B0);                  // CTC + OC2B toggle (COM2B0)
    TCCR2B = (1 << CS22) | (1 << CS21);                     // prescaler 256
}

void buzzerOff(void){
    TCCR2B = 0;                             // timer off
    TCCR2A = (1 << WGM21);                  // OC2B disconnect
    PORTD &= ~(1 << PD3);                   // pin low
}

#endif