#include <stdint.h>
#include <stm32f10x.h>
#include "spi.h"
#include "display.h"

volatile uint8_t digit = 0;

static const uint8_t digits_font[10][5] = {
    {0x3E, 0x51, 0x49, 0x45, 0x3E},
    {0x00, 0x42, 0x7F, 0x40, 0x00},
    {0x42, 0x61, 0x51, 0x49, 0x46},
    {0x21, 0x41, 0x45, 0x4B, 0x31},
    {0x18, 0x14, 0x12, 0x7F, 0x10},
    {0x27, 0x45, 0x45, 0x45, 0x39},
    {0x3C, 0x4A, 0x49, 0x49, 0x30},
    {0x01, 0x71, 0x09, 0x05, 0x03},
    {0x36, 0x49, 0x49, 0x49, 0x36},
    {0x06, 0x49, 0x49, 0x29, 0x1E} 
};

static void display_set_pos(uint8_t page, uint8_t col) {
    display_cmd(0xB0 | page);          
    display_cmd(0x10 | (col >> 4));    
    display_cmd(0x00 | (col & 0x0F)); 
}

void display_draw_digit(uint8_t num, uint8_t page, uint8_t col) {
    display_set_pos(page, col);
    for (int i = 0; i < 5; i++) {
        display_data(digits_font[num][i]);
    }
    display_data(0x00);
}

void TIM1_Init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;

    RCC->APB2RSTR |= RCC_APB2RSTR_TIM1RST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_TIM1RST;

    TIM1->PSC = 7199;
    TIM1->ARR = 9999;

    TIM1->DIER |= TIM_DIER_UIE;

    NVIC_ClearPendingIRQ(TIM1_UP_IRQn);
    NVIC_EnableIRQ(TIM1_UP_IRQn);

    TIM1->CR1 |= TIM_CR1_CEN;
}

void TIM1_UP_IRQHandler(void) {
    if (TIM1->SR & TIM_SR_UIF) {
        TIM1->SR &= ~TIM_SR_UIF;

        digit++;
        if (digit > 9) digit = 0;

        display_clear();
        display_draw_digit(digit, 3, 61);
    }
}

int __attribute((noreturn)) main(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | (1U << 4);

    GPIOC->CRH &= ~(GPIO_CRH_CNF13 | GPIO_CRH_MODE13);
    GPIOC->CRH |= GPIO_CRH_MODE13_0;

    SPI1_Init();
    display_init();
    display_clear();

    display_draw_digit(0, 3, 61);

    TIM1_Init();

    while (1) {
        __NOP();
    }
}