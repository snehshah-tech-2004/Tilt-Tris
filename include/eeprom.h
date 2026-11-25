#ifndef EEPROM_H
#define EEPROM_H

#include <avr/io.h>

void EEPROM_Write(unsigned int uiAddress, unsigned char ucData){
    while (EECR & (1 << EEPE));

    EEAR = uiAddress;
    EEDR = ucData;

    EECR |= (1 << EEMPE);
    EECR |= (1 << EEPE);
}

unsigned char EEPROM_Read(unsigned int uiAddress){
    while (EECR & (1 << EEPE));

    EEAR = uiAddress;

    EECR |= (1 << EERE);
    return EEDR;
}

void EEPROM_Update(unsigned int addr, unsigned char data){
    if (EEPROM_Read(addr) != data){
        EEPROM_Write(addr, data);
    }
}

#endif