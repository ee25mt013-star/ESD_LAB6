#include <stdint.h>
#include "tm4c123gh6pm.h"

// -------------------- LED and Switch bit masks --------------------
#define LED_RED     0x02  // PF1
#define LED_BLUE    0x04  // PF2
#define LED_GREEN   0x08  // PF3
#define LED_MASK    (LED_RED | LED_BLUE | LED_GREEN)

#define SW1_MASK    0x10  // PF4
#define SW2_MASK    0x01  // PF0
#define SW_MASK     (SW1_MASK | SW2_MASK)
#define NVIC_IPR7_R            (*((volatile uint32_t *)0xE000E41C))
#define NVIC_ISER0_R           (*((volatile uint32_t *)0xE000E100))
#define SYST_CVR               (*((volatile uint32_t *)0xE000E018))
#define SYST_RVR               (*((volatile uint32_t *)0xE000E014))
#define SYST_CSR               (*((volatile uint32_t *)0xE000E010))
// -------------------- Port Control masks --------------------
#define LED_MASK_PCTL 0x0000FFF0UL
#define SW_MASK_PCTL  0x000F000FUL

// ====================================================================
// Function Declarations
// ====================================================================
void portf_init(void);
void GPIOF_Handler(void);
void SysTickHandler(void);

// ====================================================================
// Port F Initialization
// ====================================================================
void portf_init(void) {
    volatile unsigned long delay;
    SYSCTL_RCGC2_R |= 0x00000020;  // Enable clock for Port F
    delay = SYSCTL_RCGC2_R;        // Dummy read to allow clock to stabilize

    // --- Unlock PF0 (needed for SW2) ---
    GPIO_PORTF_LOCK_R = 0x4C4F434B;
    GPIO_PORTF_CR_R = 0x01;
    GPIO_PORTF_LOCK_R = 0;

    // --- LED setup (PF1-3) ---
    GPIO_PORTF_AFSEL_R &= ~LED_MASK;
    GPIO_PORTF_PCTL_R  &= ~LED_MASK_PCTL;
    GPIO_PORTF_AMSEL_R &= ~LED_MASK;
    GPIO_PORTF_DIR_R   |= LED_MASK;
    GPIO_PORTF_DEN_R   |= LED_MASK;

    // --- Switch setup (PF0, PF4) ---
    GPIO_PORTF_AFSEL_R &= ~SW_MASK;
    GPIO_PORTF_PCTL_R  &= ~SW_MASK_PCTL;
    GPIO_PORTF_AMSEL_R &= ~SW_MASK;
    GPIO_PORTF_DIR_R   &= ~SW_MASK;
    GPIO_PORTF_PUR_R   |= SW_MASK;
    GPIO_PORTF_DEN_R   |= SW_MASK;

    // --- Interrupt setup for switches ---
    GPIO_PORTF_IM_R  &= ~SW_MASK;
    GPIO_PORTF_IS_R  &= ~SW_MASK;
    #if 1 // falling edge (button-press)
    GPIO_PORTF_IBE_R &= ~SW_MASK; // trigger is controlled by IEV
    GPIO_PORTF_IEV_R &= ~SW_MASK; // falling edge trigger
    #else
    GPIO_PORTF_IBE_R |= SW_MASK; // interrupt on both edges
    #endif
    GPIO_PORTF_ICR_R = SW_MASK;
    GPIO_PORTF_IM_R |= SW_MASK;

    // --- NVIC setup for Port F interrupt (IRQ 30) ---
    NVIC_IPR7_R = (NVIC_IPR7_R & 0xF0FFFFFF) | (3 << 21);
    NVIC_ISER0_R |= 1 << 30;
}

// ====================================================================
// GPIOF Interrupt Handler
// ====================================================================
void GPIOF_Handler(void) {
    if (GPIO_PORTF_MIS_R & SW1_MASK) {
        GPIO_PORTF_DATA_R ^= LED_BLUE;
        GPIO_PORTF_ICR_R = SW1_MASK;
    }
    if (GPIO_PORTF_MIS_R & SW2_MASK) {
        GPIO_PORTF_DATA_R ^= LED_RED;
        GPIO_PORTF_ICR_R = SW2_MASK;
    }
}

// ====================================================================
// SysTick Handler
// ====================================================================
void SysTickHandler(void) {
    GPIO_PORTF_DATA_R ^= LED_GREEN;
}

// ====================================================================
// Main Function
// ====================================================================
int main(void) {
    portf_init();

    // SysTick setup: toggle every ~0.5s with a 16 MHz clock
    SYST_CVR = 0;
    SYST_RVR = 16000 * 500;
    SYST_CSR = 7; // Enable SysTick, interrupt, and system clock

    // Enable global interrupts
    __asm("    CPSIE   I");

    while (1) {
        // Main loop is empty, all work is done by interrupts
    }
}
