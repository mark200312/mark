#ifndef __CAN_H__
#define __CAN_H__

#include "HeaderFiles.h"

/****************************************** 宏定义 ******************************************/
// 回复CAN起始扩展帧ID，例如0x09000030；0x90(固定)，0x00(数据段序号)，0x00(仓控地址)回给0x30(主控固定地址)
#define	BOX_SEND_CAN_START_EXID				(0x90000030U)
// 接收CAN起始扩展帧ID，例如0x09000030；0x90(固定)，0x00(数据段序号)，0x30(主控固定地址)发送给0x00(仓控地址)
#define	BOX_RECEIVE_CAN_START_EXID			(0x90003000U)
// CAN扩展帧ID中数据段的掩码（假设数据段位于第16~23位）
#define CAN_EXID_SEGMENT_MASK             	(0xFF00FFFFU)

// CAN扩展帧ID中数据段序号字段的位置（第16位，从0开始计数）
#define CAN_EXID_SEGMENT_BIT_POS            (16)

// 设置CAN扩展帧ID中的数据段序号+1（将1左移16位）
#define CAN_EXID_ADD_1                  	(1U << CAN_EXID_SEGMENT_BIT_POS)

// 设置CAN扩展帧ID中的数据段序号为0（将0左移16位，实际值为0），回复仓状态
#define CAN_EXID_SEGMENT_0                  (0U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为1（将1左移16位），回复温度值、充电器类型、软件版本、硬件版本
#define CAN_EXID_SEGMENT_1                  (1U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为2（将2左移16位），回复充电器信息
#define CAN_EXID_SEGMENT_2                  (2U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为3（将3左移16位），回复电池ID信息
#define CAN_EXID_SEGMENT_3                  (3U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为4（将4左移16位），回复电池ID信息
#define CAN_EXID_SEGMENT_4                  (4U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为5（将5左移16位），回复电池ID信息
#define CAN_EXID_SEGMENT_5                  (5U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为6（将6左移16位），回复电池ID信息
#define CAN_EXID_SEGMENT_6                  (6U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为7（将7左移16位），回复电池电压、电流、SOC、温度
#define CAN_EXID_SEGMENT_7                  (7U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为8（将8左移16位），回复电池状态、串数、满电值
#define CAN_EXID_SEGMENT_8                  (8U << CAN_EXID_SEGMENT_BIT_POS)

// 设置CAN扩展帧ID中的数据段序号为51（将51左移16位），控制仓门
#define CAN_EXID_SEGMENT_51                 (51U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为52（将52左移16位），控制禁用仓
#define CAN_EXID_SEGMENT_52                 (52U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为53（将53左移16位），控制充电开关
#define CAN_EXID_SEGMENT_53                 (53U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为54（将54左移16位），控制加热器开关
#define CAN_EXID_SEGMENT_54                 (54U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为55（将55左移16位），控制显示满电的电量值
#define CAN_EXID_SEGMENT_55                 (55U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为56（将56左移16位），控制风扇开关
#define CAN_EXID_SEGMENT_56                 (56U << CAN_EXID_SEGMENT_BIT_POS)
// 设置CAN扩展帧ID中的数据段序号为57（将57左移16位），控制检测装置常开常闭
#define CAN_EXID_SEGMENT_57                 (57U << CAN_EXID_SEGMENT_BIT_POS)

// 设置CAN扩展帧ID中的数据段序号为58（将58左移16位），主控发送升级指令
#define CAN_EXID_SEGMENT_256                (255U << CAN_EXID_SEGMENT_BIT_POS)
     

/**************************************** 结构体定义 ****************************************/
typedef struct{
	
	uint32_t efid;
	uint8_t  data[8];
	
}CAN_DataType;

typedef struct {

    CAN_DataType buffer[DATA_LEN];
    uint8_t read;
    uint8_t write;
    
} CanRxBuffer;



/***************************************** 函数声明 *****************************************/
void CAN0_Init(void);
void CAN0_Error(void);
void CAN0_SendMaster_Data(uint32_t efid, void *buf, uint8_t len);
void CanRxPush(CanRxBuffer *cb, uint32_t efid, void *rxdata, uint8_t len);
void CanRxPop(CanRxBuffer *cb);









#endif







