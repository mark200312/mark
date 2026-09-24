

#ifndef __TOOLS_H
#define __TOOLS_H	

/************************* 头文件 *************************/

#include "HeaderFiles.h"

/************************ 宏定义 **********/
//写flash
#define FLASH_PAGE_SIZE	        ((uint32_t)0x0800)   						//页大小
#define GD32_FLASH_SIZE         0x40000              						//GD32内部FLASH总大小 
#define GD32_FLASH_BASE         0x8000000 			     					//GD32内部FLASH起始地址

#define FMC_READ(addrx) 		( *(volatile uint16_t*)(uint32_t)(addrx) ) 	//FMC读操作

//双APP分区
#define IAP_FLAGS_ADDR  		0x803F800 //IAP标志位地址(一页2K，且其值要大于本代码所占用FLASH的大小 + 0X08000000) 
#define DATA_START_ADDR  		0x803F000//数据区起始地址(一页2K，且其值要大于本代码所占用FLASH的大小 + 0X08000000) 


#define	ADC_SAMPLE_NUM		 	            20


#define CHARGER_DATA_START_POS		        17 
#define CHARGER_DATA_END_POS		        22

#define BMS_PRESENT							3
#define BMS_DISCONNECT_MAX_ATTEMPTS  	    6
#define BMS_DATA_START_POS		            23
#define BMS_VOLTAGE_POS		            	49
#define BMS_STATE_POS		            	57
#define BMS_DATA_END_POS		            60

//TIM
#define RS485_TX_TIMEOUT  					80

#define SEND_CHECK_COMMAND_INTERVAL	    	10
#define SEND_CHECK_COMMAND_MAXTIME	    	40
#define CHECK_MASTER_CHARGING_INTERVAL		53
#define LIGHT_ON_TIME  						600
#define CHECK_BMS_TB_DIS  					4000
#define CHECK_BMS_TB_EN  					4400


#define TEMP_MEASURE_ENABLE					1500
/************************ 变量定义 ************************/
//CRC功能函数枚举类型
typedef enum{

    crc_error   	= 0,
    crc_true    	= 1,
    crc_clear   	= 2,
    check_crc16 	= 3,    
    get_crc16   	= 4,
    check_bcc_xor  	= 5,
    get_bcc_xor   	= 6,
	check_sm		= 7,
	
	
    crc_end     	= 20

}Crc_TypeMode;

#define ARRAY_LENGTH(arr) (sizeof(arr) / sizeof(arr[0]))

/************************ 函数定义 ************************/
/************************ 函数定义 ************************/
uint16_t crc_modbus_RTU(const void *data, uint16_t length);
uint8_t Crc_Function(uint8_t mode, void *buf, uint8_t len); 

void TIM1_Int_Init(uint16_t arr, uint16_t psc);
void TIM2_Int_Init(uint16_t arr, uint16_t psc);
void TIM3_Int_Init(uint16_t arr,uint16_t psc);  
void FWDGT_Init(uint8_t prer,uint16_t rlr);
void FWDGT_Feed(void);
void TIM1_1ms_Handler(void);
void TIM2_300ms_Handler(void);
char check_array_non_empty(uint8_t *arr, int start, int end);

uint16_t GDFLASH_ReadHalfWord(uint32_t faddr);
void GDFLASH_Write_NoCheck(uint32_t waddr, uint16_t *pbuf, uint16_t length);
void GDFLASH_Write(uint32_t waddr, uint16_t *pbuf, uint16_t length);
void GDFLASH_Read(uint32_t raddr, uint16_t *pbuf, uint16_t length);
void fmc_program_specific(uint32_t crc);
void fmc_device_data(void);												// 写数据				
				

#endif


/****************************End*****************************/


