/* adc_temp.h */
#ifndef ADC_TEMP_H
#define ADC_TEMP_H

#include <stdint.h>

void ADC_Temp_Init(void);
uint16_t ADC_Temp_ReadRaw(void);
float ADC_Temp_ReadCelsius(void);

#endif