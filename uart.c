#include "uart.h"
#include <stm32f10x.h>

static uint32_t get_pclk2(void)
{
    uint32_t cfgr = RCC->CFGR;
    uint32_t sw   = (cfgr >> 0) & 0x3;
    uint32_t sysclk;

    if (sw == 0x0) {
        sysclk = 8000000U;                              
    } else if (sw == 0x1) {
        sysclk = 8000000U;                              
    } else {
        uint32_t pll_src = (cfgr >> 16) & 0x1;
        uint32_t pll_mul = ((cfgr >> 18) & 0xF) + 2;
        uint32_t pll_in  = pll_src ? 8000000U : 4000000U;
        sysclk = pll_in * pll_mul;
    }

    uint32_t hpre = (cfgr >> 4)  & 0xF;
    uint32_t hdiv = (hpre & 0x8) ? (2U << (hpre & 0x7)) : 1U;

    uint32_t ppre2 = (cfgr >> 11) & 0x7;
    uint32_t div2  = (ppre2 & 0x4) ? (2U << (ppre2 & 0x3)) : 1U;

    return (sysclk / hdiv) / div2;
}

void UART_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;

    GPIOA->CRH &= ~(GPIO_CRH_MODE9 | GPIO_CRH_CNF9);
    GPIOA->CRH |= GPIO_CRH_MODE9_0 | GPIO_CRH_CNF9_1;

    GPIOA->CRH &= ~(GPIO_CRH_MODE10 | GPIO_CRH_CNF10);
    GPIOA->CRH |= GPIO_CRH_CNF10_1;
    GPIOA->ODR |= GPIO_ODR_ODR10;

    USART1->CR1 = 0;

    uint32_t pclk2 = get_pclk2();
    uint32_t div   = (pclk2 + 9600U / 2U) / 9600U;
    USART1->BRR = div & 0xFFFFU;

    USART1->CR1 &= ~USART_CR1_M;
    USART1->CR1 &= ~USART_CR1_PCE;
    USART1->CR2 &= ~USART_CR2_STOP;

    USART1->CR1 |= USART_CR1_TE | USART_CR1_RE;
    USART1->CR1 |= USART_CR1_UE;
}

void UART_Write(uint8_t data)
{
    while ((USART1->SR & USART_SR_TXE) == 0);
    USART1->DR = data;
}

uint8_t UART_Read(void)
{
    while ((USART1->SR & USART_SR_RXNE) == 0) {
        if (USART1->SR & USART_SR_ORE)
            (void)USART1->DR;
    }
    return (uint8_t)USART1->DR;
}