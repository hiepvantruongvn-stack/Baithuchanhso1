#include "stm32f10x.h"

/* =====================================================
   BH1750 COMMANDS & ADDRESS
   ===================================================== */
// M?c d?nh 0x23 (ADDR = GND/NC). N?u n?i ADDR = VCC -> s?a thành 0x5C
#define BH1750_ADDR          0x23 

#define POWER_ON             0x01
#define RESET_CMD            0x07
#define CONT_H_RES           0x10 // Continuously H-Resolution Mode

/* =====================================================
   PIN DEFINITION
   PB6 = SCL
   PB7 = SDA
   ===================================================== */
#define SCL_PIN              6
#define SDA_PIN              7

/* =====================================================
   WATCH VARIABLES
   ===================================================== */
volatile uint8_t  I2C_Status = 0;
volatile uint8_t  ACK_Address = 1;
volatile uint8_t  ACK_Command = 1;

volatile uint8_t  Data_High = 0;
volatile uint8_t  Data_Low,d = 0;

volatile uint16_t BH1750_Raw = 0;
volatile float    BH1750_Lux = 0.0f;

/* =====================================================
   DELAY FUNCTIONS (Can ch?nh cho F103 72MHz)
   ===================================================== */
void delay_us(uint32_t us)
{
    volatile uint32_t i;
    while (us--)
    {
        for (i = 0; i < 12; i++) // Vòng l?p gi? t?c d? I2C < 100kHz
        {
            __NOP();
        }
    }
}

void delay_ms(uint32_t ms)
{
    while (ms--)
    {
        delay_us(1000);
    }
}

/* =====================================================
   SDA / SCL CONTROL (GPIOB - Open-Drain)
   ===================================================== */
void SDA_LOW(void)
{
    GPIOB->BRR = (1 << SDA_PIN);
}

void SDA_HIGH(void)
{
    GPIOB->BSRR = (1 << SDA_PIN);
}

void SCL_LOW(void)
{
    GPIOB->BRR = (1 << SCL_PIN);
}

void SCL_HIGH(void)
{
    GPIOB->BSRR = (1 << SCL_PIN);
}

uint8_t SDA_READ(void)
{
    return (GPIOB->IDR & (1 << SDA_PIN)) ? 1 : 0;
}

/* =====================================================
   GPIO INIT (C?u hình PB6, PB7)
   ===================================================== */
void I2C_GPIO_Init(void)
{
    // 1. B?t Clock GPIOB
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;

    // 2. Clear c?u hình cu c?a PB6 và PB7 trong thanh ghi CRL
    // PB6: Shift 24 bits (4 bits * index 6)
    // PB7: Shift 28 bits (4 bits * index 7)
    GPIOB->CRL &= ~((0x0F << 24) | (0x0F << 28));

    // 3. Set Output Open-Drain 50MHz (CNF=01, MODE=11 -> 0x7)
    GPIOB->CRL |= ((0x07 << 24) | (0x07 << 28));

    // 4. M?c d?nh kéo HIGH bus I2C (Nh? bus)
    SDA_HIGH();
    SCL_HIGH();

    delay_us(20);
}

/* =====================================================
   I2C PROTOCOL BASICS
   ===================================================== */
void I2C_Start(void)
{
    SDA_HIGH();
    SCL_HIGH();
    delay_us(10);

    SDA_LOW();
    delay_us(10);

    SCL_LOW();
    delay_us(10);
}

void I2C_Stop(void)
{
    SDA_LOW();
    delay_us(10);

    SCL_HIGH();
    delay_us(10);

    SDA_HIGH();
    delay_us(10);
}

uint8_t I2C_WriteByte(uint8_t data)
{
    uint8_t i;
    uint8_t ack;

    for (i = 0; i < 8; i++)
    {
        if (data & 0x80)
        {
            SDA_HIGH();
        }
        else
        {
            SDA_LOW();
        }
        delay_us(5);

        SCL_HIGH();
        delay_us(10);

        SCL_LOW();
        delay_us(5);

        data <<= 1;
    }

    // Nh? chân SDA d? l?ng nghe ACK t? Slave
    SDA_HIGH();
    delay_us(5);

    SCL_HIGH();
    delay_us(10);

    // Ð?c ACK: 0 = ACK (Thành công), 1 = NACK (L?i)
    ack = SDA_READ();

    SCL_LOW();
    delay_us(10);

    return ack;
}

uint8_t I2C_ReadByte(uint8_t send_nack)
{
    uint8_t i;
    uint8_t data = 0;

    // Nh? SDA d? Slave ch? d?ng kéo line
    SDA_HIGH();

    for (i = 0; i < 8; i++)
    {
        data <<= 1;

        SCL_HIGH();
        delay_us(10);

        if (SDA_READ())
        {
            data |= 0x01;
        }

        SCL_LOW();
        delay_us(10);
    }

    // Ph?n h?i ACK (LOW) ho?c NACK (HIGH)
    if (send_nack)
    {
        SDA_HIGH(); // NACK
    }
    else
    {
        SDA_LOW();  // ACK
    }

    delay_us(5);

    SCL_HIGH();
    delay_us(10);

    SCL_LOW();
    delay_us(10);

    SDA_HIGH(); // Nh? l?i SDA

    return data;
}

/* =====================================================
   BH1750 FUNCTIONS
   ===================================================== */
uint8_t BH1750_WriteCommand(uint8_t command)
{
    uint8_t ack;

    I2C_Start();

    // Send Address + Write Bit (0x23 << 1 = 0x46)
    ack = I2C_WriteByte(BH1750_ADDR << 1);
    ACK_Address = ack;

    if (ack != 0)
    {
        I2C_Stop();
        return 0; // L?i NACK
    }

    // Send Command
    ack = I2C_WriteByte(command);
    ACK_Command = ack;

    if (ack != 0)
    {
        I2C_Stop();
        return 0; // L?i NACK
    }

    I2C_Stop();
    return 1; // Thành công
}

uint8_t BH1750_Init(void)
{
    // B?t ngu?n c?m bi?n
    if (!BH1750_WriteCommand(POWER_ON))
    {
        return 0;
    }
    delay_ms(10);

    // Reset registers
    if (!BH1750_WriteCommand(RESET_CMD))
    {
        return 0;
    }
    delay_ms(10);

    // B?t ch? d? do liên t?c High Resolution
    if (!BH1750_WriteCommand(CONT_H_RES))
    {
        return 0;
    }
    
    // BH1750 c?n ít nh?t 120ms - 180ms d? hoàn t?t chuy?n d?i
    delay_ms(180);

    return 1;
}

uint8_t BH1750_Read(void)
{
    I2C_Start();

    // Send Address + Read Bit ((0x23 << 1) | 1 = 0x47)
    if (I2C_WriteByte((BH1750_ADDR << 1) | 0x01) != 0)
    {
        I2C_Stop();
        return 0; // NACK t? c?m bi?n
    }

    // Ð?c Byte cao (G?i ACK = 0)
    Data_High = I2C_ReadByte(0);

    // Ð?c Byte th?p (G?i NACK = 1)
    Data_Low = I2C_ReadByte(1);

    I2C_Stop();

    // Ghép 16-bit
    BH1750_Raw = ((uint16_t)Data_High << 8) | Data_Low;

    // Tính Lux chu?n datasheet
    BH1750_Lux = (float)BH1750_Raw / 1.2f;

    return 1;
}

/* =====================================================
   MAIN FUNCTION
   ===================================================== */
int main(void)
{
    I2C_GPIO_Init();

    // Kh?i t?o c?m bi?n
    I2C_Status = BH1750_Init();

    while (1)
    {
        if (I2C_Status == 1)
        {
            if (!BH1750_Read())
            {
                // M?t k?t n?i I2C
                I2C_Status = 0; 
            }
        }
        else
        {
            // Th? kh?i t?o l?i n?u l?i k?t n?i
            I2C_Status = BH1750_Init();
        }

        delay_ms(1000);
    }
}