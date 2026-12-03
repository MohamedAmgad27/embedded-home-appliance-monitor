/* adc_temp.c */
#include "adc_temp.h"
#include "tm4c123gh6pm.h"

void ADC_Temp_Init(void) {
    SYSCTL_RCGCGPIO_R |= 0x10U;                  /* Enable Port E clock (bit 4) */
    SYSCTL_RCGCADC_R  |= 0x01U;                  /* Enable ADC0 clock (bit 0) */
    while ((SYSCTL_PRGPIO_R & 0x10U) == 0);
    while ((SYSCTL_PRADC_R  & 0x01U) == 0);

    /* Configure PE3 as analog input AIN0 */
    GPIO_PORTE_AFSEL_R |=  0x08U;
    GPIO_PORTE_DEN_R   &= ~0x08U;
    GPIO_PORTE_AMSEL_R |=  0x08U;

    /* Configure ADC0 Sample Sequencer 3 (single sample, processor trigger) */
    ADC0_ACTSS_R  &= ~0x08U;                     /* Disable SS3 during config */
    ADC0_EMUX_R   &= ~0xF000U;                   /* Software trigger (EM3 = 0) */
    ADC0_SSMUX3_R  = 0x0U;                       /* Channel 0 (AIN0 / PE3) */
    ADC0_SSCTL3_R  = 0x06U;                      /* END0 | IE0 */
    ADC0_SAC_R     = 0x04U;                      /* 16x hardware oversampling */
    ADC0_ACTSS_R  |= 0x08U;                      /* Enable SS3 */
}

uint16_t ADC_Temp_ReadRaw(void) {
    ADC0_PSSI_R |= 0x08U;                        /* Start SS3 conversion */
    while ((ADC0_RIS_R & 0x08U) == 0);           /* Wait for completion */
    uint16_t raw = (uint16_t)(ADC0_SSFIFO3_R & 0x0FFFU);
    ADC0_ISC_R = 0x08U;                          /* Clear INR3 flag */
    return raw;
}

float ADC_Temp_ReadCelsius(void) {
    uint16_t raw = ADC_Temp_ReadRaw();
    /* 12-bit ADC (0..4095), 3.3V Vref, LM35 = 10 mV/C -> (raw * 330.0) / 4095.0 */
    return ((float)raw * 330.0f) / 4095.0f;
}