#include "hx711.h"

//#############################################################################################
typedef struct
{
	TIM_HandleTypeDef *tim;
	uint32_t counter_frequency_mhz;
}hx711Timer_t;

static hx711Timer_t hx711_timer;
//#############################################################################################
void hx711_delay_us(uint16_t time_us)
{
	uint32_t delay = time_us * hx711_timer.counter_frequency_mhz;
	__HAL_TIM_SET_COUNTER(hx711_timer.tim, 0);
	while (__HAL_TIM_GET_COUNTER(hx711_timer.tim) < delay){}
}
//#############################################################################################
void hx711_init(hx711_t *hx711, GPIO_TypeDef *clk_gpio, uint16_t clk_pin, GPIO_TypeDef *dat_gpio, uint16_t dat_pin)
{
  hx711->clk_gpio = clk_gpio;
  hx711 ->clk_pin = clk_pin;
  hx711->dat_gpio = dat_gpio;
  hx711->dat_pin = dat_pin;
  hx711 -> offset = 0;
  HAL_GPIO_WritePin(hx711->clk_gpio, hx711->clk_pin, GPIO_PIN_RESET);
}

void hx711_timer_init(TIM_HandleTypeDef *tim, uint32_t frequency_mhz){
	//Must be called before any hx711 readings
	hx711_timer.tim = tim;
	hx711_timer.counter_frequency_mhz = frequency_mhz;
	HAL_TIM_Base_Start(tim);
}
//#############################################################################################
void hx711_value(hx711_t *hx711[], uint8_t count, int32_t data[])
{
	//do nothing if hx711 array is empty
	if (count <= 0){
		return;
	}
	//Initialize all data entries to 0
	for(uint8_t j = 0; j < count; j++){
	    data[j] = 0;
	}
	//Read 24 bits from all hx711's
	for(int8_t i=0; i<24 ; i++){
		//Create clock pulse
		HAL_GPIO_WritePin(hx711[0]->clk_gpio, hx711[0]->clk_pin, GPIO_PIN_SET);
		hx711_delay_us(1);
		HAL_GPIO_WritePin(hx711[0]->clk_gpio, hx711[0]->clk_pin, GPIO_PIN_RESET);
		hx711_delay_us(1);

		//Read data
		for(uint8_t j=0; j<count; j++){
			data[j] = data[j] << 1;
			if(HAL_GPIO_ReadPin(hx711[j]->dat_gpio, hx711[j]->dat_pin) == GPIO_PIN_SET){
			  data[j] ++;
			}
		}
	}
	HAL_GPIO_WritePin(hx711[0]->clk_gpio, hx711[0]->clk_pin, GPIO_PIN_SET);
	hx711_delay_us(1);
	HAL_GPIO_WritePin(hx711[0]->clk_gpio, hx711[0]->clk_pin, GPIO_PIN_RESET);
	hx711_delay_us(1);

	for(uint8_t j=0; j<count; j++){
		//Sign extend two's compliment result
		if (data[j] & 0x800000){
		    data[j] |= 0xFF000000;
		}
	}
}

//#############################################################################################
//Returns 0 if initialization is successful and 1 if it times out
uint8_t hx711_tare(hx711_t *hx711[], uint8_t count, uint16_t sample_num){
	//do nothing and return 2 if hx711 array is empty
	if (count <= 0){
		return 2;
	}
	int64_t  ave[count];
	int32_t  data[count];
	for (uint8_t i = 0; i< count; i++){
	 ave[i] = 0;
	}
	for(uint16_t i=0 ; i<sample_num ; i++){
		__HAL_TIM_SET_COUNTER(hx711_timer.tim, 0);
		while(!hx711_ready(hx711, count)){
			if (__HAL_TIM_GET_COUNTER(hx711_timer.tim) > hx711_timer.counter_frequency_mhz * 100){
				return 1;
			}
		}
		hx711_value(hx711, count, data);
		for (uint8_t j = 0; j<count; j++){
			ave[j]+=data[j];
		}
	}
	for (uint8_t j = 0; j<count; j++){
	  hx711[j]->offset = (int32_t)(ave[j] / sample_num);
	}
	return 0;
}
//#############################################################################################
void hx711_get_offset(hx711_t *hx711[], uint8_t count, int32_t offsets[]){
	//do nothing if hx711 array is empty
	if (count <= 0){
		return;
	}
	for (uint8_t i = 0; i< count; i++){
		offsets[i] = hx711[i]->offset;
	}
}
//#############################################################################################
uint8_t hx711_ready(hx711_t *hx711[], uint8_t count){
	//Data pin is 0 if the sensor has data available
	uint8_t ready = 0;
	for (uint8_t i = 0; i< count; i++){
		ready |= (HAL_GPIO_ReadPin(hx711[i]->dat_gpio, hx711[i]->dat_pin) == GPIO_PIN_SET);
	}
	return !ready;
}
//#############################################################################################
