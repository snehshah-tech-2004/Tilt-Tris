#ifndef MPU6050_H
#define MPU6050_H

#include <avr/io.h>
#include <stdint.h>

#include <math.h>
#include <util/delay.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

// MPU-6050 (AD0 = GND)
#define MPU_SLA_W            0xD0   // 0x68 << 1, write
#define MPU_SLA_R            0xD1   // 0x68 << 1 | 1, read

// Registers
#define MPU_REG_ACCEL_CONFIG 0x1C
#define MPU_REG_ACCEL_XOUT_H 0x3B
#define MPU_REG_PWR_MGMT_1   0x6B
#define MPU_REG_WHO_AM_I     0x75

// TWI status codes
#define TWI_ST_START         0x08
#define TWI_ST_REP_START     0x10
#define TWI_ST_MT_SLA_ACK    0x18
#define TWI_ST_MT_DATA_ACK   0x28
#define TWI_ST_MR_SLA_ACK    0x40
#define TWI_ST_MR_DATA_ACK   0x50
#define TWI_ST_MR_DATA_NACK  0x58

static void i2c_init(void) {
    TWSR &= ~((1 << TWPS1) | (1 << TWPS0));   // prescaler = 1
    TWBR = ((F_CPU / 100000UL) - 16) / 2;     // 100 kHz -> 72
    TWCR = (1 << TWEN);                       // TWI enable
}

static uint8_t i2c_wait(void) {
    uint16_t t = 0;
    while (!(TWCR & (1 << TWINT))) {
        if (++t == 0xFFFF) return 0;          // timeout
    }
    return 1;                                 // OK
}

static uint8_t i2c_start(uint8_t expected) {
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);   // 1. command
    if (!i2c_wait()) return 0;                          // 2. wait
    return (TWSR & 0xF8) == expected;                   // 3. status check
}

static void i2c_stop(void) {
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
    while (TWCR & (1 << TWSTO));
}

static uint8_t i2c_write(uint8_t data, uint8_t expected) {
    TWDR = data;                                  // byte ahiya load
    TWCR = (1 << TWINT) | (1 << TWEN);             // table: STA=0 STO=0, TWINT=1, TWEN
    if (!i2c_wait()) return 0;
    return (TWSR & 0xF8) == expected;
}

static uint8_t mpu_write_reg(uint8_t reg, uint8_t val){
    uint8_t ok = 0;
    if (i2c_start(TWI_ST_START) && i2c_write(MPU_SLA_W, TWI_ST_MT_SLA_ACK) && i2c_write(reg, TWI_ST_MT_DATA_ACK) && i2c_write(val, TWI_ST_MT_DATA_ACK)){
        ok = 1;
    }
    i2c_stop();
    return ok;
}

static uint8_t i2c_read_ack(uint8_t* data){
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA);
    if (!i2c_wait()) return 0;
    *data = TWDR;
    return ((TWSR & 0xF8) == TWI_ST_MR_DATA_ACK);
}

static uint8_t i2c_read_nack(uint8_t* data){
    TWCR = (1 << TWINT) | (1 << TWEN);
    if (!i2c_wait()) return 0;
    *data = TWDR;
    return ((TWSR & 0xF8) == TWI_ST_MR_DATA_NACK);
}

static uint8_t mpu_init(void){
    i2c_init();
    if (!mpu_write_reg(MPU_REG_PWR_MGMT_1, 0b001)) return 0;
    if (!mpu_write_reg(MPU_REG_ACCEL_CONFIG, (0 << 4))) return 0;
    return 1;
}

static uint8_t mpu_read_accel(int16_t* ax, int16_t* ay, int16_t* az){
    uint8_t b[6];
    uint8_t ok = 0;

    if (i2c_start(TWI_ST_START) && i2c_write(MPU_SLA_W, TWI_ST_MT_SLA_ACK) && i2c_write(MPU_REG_ACCEL_XOUT_H, TWI_ST_MT_DATA_ACK) && i2c_start(TWI_ST_REP_START) && i2c_write(MPU_SLA_R, TWI_ST_MR_SLA_ACK) && i2c_read_ack(&b[0]) && i2c_read_ack(&b[1]) && i2c_read_ack(&b[2]) && i2c_read_ack(&b[3]) && i2c_read_ack(&b[4]) && i2c_read_nack(&b[5])){
        ok = 1;
    }
    i2c_stop();
    if (!ok) return 0;

    *ax = (int16_t) ((b[0]) << 8 | b[1]);
    *ay = (int16_t) ((b[2]) << 8 | b[3]);
    *az = (int16_t) ((b[4]) << 8 | b[5]);
    return 1;
}

static int16_t pitch_offset = 0;

static uint8_t mpu_read_pitch(int16_t *deg) {
    int16_t ax, ay, az;
    if (!mpu_read_accel(&ax, &ay, &az)) return 0;
    *deg = (int16_t)(atan2f((float)ay, (float)az) * 57.2958f);
    return 1;
}

static void mpu_calibrate(void) {
    int32_t sum = 0;
    int16_t d;
    uint8_t n = 0;
    for (uint8_t i = 0; i < 32; i++) {
        if (mpu_read_pitch(&d)) { sum += d; n++; }
        _delay_ms(10);
    }
    if (n) pitch_offset = (int16_t)(sum / n);
}

static int8_t tilt_zone(int16_t deg) {
    if (deg >  35) return  3;
    if (deg >  20) return  2;
    if (deg >   8) return  1;
    if (deg < -35) return -3;
    if (deg < -20) return -2;
    if (deg < -8) return -1;
    return 0;
}

static uint8_t zone_ticks(int8_t zone) {
    uint8_t z = (zone < 0) ? -zone : zone;
    if (z == 1) return 6;
    if (z == 2) return 3;
    if (z == 3) return 1;
    return 0;                                
}

static int8_t tilt_move(int8_t zone) {
    static uint8_t count = 0;        
    uint8_t need = zone_ticks(zone);

    if (need == 0) {                 
        count = 0;
        return 0;
    }

    count++;
    if (count >= need) {        
        count = 0;
        return (zone > 0) ? 1 : -1;  
    }
    return 0;                       
}

#endif