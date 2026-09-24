#ifndef __CHARGER_H
#define __CHARGER_H

#include "HeaderFiles.h"


/****************************************** 宏定义 ******************************************/
#define	CHARGE_ADDR							0x00				//充电器地址


/*振源充电器指令
 *电压*10
 *电流*100
 */
#define	ZY_CHECK_REGS						0X04
#define	ZY_CONTROL_REGS						0X10
#define	ZY_CHARGE_REGS						0XC8
#define	ZY_NOFF_REGS						0XCC

#define	ZY_INFO_LEN							0X0A
#define	ZY_CHECK_LEN						0X0C
/*宁泰充电器指令
 *电压*10
 *电流*10
 */
#define	NT_SOFT_TX_COMMAND					0X05
#define	NT_HARD_TX_COMMAND					0X0A

#define	NT_SOFT_RX_COMMAND					0X06
#define	NT_HARD_RX_COMMAND					0X0B

#define NT_TRUE_ON							0X00
#define FORCE_TURN_ON						0XFF
#define NT_TRUE_OFF							0X01


/*浩鑫充电器1拖1指令
 *电压*100
 *电流*100
 */
#define	HX1_CHARGE_REGS						0X04
#define	HX1_OFF_REGS						0X06
#define	HX1_SETOUT_REGS						0X0F

#define	HX1_CHARGE_LEN						0X06
#define	HX1_OFF_LEN							0X00
#define	HX1_SETOUT_LEN						0X03

/*浩鑫充电器1拖2指令
 *电压*10
 *电流*100
 */
#define	HX_INFO_REGS						0X4D
#define	HX2_CHARGE_REGS						0X50
#define	HX2_FIXED_REGS						0X70

#define	HX_INFO_LEN							0X10
#define	HX2_CHARGE_LEN						0X13
#define	HX2_FIXED_LEN						0X0A

#define CONVERTDEC(c)  						(c - '0')			
/*************************************** 枚举类型定义 ***************************************/

typedef enum{

    charger_error= 0,
	
    charger_NT   = 0XAA,	
    charger_ZY   = 0XAB,	
	charger_HX1	 = 0XAC,	
	charger_HX2	 = 0XAD,	
	charger_XX   = 0XAE,	
	
	
    charger_end  = 0XFF

}Charge_Modele;

/**************************************** 函数定义 ****************************************/
void ZYCharge_Handler(int boxid, uint8_t device_state);          
void NTCharge_Hardware_Handler(int boxid, uint8_t device_state);
void NTCharge_Software_Handler(int boxid, uint8_t device_state);
void HX1Charge_Handler(int boxid, uint8_t device_state);		
void HX2Charge_Handler(int boxid, uint8_t device_state);		

void Recheck_Charge_Model_OnSendCmd(int boxid);
void Data_Handler(int boxid);




#endif

