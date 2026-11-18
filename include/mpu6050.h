#ifndef MPU6050_H
#define MPU6050_H

#include <avr/io.h>
#include <stdint.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define MPU_ADDR             0x68   // 7-bit I2C address (AD0 = GND)

#define MPU_REG_SMPLRT_DIV   0x19
#define MPU_REG_CONFIG       0x1A
#define MPU_REG_GYRO_CONFIG  0x1B
#define MPU_REG_ACCEL_CONFIG 0x1C
#define MPU_REG_GYRO_XOUT_H  0x43
#define MPU_REG_PWR_MGMT_1   0x6B
#define MPU_REG_WHO_AM_I     0x75

// TWI status codes (from the ATmega328P datasheet)
#define TWI_ST_START         0x08
#define TWI_ST_REP_START     0x10
#define TWI_ST_MT_SLA_ACK    0x18   // address+write sent, ACKed
#define TWI_ST_MT_DATA_ACK   0x28   // data byte sent, ACKed
#define TWI_ST_MR_SLA_ACK    0x40   // address+read sent, ACKed

static void twi_init(void) {
    TWSR = 0x00;
    TWBR = 72;  // Set SCL frequency to 100 kHz with F_CPU = 16 MHz
    TWCR = (1 << TWEN);
}

static uint8_t twi_wait(void) {
    uint16_t t = 0;
    while (!(TWCR & (1 << TWINT))) {
        if (++t == 0xFFFF) return 0;
    }
    return 1;
}

static uint8_t twi_start(uint8_t expected) {
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    if (!twi_wait()) return 0;
    return (TWSR & 0xF8) == expected;
}

static void twi_stop(void) {
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
}

static uint8_t twi_write(uint8_t data, uint8_t expected) {
    TWDR = data;
    TWCR = (1 << TWINT) | (1 << TWEN);
    if (!twi_wait()) return 0;
    return (TWSR & 0xF8) == expected;
}

static uint8_t twi_read(uint8_t ack) {
    TWCR = (1 << TWINT) | (1 << TWEN) | (ack ? (1 << TWEA) : 0);
    twi_wait();
    return TWDR;
}

static uint8_t mpu_write_reg(uint8_t reg, uint8_t val) {
    uint8_t ok = twi_start(TWI_ST_START)
              && twi_write((MPU_ADDR << 1) | 0, TWI_ST_MT_SLA_ACK)
              && twi_write(reg, TWI_ST_MT_DATA_ACK)
              && twi_write(val, TWI_ST_MT_DATA_ACK);
    twi_stop();
    return ok;
}

static uint8_t mpu_read_regs(uint8_t reg, uint8_t *buf, uint8_t len) {
    uint8_t ok = twi_start(TWI_ST_START)
              && twi_write((MPU_ADDR << 1) | 0, TWI_ST_MT_SLA_ACK)
              && twi_write(reg, TWI_ST_MT_DATA_ACK)
              && twi_start(TWI_ST_REP_START)
              && twi_write((MPU_ADDR << 1) | 1, TWI_ST_MR_SLA_ACK);
    if (ok) {
        for (uint8_t i = 0; i < len; i++) {
            buf[i] = twi_read(i < (uint8_t)(len - 1));  // ACK all but the last
        }
    }
    twi_stop();
    return ok;
}

/*

PWR_MGMT_1 = 0x01: wakes the chip. Without this every reading is zero.
SMPLRT_DIV = 9: 100 Hz sample rate.
CONFIG = 3: 44 Hz low-pass filter.
GYRO_CONFIG = 0: ±250 °/s.

*/

static uint8_t mpu_begin(void) {
    uint8_t id = 0;
    twi_init();

    if (!mpu_read_regs(MPU_REG_WHO_AM_I, &id, 1)) return 0;
    if (id != 0x68) return 0;

    if (!mpu_write_reg(MPU_REG_PWR_MGMT_1, 0x01)) return 0;
    mpu_write_reg(MPU_REG_SMPLRT_DIV, 9);
    mpu_write_reg(MPU_REG_CONFIG, 0x03);
    mpu_write_reg(MPU_REG_GYRO_CONFIG, 0x00);
    mpu_write_reg(MPU_REG_ACCEL_CONFIG, 0x00);
    return 1;
}

static uint8_t mpu_read_gyro(int16_t *gx, int16_t *gy, int16_t *gz) {
    uint8_t b[6];
    if (!mpu_read_regs(MPU_REG_GYRO_XOUT_H, b, 6)) return 0;
    *gx = (int16_t)(((uint16_t)b[0] << 8) | b[1]);
    *gy = (int16_t)(((uint16_t)b[2] << 8) | b[3]);
    *gz = (int16_t)(((uint16_t)b[4] << 8) | b[5]);
    return 1;
}

static void fmt_deg(char *b, long t) {
    char s = '+';
    if (t < 0) { s = '-'; t = -t; }
    b[0] = s;
    b[1] = '0' + (t / 1000) % 10;
    b[2] = '0' + (t / 100) % 10;
    b[3] = '0' + (t / 10) % 10;
    b[4] = '.';
    b[5] = '0' + t % 10;
}

#endif