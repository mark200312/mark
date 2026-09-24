#ifndef __USART_H
#define __USART_H

#include "sys.h"
//////////////////////////////////////////////////////////////////////////////////	 
//串口0初始化
////////////////////////////////////////////////////////////////////////////////// 
#define RX_DATA_LEN					7	    	

#define DELAY_485_SEND				10			
/**************************************** 结构体定义 ****************************************/
typedef struct {

    char buffer[DATA_LEN];
    uint8_t read;
    uint8_t write;
    
} CircularBuffer;
/************************ 函数声明 **********/
void Serial_Receive_Handle(void);

void Box_Receive_Handle(int boxid);

void clear_rxbufferMaster(void);
void clear_tempbuffer(void);
void Clear_Rxbuffer_Box(int boxid);
void clear_rxCircularMaster(void);

int RS485_Sendbox_0_Data(const void *buf, const uint8_t len);
int RS485_Sendbox_1_Data(const void *buf, const uint8_t len);    


void usart_0_2_init(uint32_t bound);
void usart_1_init(uint32_t bound); 
int Send_Box_Data(int boxid, const void *buf, uint8_t len);
void Reply_MasterData(void);




  




#endif


