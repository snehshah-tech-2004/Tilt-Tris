#ifndef TIMER_H
#define TIMER_H

#include <avr/interrupt.h>
#include <avr/io.h>

volatile unsigned char TimerFlag = 0;  // TimerISR() sets 1, main clears 0

unsigned long _avr_timer_M = 1;        // period in ms
unsigned long _avr_timer_cntcurr = 0;  // ms countdown

void TimerISR(void);                   // user defines this

void TimerSet(unsigned long M) {
    _avr_timer_M = M;
    _avr_timer_cntcurr = M;
}

void TimerOn() {
    TCCR1A = 0x00;
    TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10);  // CTC, prescaler /64
    OCR1A  = 249;                  // 16 MHz / 64 = 250,000 Hz -> 250 counts = 1 ms
    TIMSK1 = (1 << OCIE1A);        // compare match A interrupt enable
    TCNT1  = 0;
    _avr_timer_cntcurr = _avr_timer_M;
    sei();                         // global interrupt enable
}

void TimerOff() {
    TCCR1B = 0x00;                 // no clock source = timer stopped
}

ISR(TIMER1_COMPA_vect) {
    _avr_timer_cntcurr--;
    if (_avr_timer_cntcurr == 0) {
        TimerISR();
        _avr_timer_cntcurr = _avr_timer_M;
    }
}

#endif