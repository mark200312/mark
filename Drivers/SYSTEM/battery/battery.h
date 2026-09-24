#ifndef __BATTERY_H
#define __BATTERY_H


#include "HeaderFiles.h"

/****************************************** 宏定义 ******************************************/
#define	TOWER_ADDR							0x01				//铁塔电池地址
#define	TOWER_28BT							0X1C
#define	TOWER_26BT							0X1A
#define	TOWER_ANALOG1_LEN					0x3A
#define	TOWER_ANALOG3_LEN					0x3C
#define	TOWER_STATE_LEN						0x07


#define	READ_SWITCH_STATE					0X01
#define	READ_REGISTER					    0X03
#define	WIRTE_Single_SWITCH					0X05
#define	WIRTE_Single_REGS					0X06
#define	WIRTE_Many_SWITCH					0X0F
#define	WIRTE_Many_REGS					    0X10


//电压-容量-串数-材质
#define BAT_48V								0X30
#define BAT_60V								0X3C
#define BAT_72V								0X48

#define SOC_20AH							0X14				
#define SOC_30AH							0X1E				
#define SOC_40AH							0X28				

#define BAT_NUM_14							0X0E	
#define BAT_NUM_20							0X14

#define BAT_TYPE_LSTL						0X00
#define BAT_TYPE_SYL						0X01
#define BAT_TYPE_TSL					    0X02
#define BAT_TYPE_MSL						0X03




/*
四美电池协议
*/
#define SM_FRAME_HEADER						0XDD
#define SM_ANALOG_REGS						0X03
#define SM_CELL_REGS						0X04
#define SM_TAIL_HEADER						0X77


/************************ 结构体定义 **********/
typedef enum{
	
	tower 			= 0,
	sm 				= 1,
	blind			= 3,
	
	
}Bms_TypeModel;

/********** 函数声明 **********/
void Search_BatInfo(int boxid, uint8_t mode);

#endif

