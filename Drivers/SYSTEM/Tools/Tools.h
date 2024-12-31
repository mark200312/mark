

#ifndef __TOOLS_H
#define __TOOLS_H	

/************************* 头文件 *************************/

#include "HeaderFiles.h"

/************************ 宏定义 **********/


#define FLASH_PAGE_SIZE	        ((uint32_t)0x0800)   //页大小
#define GD32_FLASH_SIZE         0x40000              //GD32内部FLASH总大小 
#define GD32_FLASH_BASE         0x08000000 			     //GD32内部FLASH起始地址

#define FMC_READ(addrx) ( *(volatile uint16_t*)(uint32_t)(addrx) ) //FMC读操作

#define IAP_FLAGS_ADDR 0x0803F800 //IAP标志位地址


/************************ 变量定义 ************************/
#define ARRAY_LENGTH(arr) (sizeof(arr) / sizeof(arr[0]))//计算数组长度

/************************ 函数定义 ************************/
uint16_t crc_modbus_RTU(const uint8_t *data, uint16_t length);
void check_bits(unsigned char byte1, unsigned char byte2, bool bits[16]);
void TIM3_Int_Init(uint16_t arr,uint16_t psc);  
void FWDGT_Init(uint8_t prer,uint16_t rlr);//初始化FWDGT，并使能FWDGT
void FWDGT_Feed(void);                     //喂独立看门狗



uint16_t GDFLASH_ReadHalfWord(uint32_t faddr);		  	                       //FLASH读出半字  
void GDFLASH_Write_NoCheck(uint32_t waddr, uint16_t *pbuf, uint16_t length); //不检查的写入
void GDFLASH_Write(uint32_t waddr, uint16_t *pbuf, uint16_t length);		     //在FLASH指定位置,写入指定长度的数据(自动擦除)
void GDFLASH_Read(uint32_t raddr, uint16_t *pbuf, uint16_t length);   		   //从指定地址开始读出指定长度的数据



#endif


/****************************End*****************************/


