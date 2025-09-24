
#include "hal.hpp"
#include <stdint.h>

#include "stm32l4xx_ll_gpio.h"



namespace hal::led {
#define LED_Pin LL_GPIO_PIN_5
#define LED_Port GPIOA

//the I/O is HIGH value, the LED is on
//the I/O is LOW, the LED is off
void initialize()
{

}
void on()
{
	  LL_GPIO_SetOutputPin(LED_Port, LED_Pin);
}
void off()
{
	  LL_GPIO_ResetOutputPin(LED_Port, LED_Pin);
}

void toggle()
{
	LL_GPIO_TogglePin(LED_Port, LED_Pin);
}


}//namespace hal::led












