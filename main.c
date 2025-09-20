#include <stdint.h>
#include <stdbool.h>
#include "tm4c123gh6pm.h"

#define LED_RED    (1U << 1)   // PF1
#define LED_BLUE   (1U << 2)   // PF2
#define LED_GREEN  (1U << 3)   // PF3
#define SW2        (1U << 0)   // PF0
#define SW1        (1U << 4)   // PF4

void portf_init(void);
void systick_init(void);
void delay(uint32_t us);

int main(void)
{
    portf_init();
    systick_init();

    while(1)
    {

    }
}


void portf_init(void)
{
    SYSCTL_RCGC2_R |= 0x20;              // Enable clock to Port F
    GPIO_PORTF_LOCK_R = 0x4C4F434B;      // Unlock GPIOCR register
    GPIO_PORTF_CR_R   = 0x1F;            // Commit PF0-PF4
    GPIO_PORTF_DEN_R  = 0x1F;            // Digital enable PF0-4
    GPIO_PORTF_DIR_R  = (LED_RED | LED_BLUE | LED_GREEN); // PF1-3 outputs
    GPIO_PORTF_PUR_R  = (SW1 | SW2);     // Enable pull-ups for PF0 & PF4

    GPIO_PORTF_IS_R  &= ~(SW1 | SW2);    // Edge sensitive
    GPIO_PORTF_IBE_R &= ~(SW1 | SW2);    // Not both edges
    GPIO_PORTF_IEV_R &= ~(SW1 | SW2);    // Falling edge trigger
    GPIO_PORTF_ICR_R  =  (SW1 | SW2);    // Clear any prior interrupt
    GPIO_PORTF_IM_R  |=  (SW1 | SW2);    // Unmask interrupts for PF0 & PF4

    NVIC_EN0_R |= (1U << 30);
}

void systick_init(void)
{
    NVIC_ST_CTRL_R = 0;                  // Disable SysTick
    NVIC_ST_RELOAD_R = 16000 * 500 - 1;  // 0.5 sec at 16 MHz
    NVIC_ST_CURRENT_R = 0;               // Clear current
    NVIC_ST_CTRL_R = 0x07;               // Enable SysTick with INT & system clock
}


void SysTick_Handler(void)
{
    GPIO_PORTF_DATA_R ^= LED_BLUE;
}


void GPIOF_Handler(void)
{
    delay(200000);   // debounce

    if (GPIO_PORTF_RIS_R & SW1)   // SW1 pressed (PF4)
    {
        GPIO_PORTF_ICR_R = SW1;         // Clear flag
        GPIO_PORTF_DATA_R ^= LED_RED;   // Toggle Red LED
    }
    if (GPIO_PORTF_RIS_R & SW2)   // SW2 pressed (PF0)
    {
        GPIO_PORTF_ICR_R = SW2;         // Clear flag
        GPIO_PORTF_DATA_R ^= LED_GREEN; // Toggle Green LED
    }
}


void delay(uint32_t us)
{
    NVIC_ST_RELOAD_R = (16 * us) - 1;   // 1us tick at 16 MHz
    NVIC_ST_CURRENT_R = 0;
    NVIC_ST_CTRL_R |= (1 << 0) | (1 << 2);  // Enable SysTick (no INT)
    while ((NVIC_ST_CTRL_R & (1 << 16)) == 0);
    NVIC_ST_CTRL_R = 0;                 // Stop after delay
}
