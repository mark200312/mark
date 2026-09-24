#ifndef __BSP_H
#define __BSP_H

/************************* 头文件 *************************/

#include "HeaderFiles.h"

/************************* 宏定义 *************************/
#define  R_TEMP_MEAS_BAT  			10000		// Value in Ohms of the resistor in the Battery temperature measurement circuit
#define  BETA_NTC_BOX     			3950		// Beta parameter value of the BOX NTC for temperature approximation
#define  BETA_NTC_SM     			2731		// Beta parameter value of the simei NTC for temperature approximation

//IO口重定义
#define ADDR1_GPIO_PORT         	GPIOC
#define ADDR1_PIN               	GPIO_PIN_7
#define ADDR2_GPIO_PORT         	GPIOC
#define ADDR2_PIN               	GPIO_PIN_8
#define ADDR3_GPIO_PORT         	GPIOC
#define ADDR3_PIN               	GPIO_PIN_9
#define ADDR4_GPIO_PORT	            GPIOA
#define ADDR4_PIN                   GPIO_PIN_8

#define LED_GPIO_PORT               GPIOA
#define LED_PIN                     GPIO_PIN_0

#define DOOR_A_GPIO_PORT            GPIOA
#define DOOR_A_PIN                  GPIO_PIN_6
#define DOOR_B_GPIO_PORT            GPIOB
#define DOOR_B_PIN                  GPIO_PIN_0

#define EXIST_A_GPIO_PORT           GPIOC
#define EXIST_A_PIN                 GPIO_PIN_4
#define EXIST_B_GPIO_PORT           GPIOB
#define EXIST_B_PIN                 GPIO_PIN_2

#define BMSK_A_GPIO_PORT            GPIOC
#define BMSK_A_PIN                  GPIO_PIN_15
#define BMSK_B_GPIO_PORT            GPIOB
#define BMSK_B_PIN                  GPIO_PIN_15

#define BMSEN_A_GPIO_PORT           GPIOB
#define BMSEN_A_PIN                 GPIO_PIN_5
#define BMSEN_B_GPIO_PORT           GPIOA
#define BMSEN_B_PIN                 GPIO_PIN_12

#define RELAY_A_GPIO_PORT           GPIOB
#define RELAY_A_PIN                 GPIO_PIN_4
#define RELAY_B_GPIO_PORT           GPIOB
#define RELAY_B_PIN                 GPIO_PIN_3

#define HEATER_A_GPIO_PORT          GPIOD
#define HEATER_A_PIN                GPIO_PIN_2
#define HEATER_B_GPIO_PORT          GPIOC
#define HEATER_B_PIN                GPIO_PIN_12

#define RED_A_GPIO_PORT             GPIOA
#define RED_A_PIN                   GPIO_PIN_5
#define RED_B_GPIO_PORT             GPIOB
#define RED_B_PIN                   GPIO_PIN_11

#define GREEN_A_GPIO_PORT           GPIOA
#define GREEN_A_PIN                 GPIO_PIN_4
#define GREEN_B_GPIO_PORT           GPIOB
#define GREEN_B_PIN                 GPIO_PIN_10

#define SMOKE_A_GPIO_PORT           GPIOB
#define SMOKE_A_PIN                 GPIO_PIN_7
#define SMOKE_B_GPIO_PORT           GPIOB
#define SMOKE_B_PIN                 GPIO_PIN_14

#define LIGHT_A_GPIO_PORT           GPIOB
#define LIGHT_A_PIN                 GPIO_PIN_6
#define LIGHT_B_GPIO_PORT           GPIOB
#define LIGHT_B_PIN                 GPIO_PIN_12

#define FAN_A_GPIO_PORT             GPIOC
#define FAN_A_PIN                   GPIO_PIN_13
#define FAN_B_GPIO_PORT             GPIOB
#define FAN_B_PIN                   GPIO_PIN_13

#define RESV_A1_GPIO_PORT           GPIOC
#define RESV_A1_PIN                 GPIO_PIN_15
#define RESV_A2_GPIO_PORT           GPIOC
#define RESV_A2_PIN                 GPIO_PIN_3
#define RESV_B1_GPIO_PORT           GPIOB
#define RESV_B1_PIN                 GPIO_PIN_15
#define RESV_B2_GPIO_PORT           GPIOC
#define RESV_B2_PIN                 GPIO_PIN_6

#define NTC_A_GPIO_PORT             GPIOC
#define NTC_A_PIN                   GPIO_PIN_0
#define NTC_B_GPIO_PORT             GPIOC
#define NTC_B_PIN                   GPIO_PIN_5



//读取状态
#define DOOR_A_STATE()			  	!gpio_output_bit_get(DOOR_A_GPIO_PORT, DOOR_A_PIN)
#define DOOR_B_STATE()			  	!gpio_output_bit_get(DOOR_B_GPIO_PORT, DOOR_B_PIN)

#define DOOR_A_EXIST()			    gpio_input_bit_get(EXIST_A_GPIO_PORT, EXIST_A_PIN)
#define DOOR_B_EXIST()			    gpio_input_bit_get(EXIST_B_GPIO_PORT, EXIST_B_PIN)

#define BMS_A_EXIST()			    !gpio_input_bit_get(BMSK_A_GPIO_PORT, BMSK_A_PIN)
#define BMS_B_EXIST()              	!gpio_input_bit_get(BMSK_B_GPIO_PORT, BMSK_B_PIN)

#define RELAY_A_STATE()             gpio_output_bit_get(RELAY_A_GPIO_PORT, RELAY_A_PIN)
#define RELAY_B_STATE()             gpio_output_bit_get(RELAY_B_GPIO_PORT, RELAY_B_PIN)

#define HEATER_A_STATE()            gpio_output_bit_get(HEATER_A_GPIO_PORT, HEATER_A_PIN)
#define HEATER_B_STATE()            gpio_output_bit_get(HEATER_B_GPIO_PORT, HEATER_B_PIN)

#define RED_A()                     gpio_output_bit_get(RED_A_GPIO_PORT, RED_A_PIN)
#define GREEN_A()                   gpio_output_bit_get(GREEN_A_GPIO_PORT, GREEN_A_PIN)
#define RED_B()                     gpio_output_bit_get(RED_B_GPIO_PORT, RED_B_PIN)
#define GREEN_B()                   gpio_output_bit_get(GREEN_B_GPIO_PORT, GREEN_B_PIN)

#define SMOKE_A()                   !gpio_input_bit_get(SMOKE_A_GPIO_PORT, SMOKE_A_PIN)
#define LIGHT_A()                   gpio_output_bit_get(LIGHT_A_GPIO_PORT, LIGHT_A_PIN)
#define FAN_A()                     gpio_output_bit_get(FAN_A_GPIO_PORT, FAN_A_PIN)
#define RESV_A1()                   !gpio_input_bit_get(RESV_A1_GPIO_PORT, RESV_A1_PIN)
#define RESV_A2()                   !gpio_input_bit_get(RESV_A2_GPIO_PORT, RESV_A2_PIN)

#define SMOKE_B()                   !gpio_input_bit_get(SMOKE_B_GPIO_PORT, SMOKE_B_PIN)
#define LIGHT_B()                   gpio_output_bit_get(LIGHT_B_GPIO_PORT, LIGHT_B_PIN)
#define FAN_B()                     gpio_output_bit_get(FAN_B_GPIO_PORT, FAN_B_PIN)
#define RESV_B1()                   !gpio_input_bit_get(RESV_B1_GPIO_PORT, RESV_B1_PIN)
#define RESV_B2()                   !gpio_input_bit_get(RESV_B2_GPIO_PORT, RESV_B2_PIN)



//设置状态
#define LED_OFF()   			    gpio_bit_reset(LED_GPIO_PORT, LED_PIN)
#define LED_ON()    			    gpio_bit_set(LED_GPIO_PORT, LED_PIN)
#define LED0_TOGGLE()   		    do{ gpio_togglePIN(LED_GPIO_PORT, LED_PIN); }while(0)
#define DOOR_A_ON()                 gpio_bit_set(DOOR_A_GPIO_PORT, DOOR_A_PIN)
#define DOOR_A_OFF()                gpio_bit_reset(DOOR_A_GPIO_PORT, DOOR_A_PIN)

#define DOOR_B_ON()                 gpio_bit_set(DOOR_B_GPIO_PORT, DOOR_B_PIN)
#define DOOR_B_OFF()                gpio_bit_reset(DOOR_B_GPIO_PORT, DOOR_B_PIN)

#define RELAY_A_ON()                gpio_bit_set(RELAY_A_GPIO_PORT, RELAY_A_PIN)
#define RELAY_A_OFF()               0//gpio_bit_reset(RELAY_A_GPIO_PORT, RELAY_A_PIN)

#define RELAY_B_ON()                gpio_bit_set(RELAY_B_GPIO_PORT, RELAY_B_PIN)
#define RELAY_B_OFF()               0//gpio_bit_reset(RELAY_B_GPIO_PORT, RELAY_B_PIN)

#define HEATER_A_ON()               gpio_bit_set(HEATER_A_GPIO_PORT, HEATER_A_PIN)
#define HEATER_A_OFF()              gpio_bit_reset(HEATER_A_GPIO_PORT, HEATER_A_PIN)

#define HEATER_B_ON()               gpio_bit_set(HEATER_B_GPIO_PORT, HEATER_B_PIN)
#define HEATER_B_OFF()              gpio_bit_reset(HEATER_B_GPIO_PORT, HEATER_B_PIN)

#define RED_A_ON()                  gpio_bit_set(RED_A_GPIO_PORT, RED_A_PIN)
#define RED_A_OFF()                 gpio_bit_reset(RED_A_GPIO_PORT, RED_A_PIN)
#define RED_A_TOGGLE()              do{ gpio_togglePIN(RED_A_GPIO_PORT, RED_A_PIN); }while(0)
#define RED_A_GREEN()               gpio_bit_write(RED_A_GPIO_PORT, RED_A_PIN, !GREEN_A())

#define GREEN_A_ON()                gpio_bit_set(GREEN_A_GPIO_PORT, GREEN_A_PIN)
#define GREEN_A_OFF()               gpio_bit_reset(GREEN_A_GPIO_PORT, GREEN_A_PIN)
#define GREEN_A_TOGGLE()            do{ gpio_togglePIN(GREEN_A_GPIO_PORT, GREEN_A_PIN); }while(0)
#define GREEN_A_RED()               gpio_bit_write(GREEN_A_GPIO_PORT, GREEN_A_PIN, !RED_A())

#define RED_B_ON()                  gpio_bit_set(RED_B_GPIO_PORT, RED_B_PIN)
#define RED_B_OFF()                 gpio_bit_reset(RED_B_GPIO_PORT, RED_B_PIN)
#define RED_B_TOGGLE()              do{ gpio_togglePIN(RED_B_GPIO_PORT, RED_B_PIN); }while(0)
#define RED_B_GREEN()               gpio_bit_write(RED_B_GPIO_PORT, RED_B_PIN, !GREEN_B())

#define GREEN_B_ON()                gpio_bit_set(GREEN_B_GPIO_PORT, GREEN_B_PIN)
#define GREEN_B_OFF()               gpio_bit_reset(GREEN_B_GPIO_PORT, GREEN_B_PIN)
#define GREEN_B_TOGGLE()            do{ gpio_togglePIN(GREEN_B_GPIO_PORT, GREEN_B_PIN); }while(0)
#define GREEN_B_RED()               gpio_bit_write(GREEN_B_GPIO_PORT, GREEN_B_PIN, !RED_B())

#define FAN_A_ON()                  gpio_bit_set(FAN_A_GPIO_PORT, FAN_A_PIN)
#define FAN_A_OFF()                 gpio_bit_reset(FAN_A_GPIO_PORT, FAN_A_PIN)

#define FAN_B_ON()                  gpio_bit_set(FAN_B_GPIO_PORT, FAN_B_PIN)  
#define FAN_B_OFF()                 gpio_bit_reset(FAN_B_GPIO_PORT, FAN_B_PIN)

#define LIGHT_A_ON()                gpio_bit_set(LIGHT_A_GPIO_PORT, LIGHT_A_PIN)
#define LIGHT_A_OFF()               gpio_bit_reset(LIGHT_A_GPIO_PORT, LIGHT_A_PIN)

#define LIGHT_B_ON()                gpio_bit_set(LIGHT_B_GPIO_PORT, LIGHT_B_PIN)
#define LIGHT_B_OFF()               gpio_bit_reset(LIGHT_B_GPIO_PORT, LIGHT_B_PIN)



/************************ 变量定义 ************************/

/************************ 函数定义 ************************/
void Clock_Remap_Config(void);//设置主要时钟

void Addr_key_init(void);
uint8_t get_addr(void);

void LED_Init(void);
void gpio_togglePIN(uint32_t gpio_periph, uint32_t pin);
void DoorLock_Init(void) ;
void Relay_Init(void);
void Box_Init(void);

void NTC_Init(void);
int16_t cellNtcTemp(uint16_t dataTempU);
int16_t Get_NTC_Temp(uint16_t adcx);

uint8_t Door_State(int boxid);
FlagStatus Door_Exist(int boxid);
FlagStatus Bms_State(int boxid);
FlagStatus Relay_State(int boxid);
FlagStatus Heater_State(int boxid);
FlagStatus Smoke_State(int boxid);
FlagStatus Light_State(int boxid);
FlagStatus Fan_State(int boxid);

void Door_Open(int boxid);
void Door_Close(int boxid);
void Charge_Open(int boxid);
void Charge_Close(int boxid);
void Heater_Open(int boxid);
void Heater_Close(int boxid);
void RED_Open(int boxid);
void RED_Close(int boxid);
void GREEN_Open(int boxid);
void GREEN_Close(int boxid);
void RED_Toggle(int boxid); 
void GREEN_Toggle(int boxid);
void RED_to_GREEN(int boxid);
void GREEN_to_RED(int boxid);
void Fan_Open(int boxid);
void Fan_Close(int boxid);
void Light_Open(int boxid);
void Light_Close(int boxid); 

#endif


/****************************End*****************************/


