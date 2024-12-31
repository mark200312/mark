

#ifndef __LED_H
#define __LED_H

/************************* 头文件 *************************/

#include "HeaderFiles.h"

/************************* 宏定义 *************************/
#define  R_TEMP_MEAS_BAT  10000  //Value in Ohms of the resistor in the Battery temperature measurement circuit
#define  BETA_NTC_BAT   3950 //Beta parameter value of the Battery NTC for temperature approximation


#define    LED_OFF()   gpio_bit_reset(GPIOA, GPIO_PIN_0) 	 // 低电平   关灯 
#define    LED_ON()    gpio_bit_set(GPIOA, GPIO_PIN_0)      // 高电平   开灯 
#define     LED0_TOGGLE()   do{ gpio_togglepin(GPIOA, GPIO_PIN_0); }while(0) // 翻转IO口状态

#define    Relay_A_ON()    gpio_bit_set(GPIOB, GPIO_PIN_4)      // 高电平   打开充电器
#define    Relay_A_OFF()   gpio_bit_reset(GPIOB, GPIO_PIN_4)    // 低电平    关闭充电器

#define    Relay_B_ON()    gpio_bit_set(GPIOD, GPIO_PIN_2)      // 高电平   打开电源
#define    Relay_B_OFF()   gpio_bit_reset(GPIOD, GPIO_PIN_2)    // 低电平    关闭电源


#define    Heater_A_ON()    gpio_bit_set(GPIOB, GPIO_PIN_3)      // 高电平   打开加热
#define    Heater_A_OFF()   gpio_bit_reset(GPIOB, GPIO_PIN_3)    // 低电平    关闭加热

#define    Heater_B_ON()    gpio_bit_set(GPIOC, GPIO_PIN_12)      // 高电平   打开加热
#define    Heater_B_OFF()   gpio_bit_reset(GPIOC, GPIO_PIN_12)    // 低电平    关闭加热
 
/************************ 变量定义 ************************/

/************************ 函数定义 ************************/

void LED_Init(void);     // LED 初始化
void gpio_togglepin(uint32_t gpio_periph, uint32_t pin);  //翻转IO口状态
void DoorLock_Init(void) ; // 门锁初始化
void Relay_Init(void);   // 继电器初始化
void NTC_Init(void);     // NTC 传感器初始化
uint16_t Get_Adc(uint8_t ch) ; // 获取ADC值
uint16_t Get_Adc_Average(uint8_t ch,uint8_t times) ; // 获取ADC平均值
int32_t cellNtcTemp(uint16_t dataTempU);
int32_t Get_NTC_Temp(void);
				    
#endif


/****************************End*****************************/


