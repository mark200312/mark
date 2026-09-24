#ifndef __IMPLEMENT_H
#define __IMPLEMENT_H


#include "HeaderFiles.h"

/****************************************** 宏定义 ******************************************/
#define	VER_SOFE  							138                 // 软件版本
#define	VER_HARD					    	135				    // 硬件版本
#define	CLIENT_CODE					    	0x00				// 客户代码

#define BMS_BLIND							"BT0000000000000000000001"

#define GLOBAL_CMD           				0xFF				// 整柜执行（无地址，所有设备执行）
#define BOX_ADDRESS                   		get_addr()			// 仓控板地址
#define	BOX_NUM					    		2				    // 板子上仓数量


#define	MCFH						        0XAA
#define	WCFH    						    0XBB

#define	MCFT						        0XAF
#define	WCFT    						    0XAF

#define	MAST_BOX					    	0X00
#define	A_BOX					    		0X01
#define	B_BOX					    		0X02 

#define	REPLY_OK						    0X00
#define	REPLY_ERROR						    0X01

//////////////////////////////////////主控485指令//////////////////////////////////////
// 指令长度
#define RXCMD_LEN_1              			0x01
#define RXCMD_LEN_5              			0x05

#define POLL_COMMS                          0X01

// 门控制指令
#define CONTROL_DOOR                        0X02
#define DOOR_OPEN	                        0X01

// 禁用仓指令
#define DISABLE_BOX                         0X03
#define UNDISABLE                         	0X01
#define DISABLE                        		0X02

// 充电指令
#define CHARGE_SWITCH                       0X04
#define CHARGE_OPEN		                    0X00
#define CHARGE_CLOSE                        0X01

// 加热器命令
#define HEATER_SWITCH                       0X05
#define HEATER_OPEN                         0X01
#define HEATER_CLOSE                        0X02

// 换电阈值设置命令
#define THRESHOLD_CMD						0X06

// 风扇设置命令
#define FAN_CMD								0X07
#define FAN_TURNON							0X01
#define FAN_TURNOFF							0X02

// 配置仓控信息命令
#define BOX_CFG_CMD							0x30

// 仓控控制命令
#define BOX_CONTROL_CMD                     0XFF
#define REBOOT_FLAG							0X00
#define UPDATA_NO_CRC32_FLAG        		0X01
///////////////////////////////////////数据长度///////////////////////////////////////
#define CRC16_LEN							2
#define PREFIX_LEN							5
#define REPLY_1BYTE_LEN						1
#define REPLY_5BYTE_LEN						5
#define SEND_LEN							56
#define TAIL_LEN							0

// 超时计数
#define DEBOUNCE_DETECT 					35	
#define OPEN_DOOR_TIMEOUT 					400					
#define DOOR_OPERATE_PERIOD       			100 
#define HALF_DOOR_PERIOD          			(DOOR_OPERATE_PERIOD / 2) 

#define BMS_VOLTAGE_MAX						9100
#define CHARGE_VOLTAGE_MAX					1000
#define CHARGE_VOLTAGE_MIN					380


#define CELL_SERIES_MIN						20
#define CELL_SERIES_MAX						60
#define CELL_VOLTAGE_MAX					5000

// 范围判断
#define IS_AF(c)  			((c >= 'A') && (c <= 'Z'))
#define IS_af(c)  			((c >= 'a') && (c <= 'z'))
#define IS_09(c)  			((c >= '0') && (c <= '9'))
#define ISVALIDHEX(c)  		IS_AF(c) || IS_af(c) || IS_09(c)

#define DEV_CFG_PARAM_LEN                    50
/*************************************** 枚举类型定义 ***************************************/
typedef enum{

    /* 空数据*/
    data_null  			= 0, 

	/* 空闲状态*/
	sys_idle   			= 1,       

	/* 铁塔电池协议*/
	tower_id 	 		= 2,
	tower_28id			= 3,
	tower_26id			= 4,
	tower_analog 		= 5,
	tower_state  		= 6,
	
	/* 四美电池协议*/
	sm_analog 			= 7,
	sm_cell  			= 8,
	
	/* 宁泰软硬件版充电*/
    nt_soft 			= 125,
	nt_hard 			= 126,
	
	
	/* 振源充电*/
	zy_charger_info     = 127,
	zy_charger_on 		= 128,
	zy_charger_check 	= 129,
	zy_charger_control  = 130,
	
	/* 浩鑫充电*/
	hx_charger_info 	= 131,
	hx_charger1_on 		= 132,
	hx_charger1_check	= 133,
	hx_charger1_control	= 134,
	
	hx_charger2_on 		= 135,
	hx_charger2_check	= 136,
	hx_charger2_control	= 137,
	
	/* 关机查询*/
	charge_check	   	= 251,
	
	/* 开启充电*/
	charge_on	   		= 252,
	
	/* 关闭充电*/
	charge_off	   		= 253,
	
	/* 解禁仓*/
	disable_cloose 		= 254,
	/* 禁用仓*/
	disable_open 		= 255      

}System_TypeMode;  /* 系统模式*/




/**************************************** 结构体定义 ****************************************/

// 分仓数据
typedef struct{

	uint8_t addr;    		// 仓地址
    uint8_t rs485_addr;    	// 仓485地址
	uint32_t can_rx_addr;   // 仓CAN接收地址
	uint32_t can_tx_addr;   // 仓CAN发送地址
    uint8_t model;  	    // 仓模式
	uint8_t led_mode;       // LED模式
	

	uint16_t device[DEV_CFG_PARAM_LEN];	
	
	uint8_t charger_model; 
	uint8_t charge_rx_flag;	
	uint8_t charge_error_count;
    uint8_t charge_flag;
	uint8_t charge_mode;
	
	uint8_t charge_data[4];
    uint8_t nt_hard_data[4];
    
	uint16_t bms_check_time;
	uint8_t bms_check_en;
	uint8_t bms_protocol;
    uint8_t bms_exist;
	uint8_t lost_count;
	uint8_t close_count;
	
	uint8_t extend_len; 
    uint8_t send_data[200];		// 上报主控的数据帧
    uint8_t reply_data[20];		// 回复主控的短帧

    uint8_t rxbuff[DATA_LEN];
    volatile uint8_t rxcount;
    volatile uint8_t rxflag;
	
	uint32_t samp_temp;
	uint8_t samp_count;

    uint16_t time2_180s_count;

}Box_DataType;

// 上下行数据
typedef struct{

	uint8_t  addr;
    uint8_t  rs485_addr;
	uint32_t can_rx_addr;
	uint32_t can_tx_addr;
    
    uint16_t bms_voltage;
	uint16_t bms_current;
	
    uint32_t charge_voltage;
	uint32_t charge_current;
	
	uint8_t bms_model;
	
	/////////////////上下行RS485/////////////////
	uint8_t rs485_txflag;
	
	//////////////////上下行CAN//////////////////
	
	volatile uint8_t time1_flag;
	volatile uint8_t time2_flag;

	uint32_t adc_value[BOX_NUM+1];
	Box_DataType box[BOX_NUM+1];

}Master_DataType;

/************************ 全局变量 ***********/
extern Master_DataType ESINO;

/************************ 函数声明 **********/
void System_Init(void);
void init_data(void);
void Implement(void);


#endif
