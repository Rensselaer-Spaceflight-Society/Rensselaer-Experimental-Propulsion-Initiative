#ifndef HX711_H_
#define HX711_H_
#include "stm32wlxx_hal.h"
//####################################################################################################################

typedef struct
{
  GPIO_TypeDef  *clk_gpio;
  uint16_t  	clk_pin;
  GPIO_TypeDef  *dat_gpio;
  uint16_t      dat_pin;
  int32_t       offset;

}hx711_t;


//####################################################################################################################

void        hx711_init(hx711_t *hx711, GPIO_TypeDef *clk_gpio, uint16_t clk_pin, GPIO_TypeDef *dat_gpio, uint16_t dat_pin);
void        hx711_timer_init(TIM_HandleTypeDef *tim, uint32_t frequency_mhz);

void    	hx711_value(hx711_t *hx711[], uint8_t count, int32_t data[]);
uint8_t	  hx711_tare(hx711_t *hx711[], uint8_t count, uint16_t sample_num);
void		  hx711_get_offset(hx711_t *hx711[], uint8_t count, int32_t offsets[]);
uint8_t		hx711_ready(hx711_t *hx711[], uint8_t count);


//####################################################################################################################


#endif 
