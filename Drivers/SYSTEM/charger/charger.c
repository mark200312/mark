#include "charger.h"


/************************ 函数声明 **********/
//振源充电器
void ZYCharge_Handler(int boxid, uint8_t device_state)
{
	const char info_cmd[8] = {0x00, 0x04, 0x01, 0xF4, 0x00, 0x05, 0x71, 0xD6};
	const char check_cmd[8] = {0x00, 0x04, 0x01, 0x90, 0x00, 0x06, 0x70, 0x08}; 
	const char control_cmd[11] = {0x00, 0x10, 0x00, 0xCC, 0x00, 0x01, 0x02, 0x00, 0x01, 0x00, 0x00};
	const char charge_cmd[17] = {0x00, 0x10, 0x00, 0xC8, 0x00, 0x04, 0X08, 0x02, 0x48, 0x00, 0x00, 0x00, 0x00, 0x00, 0x64};
	
	char data_packet[17] = {0};
	
	switch (device_state)
	{
		case zy_charger_info:
			Send_Box_Data(boxid, info_cmd, 8);
			break;
		
		case zy_charger_check:
			Send_Box_Data(boxid, check_cmd, 8);
			break;
		
		case zy_charger_control:
			memcpy(data_packet, charge_cmd, 15);
			data_packet[7] = ESINO.box[boxid].charge_data[0];
			data_packet[8] = ESINO.box[boxid].charge_data[1];
			ESINO.charge_current = ESINO.box[boxid].charge_data[3]*10;
			data_packet[13] = (ESINO.charge_current>>8)&0xFF;
			data_packet[14] = (ESINO.charge_current&0xFF);
			Crc_Function(get_crc16, data_packet, 15);
			Send_Box_Data(boxid, data_packet, 17);
			break;
		
		case zy_charger_on:
			memcpy(data_packet, control_cmd, 8);
			data_packet[8] = 0x01;
			Crc_Function(get_crc16, data_packet, 9);
			Send_Box_Data(boxid, data_packet, 11);
			break;
		
		case charge_off:
			memcpy(data_packet, control_cmd, 8);
			data_packet[8] = 0x00;
			Crc_Function(get_crc16, data_packet, 9);
			Send_Box_Data(boxid, data_packet, 11);
			break;
	}
}

//宁泰软件版充电器充关电处理
void NTCharge_Software_Handler(int boxid, uint8_t device_state)
{
	static uint8_t i = 0;
	char data_packet[8] = {0};

	data_packet[0] = CHARGE_ADDR;
	data_packet[1] = NT_SOFT_TX_COMMAND;
	data_packet[6] = device_state;

	data_packet[2] = ESINO.box[boxid].charge_data[0];
	data_packet[3] = ESINO.box[boxid].charge_data[1];
	data_packet[4] = ESINO.box[boxid].charge_data[2];
	data_packet[5] = ESINO.box[boxid].charge_data[3];
	

	i = !i;
	if ((ESINO.box[boxid].charger_model == charger_HX1) && (i == 1)){
		ESINO.box[boxid].model = zy_charger_check;
		return;
	}if ((data_packet[6] == NT_TRUE_ON) && 
		(((ESINO.box[boxid].send_data[51]<<8) | ESINO.box[boxid].send_data[52]) == 0x00) ){
		data_packet[6] = FORCE_TURN_ON;
	}
	
	Crc_Function(get_bcc_xor, data_packet, 8);
	Send_Box_Data(boxid, data_packet, 8);
}
	

//宁泰硬件版充电器充关电处理
void NTCharge_Hardware_Handler(int boxid, uint8_t device_state)
{
	static uint8_t i = 0;
	char data_packet[8] = {0};

	data_packet[0] = CHARGE_ADDR;
	data_packet[1] = NT_HARD_TX_COMMAND;
	data_packet[2] = device_state;
	
	i = !i;
	if ((ESINO.box[boxid].charger_model == charger_HX1) && (i == 1)){
		ESINO.box[boxid].model = zy_charger_check;
		return;
	}else if ((data_packet[6] == NT_TRUE_ON)
		&& (((ESINO.box[boxid].send_data[51]<<8) | ESINO.box[boxid].send_data[52]) == 0x00) 
		&& (((ESINO.box[boxid].send_data[18]<<8) | ESINO.box[boxid].send_data[19]) == 0x00)){
		data_packet[6] = FORCE_TURN_ON;
	}
		
	// 电池信息
	data_packet[3] = ESINO.box[boxid].nt_hard_data[0];
	data_packet[4] = ESINO.box[boxid].nt_hard_data[1];
	data_packet[5] = ESINO.box[boxid].nt_hard_data[2];
	data_packet[6] = ESINO.box[boxid].nt_hard_data[3];
	Crc_Function(get_bcc_xor, data_packet, 8);
	Send_Box_Data(boxid, data_packet, 8);
}

//浩鑫单通道充电器
void HX1Charge_Handler(int boxid, uint8_t device_state)
{
	const char check_cmd[8] = {0x00, 0x04, 0x00, 0x01, 0x00, 0x03, 0xE0, 0x1A}; 
	const char control_cmd[8] = {0x00, 0x06, 0x00, 0x00, 0x00, 0x00, 0x88, 0x1B};
	const char charge_cmd[14] = {0x00, 0x0F, 0x00, 0x00, 0x00, 0x03, 0x00, 0xFF, 0x1B, 0x58, 0x00, 0x64, 0xF5, 0xDE};
	
	char data_packet[15] = {0};
	

	switch (device_state)
	{
		case hx_charger1_check:
			memcpy(data_packet, check_cmd, 8);
			break;
		
		case hx_charger1_on:
			memcpy(data_packet, charge_cmd, 14);
			ESINO.charge_voltage = ((ESINO.box[boxid].charge_data[0]<<8) | ESINO.box[boxid].charge_data[1])*10;
			data_packet[8] = (ESINO.charge_voltage>>8)&0xFF;
			data_packet[9] = (ESINO.charge_voltage&0xFF);
			ESINO.charge_current = ESINO.box[boxid].charge_data[3]*10;
			data_packet[10] = (ESINO.charge_current>>8)&0xFF;
			data_packet[11] = (ESINO.charge_current&0xFF);
			Crc_Function(get_crc16, data_packet, 12);
			break;
		
		case charge_off:
			memcpy(data_packet, control_cmd, 8);
			break;
	}
	Send_Box_Data(boxid, data_packet, 14);
}


//浩鑫双通道充电器
void HX2Charge_Handler(int boxid, uint8_t device_state)
{
	const char info_cmd[8] = {0x00, 0x4D, 0x03, 0x20, 0x00, 0x08, 0x2C, 0x5D};
	const char check_cmd[8] = {0x00, 0x50, 0x01, 0xE0, 0x00, 0x0A, 0x40, 0x1A};
	const char control_cmd[14] = {0x00, 0x0F, 0x70, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x38, 0x5D};
	
	char data_packet[15] = {0};
	

	switch (device_state)
	{
		case hx_charger_info:
			memcpy(data_packet, info_cmd, 8);
			break;
		
		case hx_charger2_check:
			memcpy(data_packet, check_cmd, 8);
			data_packet[3] += boxid-1;
			Crc_Function(get_crc16, data_packet, 6);
		
			break;
		
		case hx_charger2_on:
			memcpy(data_packet, control_cmd, 14);
			data_packet[4] = 0xA5;
			data_packet[5] = boxid;
			data_packet[6] = ESINO.box[boxid].charge_data[0];
			data_packet[7] = ESINO.box[boxid].charge_data[1];
			ESINO.charge_current = ESINO.box[boxid].charge_data[3]*10;
			data_packet[10] = (ESINO.charge_current>>8)&0xFF;
			data_packet[11] = (ESINO.charge_current&0xFF);
			Crc_Function(get_crc16, data_packet, 12);
			break;
		
		case charge_off:
			memcpy(data_packet, control_cmd, 14);
			data_packet[5] = boxid;
			Crc_Function(get_crc16, data_packet, 12);
			break;
	}
	Send_Box_Data(boxid, data_packet, 14);
}



//识别充电器型号
void Recheck_Charge_Model_OnSendCmd(int boxid)
{
	static uint8_t loop[BOX_NUM] = {0};
	static uint8_t open[BOX_NUM] = {0};
	
	if(ESINO.box[boxid].charger_model != charger_error)
	{
		return;
	}else if(open[boxid] <= 1){
		open[boxid]++;
		return;
	}
	loop[boxid]++;
	switch(loop[boxid])
	{
		case 1:
			HX2Charge_Handler(boxid, hx_charger_info);
			break;
		
		case 2:
			ZYCharge_Handler(boxid, zy_charger_info);
			break;
		
		case 3:
			NTCharge_Software_Handler(boxid, NT_TRUE_OFF);
			loop[boxid] = 0;
			break;
		
		default:
			loop[boxid] = 0;
			break;
	}

}




//数据处理函数（处理接收到的BMS/电源模块的数据）
void Data_Handler(int boxid)
{
	static uint8_t i = 0;
	uint8_t data[2] = {0};
	
	
	switch(ESINO.box[boxid].rxflag)
	{
		case tower_id://解析ID信息
			ESINO.box[boxid].bms_exist = SET;	// 电池存在
			ESINO.box[boxid].rxflag = data_null;
			//BMS设备ID，总共56个字节，send_data[23]-send_data[48]
			for (i = 0; i < 26; i++)
			{
				if(ISVALIDHEX(ESINO.box[boxid].rxbuff[3+i])){
					ESINO.box[boxid].send_data[23+i] = ESINO.box[boxid].rxbuff[3+i];
				}
			}
			if(ESINO.box[boxid].rxbuff[2] == 0x1C){
				if(ISVALIDHEX(ESINO.box[boxid].rxbuff[29])){
					ESINO.box[boxid].send_data[59] = ESINO.box[boxid].rxbuff[29];
				}if(ISVALIDHEX(ESINO.box[boxid].rxbuff[30])){
					ESINO.box[boxid].send_data[60] = ESINO.box[boxid].rxbuff[30];
				}
			}
			//判断 BMS 厂家
			if ((ESINO.box[boxid].rxbuff[3] == 'T') && (ESINO.box[boxid].rxbuff[4] == 'B')){
				ESINO.bms_model = sm;	
			}else{
				ESINO.bms_model = tower;
			}
			//解析硬件版本号（ASCII 转数字）
			ESINO.box[boxid].nt_hard_data[0] = (ESINO.box[boxid].rxbuff[6] - '0')*100 + (ESINO.box[boxid].rxbuff[7] - '0')*10 +  (ESINO.box[boxid].rxbuff[8] - '0'); 
			ESINO.box[boxid].nt_hard_data[1] = (ESINO.box[boxid].rxbuff[9] - '0')*100 + (ESINO.box[boxid].rxbuff[10] - '0')*10 + (ESINO.box[boxid].rxbuff[11] - '0');
			//解析电池化学类型（rxbuff [5]）
			switch(ESINO.box[boxid].rxbuff[5])	
			{
				case '1':
					ESINO.box[boxid].nt_hard_data[3] = BAT_TYPE_LSTL;
					break;
				
				case '2':
					ESINO.box[boxid].nt_hard_data[3] = BAT_TYPE_SYL;
					break;

				case '3':
					ESINO.box[boxid].nt_hard_data[3] = BAT_TYPE_MSL;
					break;

				case 'A':
					//ESINO.box[boxid].send_data[3] = BAT_TYPE_TSL;
					break;
			}
			
			break;

		case tower_analog://解析模拟量信息
			ESINO.box[boxid].bms_exist = SET;	
			ESINO.box[boxid].rxflag = data_null;
			
			ESINO.bms_voltage = (ESINO.box[boxid].rxbuff[3]<<8) | ESINO.box[boxid].rxbuff[4];
			ESINO.bms_voltage = ((ESINO.bms_voltage+50) / 100) * 100;
			ESINO.bms_current = (ESINO.box[boxid].rxbuff[13]<<8) | ESINO.box[boxid].rxbuff[14];
			ESINO.bms_current = ((ESINO.bms_current+50) / 100) * 100;

			if (ESINO.bms_voltage < BMS_VOLTAGE_MAX){
				ESINO.box[boxid].send_data[49] = ESINO.bms_voltage>>8;
				ESINO.box[boxid].send_data[50] = ESINO.bms_voltage&0xff;
			}
			ESINO.box[boxid].send_data[51] = ESINO.bms_current>>8;
			ESINO.box[boxid].send_data[52] = ESINO.bms_current&0xff;
			ESINO.box[boxid].send_data[53] = ESINO.box[boxid].rxbuff[8];

			ESINO.box[boxid].send_data[54] = (((ESINO.box[boxid].rxbuff[15]<<8) | ESINO.box[boxid].rxbuff[16])+100);
			ESINO.box[boxid].send_data[56] = (((ESINO.box[boxid].rxbuff[19]<<8) | ESINO.box[boxid].rxbuff[20])+100);
			
			if (ESINO.box[boxid].rxbuff[2] == TOWER_ANALOG1_LEN){
				ESINO.box[boxid].send_data[55] = (((ESINO.box[boxid].rxbuff[17]<<8) | ESINO.box[boxid].rxbuff[18])+100);
			}else{
				ESINO.box[boxid].send_data[55] = (((ESINO.box[boxid].rxbuff[61]<<8) | ESINO.box[boxid].rxbuff[62])+100);
			}
			
			if(((ESINO.box[boxid].rxbuff[6]<<1) < CELL_SERIES_MIN) ||((ESINO.box[boxid].rxbuff[6]<<1) > CELL_SERIES_MAX))
			{
				break;
			}
			ESINO.box[boxid].nt_hard_data[2] = ESINO.box[boxid].rxbuff[6];
			ESINO.box[boxid].send_data[9] = ESINO.box[boxid].rxbuff[6];	 
			for(i = 0; i < (ESINO.box[boxid].rxbuff[6]<<1); i+=2)
			{
				if(((ESINO.box[boxid].rxbuff[21+i]<<8) | (ESINO.box[boxid].rxbuff[22+i])) > CELL_VOLTAGE_MAX){
					continue;
				
				}else if(((data[0]<<8) | (data[1])) 
				 < ((ESINO.box[boxid].rxbuff[21+i]<<8) | (ESINO.box[boxid].rxbuff[22+i])))
				{
					data[0] = ESINO.box[boxid].rxbuff[21+i];
					data[1] = ESINO.box[boxid].rxbuff[22+i];
				}
			}
			ESINO.box[boxid].send_data[11] = data[0];
			ESINO.box[boxid].send_data[12] = data[1];
			
			break;

		case tower_state://赋予设备开关量信息
			ESINO.box[boxid].bms_exist = SET;
			ESINO.box[boxid].rxflag = data_null;
			
			data[1] = (ESINO.box[boxid].rxbuff[3]>>1) | (ESINO.box[boxid].rxbuff[4]<<7);
			data[0] = ((ESINO.box[boxid].rxbuff[4]>>1)&0X07);

			if( ((ESINO.box[boxid].rxbuff[4]>>4) != 0) || (ESINO.box[boxid].rxbuff[5] != 0) || (ESINO.box[boxid].rxbuff[6] != 0))
			{
				data[0] |= (1<<3);
			}
			if ((ESINO.box[boxid].rxbuff[7] != 0) || (ESINO.box[boxid].rxbuff[8] != 0) || (ESINO.box[boxid].rxbuff[9] != 0))
			{
				data[0] |= (1<<4);
			}
			
			ESINO.box[boxid].send_data[57] = data[0];
			ESINO.box[boxid].send_data[57] = data[1];			

			break;
			
			
		case sm_analog://解析四美模拟量信息
			ESINO.box[boxid].bms_exist = SET;	
			ESINO.box[boxid].rxflag = data_null;
		
			ESINO.bms_voltage = (ESINO.box[boxid].rxbuff[4]<<8) | ESINO.box[boxid].rxbuff[5];
			ESINO.bms_voltage = ((ESINO.bms_voltage+50) / 100) * 100;
			ESINO.bms_current = (ESINO.box[boxid].rxbuff[6]<<8) | ESINO.box[boxid].rxbuff[7];
			ESINO.bms_current = ((ESINO.bms_current+50) / 100) * 100;

			if (ESINO.bms_voltage < BMS_VOLTAGE_MAX){
				ESINO.box[boxid].send_data[49] = ESINO.bms_voltage>>8;
				ESINO.box[boxid].send_data[50] = ESINO.bms_voltage&0xff;
			}
			ESINO.box[boxid].send_data[51] = ESINO.bms_current>>8;
			ESINO.box[boxid].send_data[52] = ESINO.bms_current&0xff;
			ESINO.box[boxid].send_data[53] = ESINO.box[boxid].rxbuff[23];

			ESINO.box[boxid].send_data[58] = ((ESINO.box[boxid].rxbuff[20]<<1)&0x0E) | (ESINO.box[boxid].rxbuff[21]&0X10) | ((ESINO.box[boxid].rxbuff[21]&0X40)>>1)
											| ((ESINO.box[boxid].rxbuff[21]&0X20)<<1) | (ESINO.box[boxid].rxbuff[21]&0X80);
			ESINO.box[boxid].send_data[57] = ((ESINO.box[boxid].rxbuff[20]<<5)&0x03) | ((ESINO.box[boxid].rxbuff[20]&0X08)<<1) 
											| (((ESINO.box[boxid].rxbuff[21]&0X05)?1:0)<<3)  | (((ESINO.box[boxid].rxbuff[21]&0X0A)?1:0)<<4);
			
			switch(ESINO.box[boxid].rxbuff[26])
			{
				case 0:
					ESINO.box[boxid].send_data[54] = 0;
					ESINO.box[boxid].send_data[55] = 0;
					ESINO.box[boxid].send_data[56] = 0;
					break;
				
				case 1:
					ESINO.box[boxid].send_data[55] = ((((ESINO.box[boxid].rxbuff[27]<<8)|ESINO.box[boxid].rxbuff[28])-BETA_NTC_SM)/10);
					ESINO.box[boxid].send_data[56] = ESINO.box[boxid].send_data[55];
					ESINO.box[boxid].send_data[54] = ESINO.box[boxid].send_data[55];
					break;
				
				case 2:
					ESINO.box[boxid].send_data[55] = ((((ESINO.box[boxid].rxbuff[27]<<8)|ESINO.box[boxid].rxbuff[28])-BETA_NTC_SM)/10);
					ESINO.box[boxid].send_data[56] = ((((ESINO.box[boxid].rxbuff[29]<<8)|ESINO.box[boxid].rxbuff[30])-BETA_NTC_SM)/10);
					ESINO.box[boxid].send_data[54] = ESINO.box[boxid].send_data[55];
					break;
				
				default:
					ESINO.box[boxid].send_data[55] = ((((ESINO.box[boxid].rxbuff[27]<<8)|ESINO.box[boxid].rxbuff[28])-BETA_NTC_SM)/10);
					ESINO.box[boxid].send_data[56] = ((((ESINO.box[boxid].rxbuff[29]<<8)|ESINO.box[boxid].rxbuff[30])-BETA_NTC_SM)/10);
					ESINO.box[boxid].send_data[54] = ((((ESINO.box[boxid].rxbuff[31]<<8)|ESINO.box[boxid].rxbuff[32])-BETA_NTC_SM)/10);
					break;
					
			}
			ESINO.box[boxid].send_data[55] += 100;
			ESINO.box[boxid].send_data[56] += 100;
			ESINO.box[boxid].send_data[54] += 100;
			break;
			
		case sm_cell://解析四美电芯电量信息
			
			{
				uint8_t data[2] = {0};
				
				ESINO.box[boxid].bms_exist = SET;	
				ESINO.box[boxid].rxflag = data_null;
				
				if((ESINO.box[boxid].rxbuff[3] < CELL_SERIES_MIN) ||(ESINO.box[boxid].rxbuff[3] > CELL_SERIES_MAX))
				{
					break;
				}
				ESINO.box[boxid].nt_hard_data[2] = ESINO.box[boxid].rxbuff[3]>>1;
				ESINO.box[boxid].send_data[9] = ESINO.box[boxid].rxbuff[3]>>1;
				for(i = 0; i < ESINO.box[boxid].rxbuff[3]; i+=2)
				{
					if(((ESINO.box[boxid].rxbuff[4+i]<<8) | (ESINO.box[boxid].rxbuff[5+i])) > CELL_VOLTAGE_MAX){
						continue;
					
					}else if(((data[0]<<8) | (data[1])) 
					 < ((ESINO.box[boxid].rxbuff[4+i]<<8) | (ESINO.box[boxid].rxbuff[5+i])))
					{
						data[0] = ESINO.box[boxid].rxbuff[4+i];
						data[1] = ESINO.box[boxid].rxbuff[5+i];
					}
				}
				ESINO.box[boxid].send_data[11] = data[0];
				ESINO.box[boxid].send_data[12] = data[1];
			}
			break;

		case nt_hard:
			//读到充电器回复
			ESINO.box[boxid].charge_rx_flag = RESET;
			ESINO.box[boxid].rxflag = data_null;
		
			if(ESINO.box[boxid].charger_model == charger_error){
				ESINO.box[boxid].charger_model = charger_NT;
				ESINO.box[boxid].send_data[15] = ESINO.box[boxid].charger_model;	
			}
		
			ESINO.charge_voltage = (ESINO.box[boxid].rxbuff[2]<<8) | ESINO.box[boxid].rxbuff[3];//0.1V
			ESINO.charge_current = (ESINO.box[boxid].rxbuff[4]<<8) | ESINO.box[boxid].rxbuff[5];//0.1A
			
			ESINO.charge_current = ((ESINO.charge_current+5) / 10) * 10;
			ESINO.box[boxid].send_data[19] = ESINO.charge_current>>8;
			ESINO.box[boxid].send_data[20] = ESINO.charge_current&0xff;
			ESINO.box[boxid].send_data[21] = ESINO.box[boxid].rxbuff[8];
			ESINO.box[boxid].send_data[22] = ESINO.box[boxid].rxbuff[9];
			
			
			if((ESINO.box[boxid].device[1] == blind) && ((ESINO.box[boxid].rxbuff[9]&0X04) == 0X04)){
				ESINO.box[boxid].lost_count = 0;
				ESINO.box[boxid].close_count = 0;
				ESINO.box[boxid].send_data[5] &= (~0x40);
				memcpy (ESINO.box[boxid].send_data+23, BMS_BLIND, 24);
				ESINO.box[boxid].send_data[46] = ESINO.box[boxid].addr+'0';
				
				ESINO.box[boxid].send_data[53] = (((ESINO.box[boxid].rxbuff[6]<<8)|ESINO.box[boxid].rxbuff[7]+5))/10; 
			
			}else if((ESINO.box[boxid].device[1] == blind) && (ESINO.box[boxid].rxbuff[9]&0X04) == 0X00){
				
				if ((SET != (ESINO.box[boxid].send_data[5]&0X01)) && (++ESINO.box[boxid].close_count >= (BMS_DISCONNECT_MAX_ATTEMPTS - 2))){
					ESINO.box[boxid].close_count = 0;
					ESINO.box[boxid].send_data[5] |= 0x40;
				}if (++ESINO.box[boxid].lost_count >= BMS_DISCONNECT_MAX_ATTEMPTS){
					
					ESINO.box[boxid].lost_count = BMS_DISCONNECT_MAX_ATTEMPTS;
					memset(ESINO.box[boxid].send_data+23, 0, 24);
					
					ESINO.box[boxid].send_data[53] = 0; 
				}
			}
			
			if(ESINO.charge_voltage > CHARGE_VOLTAGE_MAX){
				Clear_Rxbuffer_Box(boxid);
				break;
			}else{
				ESINO.charge_voltage = ((ESINO.charge_voltage+5) / 10) * 10;
				ESINO.box[boxid].send_data[17] = ESINO.charge_voltage>>8;
				ESINO.box[boxid].send_data[18] = ESINO.charge_voltage&0xff;
			}
			break;

		case nt_soft:
			//读到充电器回复
			ESINO.box[boxid].charge_rx_flag = RESET;
			ESINO.box[boxid].rxflag = data_null;
			
			if(ESINO.box[boxid].charger_model == charger_error){
				ESINO.box[boxid].charger_model = charger_NT;
				ESINO.box[boxid].send_data[15] = ESINO.box[boxid].charger_model;	
			}
			

			ESINO.charge_voltage = (ESINO.box[boxid].rxbuff[2]<<8) | ESINO.box[boxid].rxbuff[3];
			ESINO.charge_current = (ESINO.box[boxid].rxbuff[4]<<8) | ESINO.box[boxid].rxbuff[5];

			ESINO.charge_current = ((ESINO.charge_current+5) / 10) * 10;
			ESINO.box[boxid].send_data[19] = ESINO.charge_current>>8;
			ESINO.box[boxid].send_data[20] = ESINO.charge_current&0xff;
			ESINO.box[boxid].send_data[21] = ESINO.box[boxid].rxbuff[6];
			ESINO.box[boxid].send_data[22] = ESINO.box[boxid].rxbuff[7];
			
			
			if(ESINO.charge_voltage > CHARGE_VOLTAGE_MAX){
				Clear_Rxbuffer_Box(boxid);
				break;
			}else{
				ESINO.charge_voltage = ((ESINO.charge_voltage+5) / 10) * 10;
				ESINO.box[boxid].send_data[17] = ESINO.charge_voltage>>8;
				ESINO.box[boxid].send_data[18] = ESINO.charge_voltage&0xff;
			}
			
			break;
			
		case zy_charger_check://振源查询电压电流回复
			ESINO.box[boxid].charge_rx_flag = RESET;
			ESINO.box[boxid].rxflag = data_null;
		
			if(ESINO.box[boxid].charger_model == charger_error){
				ESINO.box[boxid].charger_model = charger_ZY;
				ESINO.box[boxid].send_data[15] = ESINO.box[boxid].charger_model;
			}
		
			ESINO.charge_voltage = (((ESINO.box[boxid].rxbuff[5]<<8) | ESINO.box[boxid].rxbuff[6])*480)>>12;
			ESINO.charge_current = (((ESINO.box[boxid].rxbuff[3]<<8) | ESINO.box[boxid].rxbuff[4])*100)>>12;
			if(ESINO.charge_voltage > CHARGE_VOLTAGE_MAX)
			{
				Clear_Rxbuffer_Box(boxid);
				break;
			}
			ESINO.charge_voltage = ((ESINO.charge_voltage+5) / 10) * 10;
			ESINO.box[boxid].send_data[17] = ESINO.charge_voltage>>8;
			ESINO.box[boxid].send_data[18] = ESINO.charge_voltage&0xff;
			ESINO.charge_current = ((ESINO.charge_current+5) / 10) * 10;
			ESINO.box[boxid].send_data[19] = ESINO.charge_current>>8;
			ESINO.box[boxid].send_data[20] = ESINO.charge_current&0xff;
			
			ESINO.box[boxid].send_data[21] = (((ESINO.box[boxid].rxbuff[14]&0x5B)!=0)<<1) | (((ESINO.box[boxid].rxbuff[13]&0x20)!=0)<<3) | (((ESINO.box[boxid].rxbuff[13]&0x80)!=0)<<4);
			ESINO.box[boxid].send_data[22] = (((ESINO.box[boxid].rxbuff[12]&0x0f)>1)<<0) | (((ESINO.box[boxid].rxbuff[12]&0x10)!=0)<<1)
											| (((ESINO.box[boxid].rxbuff[13]&0x40)==0)<<2) 
											| (((ESINO.box[boxid].rxbuff[14]&0x80)!=0)<<3) | (((ESINO.box[boxid].rxbuff[13]&0x01)!=0)<<3)
											| (((ESINO.box[boxid].rxbuff[14]&0x03)!=0)<<4) | (((ESINO.box[boxid].rxbuff[13]&0x18)!=0)<<5)
											| (((ESINO.box[boxid].rxbuff[13]&0x02)!=0)<<6) | (((ESINO.box[boxid].rxbuff[13]&0x02)!=0)<<7);
			break;
				
		case hx_charger1_check://浩鑫1拖1查询电压电流回复

			ESINO.box[boxid].charge_rx_flag = RESET;
			ESINO.box[boxid].rxflag = data_null;
			/*
			ESINO.charge_voltage = ((ESINO.box[boxid].rxbuff[3]<<8) | ESINO.box[boxid].rxbuff[4]);
			ESINO.charge_current = ((ESINO.box[boxid].rxbuff[5]<<8) | ESINO.box[boxid].rxbuff[6])/10;
			if(ESINO.charge_voltage > CHARGE_VOLTAGE_MAX)
			{
				Clear_Rxbuffer_Box(boxid);
				break;
			}
			ESINO.charge_voltage = ((ESINO.charge_voltage+5) / 10) * 10;
			ESINO.box[boxid].send_data[17] = ESINO.charge_voltage>>8;
			ESINO.box[boxid].send_data[18] = ESINO.charge_voltage&0xff;
			ESINO.charge_current = ((ESINO.charge_current+5) / 10) * 10;
			ESINO.box[boxid].send_data[19] = ESINO.charge_current>>8;
			ESINO.box[boxid].send_data[20] = ESINO.charge_current&0xff;
			ESINO.box[boxid].send_data[21] = (((ESINO.box[boxid].rxbuff[8]&0x0F) == 0X0C) || ((ESINO.box[boxid].rxbuff[8]&0x0F) == 0X0D));
			ESINO.box[boxid].send_data[22] = (((ESINO.box[boxid].rxbuff[8]&0x0F) == 0X02)<<0)|(((ESINO.box[boxid].rxbuff[8]&0x0F) == 0X03)<<1)
											|(((ESINO.box[boxid].rxbuff[8]&0x0F) == 0X0B)<<2)|(((ESINO.box[boxid].rxbuff[7] &0x08) != 0)<<3)
											|(((ESINO.box[boxid].rxbuff[7]&0x04)!=0)<<4)|(((ESINO.box[boxid].rxbuff[8]&0x0F) == 0X0A)<<4)
											|(((ESINO.box[boxid].rxbuff[7]&0x43)!=0)<<5)
											|(((ESINO.box[boxid].rxbuff[8]&0x10)!=0)<<6)|(((ESINO.box[boxid].rxbuff[8]&0x00)!=0)<<7);
			*/
			ESINO.box[boxid].send_data[21] &= ~(1 << 4);
			ESINO.box[boxid].send_data[21] |= ((ESINO.box[boxid].rxbuff[7]&0x80) >> 3);
			break;
			
		case hx_charger2_check://浩鑫1拖2查询电压电流回复
			ESINO.box[boxid].charge_rx_flag = RESET;
			ESINO.box[boxid].rxflag = data_null;
		
			ESINO.charge_voltage = ((ESINO.box[boxid].rxbuff[3]<<8) | ESINO.box[boxid].rxbuff[4])/10;
			ESINO.charge_current = ((ESINO.box[boxid].rxbuff[5]<<8) | ESINO.box[boxid].rxbuff[6])/10;
			if(ESINO.charge_voltage > CHARGE_VOLTAGE_MAX)
			{
				Clear_Rxbuffer_Box(boxid);
				break;
			}
			ESINO.charge_voltage = ((ESINO.charge_voltage+5) / 10) * 10;
			ESINO.box[boxid].send_data[17] = ESINO.charge_voltage>>8;
			ESINO.box[boxid].send_data[18] = ESINO.charge_voltage&0xff;
			ESINO.charge_current = ((ESINO.charge_current+5) / 10) * 10;
			ESINO.box[boxid].send_data[19] = ESINO.charge_current>>8;
			ESINO.box[boxid].send_data[20] = ESINO.charge_current&0xff;
			ESINO.box[boxid].send_data[21] = (((ESINO.box[boxid].rxbuff[10]&0x0F) == 0X0C) || ((ESINO.box[boxid].rxbuff[10]&0x0F) == 0X0D));
			ESINO.box[boxid].send_data[22] = (((ESINO.box[boxid].rxbuff[10]&0x0F) == 0X02)<<0)|(((ESINO.box[boxid].rxbuff[10]&0x0F) == 0X03)<<1)
											|(((ESINO.box[boxid].rxbuff[10]&0x0F) == 0X0B)<<2)|(((ESINO.box[boxid].rxbuff[9] &0x08) != 0)<<3)
											|(((ESINO.box[boxid].rxbuff[9]&0x04)!=0)<<4)|(((ESINO.box[boxid].rxbuff[10]&0x0F) == 0X0A)<<4)
											|(((ESINO.box[boxid].rxbuff[9]&0x43)!=0)<<5)
											|(((ESINO.box[boxid].rxbuff[10]&0x10)!=0)<<6)|(((ESINO.box[boxid].rxbuff[10]&0x00)!=0)<<7);
			break;

		case zy_charger_control:// 设置振源充电器回复-开关机、充电电压电流
			ESINO.box[boxid].charge_rx_flag = RESET;
			ESINO.box[boxid].rxflag = data_null;	
			break;
		
		case hx_charger1_control://浩鑫1拖1充电器控制开关，回复与发送一致
		case hx_charger2_control://浩鑫1拖2充电器控制开关回复，回复与发送一致
			//读到充电器回复
			ESINO.box[boxid].charge_rx_flag = RESET;
			ESINO.box[boxid].rxflag = data_null;
			
			break;
		
		case hx_charger_info:// 浩鑫和宁泰厂商标识
			ESINO.box[boxid].charge_rx_flag = RESET;
			ESINO.box[boxid].rxflag = data_null;
			
			if ((ESINO.box[boxid].rxbuff[3] == 'H') && (ESINO.box[boxid].rxbuff[4] == 'X')){
				if(((ESINO.box[boxid].rxbuff[11] == 0x01) && (ESINO.box[boxid].rxbuff[12] == 0x74))){
					ESINO.box[boxid].charger_model = charger_HX2;
				}else if(((ESINO.box[boxid].rxbuff[11] == 0x02) && (ESINO.box[boxid].rxbuff[12] == 0x18))
					  || ((ESINO.box[boxid].rxbuff[11] == 0x02) && (ESINO.box[boxid].rxbuff[12] == 0x56))){
					ESINO.box[boxid].charger_model = charger_HX1;
				}
			}else if ((ESINO.box[boxid].rxbuff[3] == 'N') && (ESINO.box[boxid].rxbuff[4] == 'T')){
				ESINO.box[boxid].charger_model = charger_NT;
			}else if ((ESINO.box[boxid].rxbuff[3] == 'X') && (ESINO.box[boxid].rxbuff[4] == 'X')){
				ESINO.box[boxid].charger_model = charger_XX;
			}
			ESINO.box[boxid].send_data[15] = ESINO.box[boxid].charger_model;	
			break;
			
				
		case zy_charger_info:// 识别振源充电器
			ESINO.box[boxid].charge_rx_flag = RESET;
			ESINO.box[boxid].rxflag = data_null;
		
			ESINO.box[boxid].charger_model = charger_ZY;
			ESINO.box[boxid].send_data[15] = ESINO.box[boxid].charger_model;	
			break;
		


		default:
			
			break;
	}

}





























