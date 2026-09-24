

#include "tools.h"


/************************ 函数定义 ************************/
void FWDGT_Init(uint8_t prer, uint16_t rlr)
{

    fwdgt_write_enable();

    fwdgt_config(rlr, prer);

    fwdgt_counter_reload();

    fwdgt_enable();
}

void TIM2_300ms_Handler(void)
{
	static uint8_t time2_count = 0;
	
	if(ESINO.time2_flag != SET){
		return;
	}else if(ESINO.time2_flag == SET){
		ESINO.time2_flag = RESET;
	}
	
	++time2_count;

	for (int boxid = 1; boxid <= BOX_NUM; boxid++){
		//////////////////////处理仓指示灯状态//////////////////////
		if(disable_open == ESINO.box[boxid].led_mode)
		{
			GREEN_Toggle(boxid);                                      
			RED_to_GREEN(boxid); 
		}
		else if((SET == (ESINO.box[boxid].send_data[5]&0X01)) && (RESET != ESINO.box[boxid].bms_exist))
		{
			GREEN_Close(boxid);
			RED_Toggle(boxid);                         
		}
		else if(SET == (ESINO.box[boxid].send_data[5]&0X01))
		{
			RED_Close(boxid);
			GREEN_Toggle(boxid);             
		}
		else if(ESINO.box[boxid].send_data[53] >= ESINO.box[boxid].device[49])
		{
			RED_Close(boxid);                                      
			GREEN_Open(boxid);
		}
		else if((SET != (ESINO.box[boxid].send_data[5]&0X01)) && (RESET != ESINO.box[boxid].bms_exist))
		{
			RED_Open(boxid);                                      
			GREEN_Close(boxid);
		}
		else 
		{
			RED_Close(boxid);                                      
			GREEN_Close(boxid);
		}

		///////////////////门开启后照明灯开启，关门会关灯或三分钟无关门照明灯会关闭///////////////////
		if((SET == Light_State(boxid)) && ((SET != Door_Exist(boxid)) || (++ESINO.box[boxid].time2_180s_count >= LIGHT_ON_TIME)))
		{
			ESINO.box[boxid].time2_180s_count = 0;
			Light_Close(boxid);
		}
		
		

		//////////////////////////充电器无回复异常//////////////////////////
		if((SET == ESINO.box[boxid].charge_rx_flag) && ((ESINO.box[boxid].send_data[5]&0X20)==0) && (++ESINO.box[boxid].charge_error_count > 70)){
			
			ESINO.box[boxid].charge_error_count = 0;
			ESINO.box[boxid].send_data[5] |= 0x20;
			for (int i = CHARGER_DATA_START_POS; i <= CHARGER_DATA_END_POS; i++)
			{
				ESINO.box[boxid].send_data[i] = 0x00;
			}
		}else if(RESET == ESINO.box[boxid].charge_rx_flag){
			
			ESINO.box[boxid].charge_error_count = 0;
			ESINO.box[boxid].send_data[5] &= ~(1 << 5);
		}
		
		//////////////////////针对享锂来TB电池读取策略/////////////////////////////
		if((SET == (ESINO.box[boxid].send_data[5]&0X01)) || (ESINO.box[boxid].send_data[53] >= ESINO.box[boxid].device[49]) 
			  || (ESINO.box[boxid].send_data[23] != 'T') || (ESINO.box[boxid].send_data[24] != 'B')){
			ESINO.box[boxid].bms_check_time = 0;
			ESINO.box[boxid].bms_check_en = ENABLE;
		}else if((ESINO.box[boxid].send_data[23] == 'T') && (ESINO.box[boxid].send_data[24] == 'B') && (++ESINO.box[boxid].bms_check_time < CHECK_BMS_TB_DIS)){
			ESINO.box[boxid].bms_check_en = ENABLE;
		}else if(ESINO.box[boxid].bms_check_time == CHECK_BMS_TB_DIS){
			ESINO.box[boxid].bms_check_en = DISABLE;
		}else if(ESINO.box[boxid].bms_check_time == CHECK_BMS_TB_EN){
			ESINO.box[boxid].bms_check_time = 0;
			ESINO.box[boxid].bms_check_en = ENABLE;
		}
		
		
		
		//////////////////////充电策略与电池读取/////////////////////////////
		/*..................................条件1：停止充电 / 充电器检测.................................................*/
		if((charge_off == ESINO.box[boxid].charge_flag) || ((SET == Door_Exist(boxid)) && (RESET != ESINO.box[boxid].charge_mode))
			|| ((RESET == ESINO.box[boxid].charge_mode) && (((time2_count % SEND_CHECK_COMMAND_INTERVAL) == 0) || (ESINO.box[boxid].device[1] == blind) ))){
				
			Charge_Close(boxid);
			ESINO.box[boxid].charge_rx_flag = SET;
			ESINO.box[boxid].charge_mode = RESET;
				
			if((1 == ESINO.box[boxid].device[2]) && (charge_check == ESINO.box[boxid].charge_flag))
			{
				ESINO.box[boxid].charge_flag = RESET;
				ESINO.box[boxid].model = zy_charger_check;
				
			}
			else if((2 == ESINO.box[boxid].device[2]) && (charge_check == ESINO.box[boxid].charge_flag))
			{
				ESINO.box[boxid].charge_flag = RESET;
				ESINO.box[boxid].model = hx_charger2_check;
				
			}else{
				ESINO.box[boxid].charge_flag = charge_check;
				ESINO.box[boxid].model = charge_off;

				for (int i = 0; i <= 3; i++)
				{
					ESINO.box[boxid].charge_data[i] = 0x00;
				}
			
			}
			
		}
		/*..................................条件2：充电器开启(开始充电).................................................*/
		else if((nt_hard == ESINO.box[boxid].charge_flag) || (charge_on == ESINO.box[boxid].charge_flag)){

			time2_count = 0;
			ESINO.box[boxid].charge_rx_flag = SET;
			
			if( (0 == ESINO.box[boxid].device[2]) && (nt_hard == ESINO.box[boxid].charge_flag) )
			{
				ESINO.box[boxid].model = nt_hard;
				ESINO.box[boxid].charge_mode = nt_hard;
			}
			else if((0 == ESINO.box[boxid].device[2]) && (charge_on == ESINO.box[boxid].charge_flag))
			{
				ESINO.box[boxid].model = nt_soft;
				ESINO.box[boxid].charge_mode = nt_soft;
			}
			else if((1 == ESINO.box[boxid].device[2]) && (charge_on == ESINO.box[boxid].charge_flag))
			{
				ESINO.box[boxid].model = zy_charger_on;
				ESINO.box[boxid].charge_mode = zy_charger_control;
				
			}
			else if((2 == ESINO.box[boxid].device[2]) && (charge_on == ESINO.box[boxid].charge_flag))
			{
				ESINO.box[boxid].model = hx_charger2_on;
				ESINO.box[boxid].charge_mode = hx_charger2_check;
				
			}
			ESINO.box[boxid].charge_flag = RESET;
		
		} 
		/*..................................条件3：充电中超时保护.................................................*/
		else if((RESET == ESINO.box[boxid].charge_flag) && ((RESET != ESINO.box[boxid].charge_mode)) &&
		(SET == Relay_State(boxid)) && (time2_count >= CHECK_MASTER_CHARGING_INTERVAL)){

			time2_count = 0;

			Charge_Close(boxid);
			ESINO.box[boxid].charge_rx_flag = SET;
			ESINO.box[boxid].model = charge_off;
			ESINO.box[boxid].charge_mode = RESET;

			for (int i = 0; i <= 3; i++)
			{
				ESINO.box[boxid].charge_data[i] = 0x00;
			}
			
		}
		/*..................................条件4：充电中发送查询/控制命令（交替）.................................................*/
		else if((RESET != ESINO.box[boxid].charge_mode) && (((time2_count % SEND_CHECK_COMMAND_INTERVAL) == 0) || (ESINO.box[boxid].device[1] == blind) )){
			
			ESINO.box[boxid].charge_rx_flag = SET;
			if(nt_hard == ESINO.box[boxid].charge_mode)
			{
				ESINO.box[boxid].model = nt_hard;
			}
			else if(nt_soft == ESINO.box[boxid].charge_mode)
			{
				ESINO.box[boxid].model = nt_soft;
			}
			else if(zy_charger_control == ESINO.box[boxid].charge_mode)
			{
				ESINO.box[boxid].model = zy_charger_control;
				ESINO.box[boxid].charge_mode = zy_charger_check;
				
			}
			else if(zy_charger_check == ESINO.box[boxid].charge_mode)
			{
				ESINO.box[boxid].model = zy_charger_check;
				ESINO.box[boxid].charge_mode = zy_charger_control;
				
			}
			else if(hx_charger2_on == ESINO.box[boxid].charge_mode)
			{
				ESINO.box[boxid].model = hx_charger2_on;
				ESINO.box[boxid].charge_mode = hx_charger2_check;
				
			}
			else if(hx_charger2_check == ESINO.box[boxid].charge_mode)
			{
				ESINO.box[boxid].model = hx_charger2_check;
				ESINO.box[boxid].charge_mode = hx_charger2_on;
				
			}
			
		}
		/*..................................条件5：BMS 协议轮询（默认）.................................................*/
		else if((ESINO.box[boxid].bms_check_en == ENABLE) && (ESINO.box[boxid].device[1] != blind)){
			switch (ESINO.bms_model)
			{
				case tower:
					switch (ESINO.box[boxid].bms_protocol)
					{
						case tower_28id:
							ESINO.box[boxid].model = tower_26id;
							ESINO.box[boxid].bms_protocol = tower_26id;
							break;
						
						case tower_26id:
							ESINO.box[boxid].model = tower_analog;
							ESINO.box[boxid].bms_protocol = tower_analog;
							break;

						case tower_analog:
							ESINO.box[boxid].model = tower_state;
							ESINO.box[boxid].bms_protocol = tower_state;
							break;

						case tower_state:
							ESINO.box[boxid].model = tower_28id;
							ESINO.box[boxid].bms_protocol = tower_28id;
							break;

						default:
							ESINO.box[boxid].model = tower_28id;
							ESINO.box[boxid].bms_protocol = tower_28id;
							break;
					}
					break;
					
				case sm:
					switch (ESINO.box[boxid].bms_protocol)
					{
						case tower_28id:
							ESINO.box[boxid].model = tower_26id;
							ESINO.box[boxid].bms_protocol = tower_26id;
							break;
						
						case tower_26id:
							ESINO.box[boxid].model = sm_analog;
							ESINO.box[boxid].bms_protocol = sm_analog;
							break;

						case sm_analog:
							ESINO.box[boxid].model = sm_cell;
							ESINO.box[boxid].bms_protocol = sm_cell;
							break;

						case sm_cell:
							ESINO.box[boxid].model = tower_28id;
							ESINO.box[boxid].bms_protocol = tower_28id;
							break;

						default:
							ESINO.box[boxid].model = tower_28id;
							ESINO.box[boxid].bms_protocol = tower_28id;
							break;
					}
					break;
				
				default:
					ESINO.bms_model = tower;
					ESINO.box[boxid].model = tower_28id;
					ESINO.box[boxid].bms_protocol = tower_26id;
					break;
			}
			


			if(SET == ESINO.box[boxid].bms_exist)
			{
				ESINO.box[boxid].lost_count = 0;
				ESINO.box[boxid].close_count = 0;
				ESINO.box[boxid].send_data[5] &= (~0x40);
				ESINO.box[boxid].bms_exist = BMS_PRESENT;
			}
			else if(check_array_non_empty(ESINO.box[boxid].send_data, BMS_DATA_START_POS, BMS_DATA_END_POS)
				&& (++ESINO.box[boxid].lost_count >= BMS_DISCONNECT_MAX_ATTEMPTS))
			{
				if ((SET != (ESINO.box[boxid].send_data[5]&0X01)) && (++ESINO.box[boxid].close_count >= (BMS_DISCONNECT_MAX_ATTEMPTS - 2))){
					ESINO.box[boxid].send_data[5] |= 0x40;
				}if (++ESINO.box[boxid].lost_count >= BMS_DISCONNECT_MAX_ATTEMPTS){
					ESINO.box[boxid].bms_exist = RESET;
					for (int i = BMS_DATA_START_POS; i <= (BMS_DATA_END_POS+(ESINO.box[boxid].send_data[9]<<1)); i++)
					{
						ESINO.box[boxid].send_data[i] = 0;
					}
					ESINO.box[boxid].send_data[11] = 0;
					ESINO.box[boxid].send_data[12] = 0;
					
					ESINO.box[boxid].send_data[9] = 0;
				}
				
			}
		}
	}


}


void TIM2_Int_Init(uint16_t arr, uint16_t psc)
{
    timer_parameter_struct timer_initpara; // timer_initpara用于存放定时器的参数

    // 使能RCU相关时钟
    rcu_periph_clock_enable(RCU_TIMER2); // 使能TIMER2的时钟

    // 复位TIMER2
    timer_deinit(TIMER2);                    // 复位TIMER2
    timer_struct_para_init(&timer_initpara); // 初始化timer_initpara为默认值

    // 配置TIMER2
    timer_initpara.prescaler = psc;                     // 设置预分频值
    timer_initpara.counterdirection = TIMER_COUNTER_UP; // 设置向上计数模式
    timer_initpara.period = arr;                        // 设置自动重装载值
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;    // 设置时钟分频因子
    timer_init(TIMER2, &timer_initpara);                // 根据参数初始化定时器

    // 使能定时器及其中断
    timer_interrupt_enable(TIMER2, TIMER_INT_UP); // 使能定时器的更新中断
    nvic_irq_enable(TIMER2_IRQn, 2, 2);           // 配置NVIC设置优先级，抢占优先级2，响应优先级2
    timer_enable(TIMER2);
}

void TIMER2_IRQHandler(void)
{
    if (SET == timer_interrupt_flag_get(TIMER2, TIMER_INT_FLAG_UP)) // 判断定时器更新中断是否发生
    {
        ESINO.time2_flag = SET;
		
        timer_interrupt_flag_clear(TIMER2, TIMER_INT_FLAG_UP); // 清除定时器更新中断标志
    }
}

// 喂狗
void FWDGT_Feed(void)
{
    fwdgt_counter_reload();
}

void TIM3_Int_Init(uint16_t arr, uint16_t psc)
{
    timer_parameter_struct timer_initpara; // timer_initpara用于存放定时器的参数

    // 使能RCU相关时钟
    rcu_periph_clock_enable(RCU_TIMER3); // 使能TIMER3的时钟 
	

    // 复位TIMER3
    timer_deinit(TIMER3);                    // 复位TIMER3
    timer_struct_para_init(&timer_initpara); // 初始化timer_initpara为默认值

    // 配置TIMER3
    timer_initpara.prescaler = psc;                     // 设置预分频值
    timer_initpara.counterdirection = TIMER_COUNTER_UP; // 设置向上计数模式
    timer_initpara.period = arr;                        // 设置自动重装载值
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;    // 设置时钟分频因子
    timer_init(TIMER3, &timer_initpara);                // 根据参数初始化定时器

    // 使能定时器及其中断
    timer_interrupt_enable(TIMER3, TIMER_INT_UP); // 使能定时器的更新中断
    nvic_irq_enable(TIMER3_IRQn, 2, 3);           // 配置NVIC设置优先级，抢占优先级2，响应优先级3
    timer_enable(TIMER3);

    FWDGT_Init(FWDGT_PSC_DIV64, 625); // 初始化看门狗，1s溢出
}

void TIMER3_IRQHandler(void)
{
	static uint8_t time3_count = 0;
    if (SET == timer_interrupt_flag_get(TIMER3, TIMER_INT_FLAG_UP)) // 判断定时器更新中断是否发生
    {
			LED0_TOGGLE();												//MCU运行灯
	
		if ((ESINO.rs485_txflag == SET) && (++time3_count >= RS485_TX_TIMEOUT)){
			time3_count = 0;
			usart_1_init(115200);         	
			clear_rxCircularMaster();
		}else if (ESINO.rs485_txflag ==RESET){
			time3_count = 0;
			ESINO.rs485_txflag = SET;
		}
		
        timer_interrupt_flag_clear(TIMER3, TIMER_INT_FLAG_UP); // 清除定时器更新中断标志
    }
}

void TIM1_1ms_Handler(void)
{
	// 仓状态检测计数消抖
	static uint8_t  t1_count[BOX_NUM+1][8] = {0};
	static uint32_t temp_check_count = 0;
	static uint8_t  time1_count = 0;
	
	if(ESINO.time1_flag != SET){
		return;
	}else if(ESINO.time1_flag == SET){
		ESINO.time1_flag = RESET;
	}
	
	time1_count++;
	Reply_MasterData(); 
	
	///////////////////////////获取仓温度值///////////////////////////
	for(int boxid = 1; boxid <= BOX_NUM; boxid++)
	{
		if (ESINO.box[boxid].samp_count >= ADC_SAMPLE_NUM){
			
			ESINO.box[boxid].samp_temp /= ESINO.box[boxid].samp_count;
			ESINO.box[boxid].samp_temp = Get_NTC_Temp(ESINO.box[boxid].samp_temp);
			ESINO.box[boxid].send_data[6] = (ESINO.box[boxid].samp_temp >> 8) & 0xFF;
			ESINO.box[boxid].send_data[7] = ESINO.box[boxid].samp_temp & 0xFF;

			time1_count = 0;
			ESINO.box[boxid].samp_count = 0;
			ESINO.box[boxid].samp_temp = 0;
			
		}else if((temp_check_count == TEMP_MEASURE_ENABLE) && ((time1_count%5) == 0)){
			
			ESINO.box[boxid].samp_count++;
			ESINO.box[boxid].samp_temp += ESINO.adc_value[boxid];
			
		}else if(temp_check_count < TEMP_MEASURE_ENABLE)
		{
			temp_check_count++;
		}
		

		if((((ESINO.box[boxid].send_data[5]>>0)&0X01) != Door_Exist(boxid)) && (++t1_count[boxid][0] >= DEBOUNCE_DETECT)){				//读取第一位的值是否与IO读取值相同，检测门状态	
			
			t1_count[boxid][0] = 0;
			ESINO.box[boxid].send_data[5] &= ~(1 << 0);						//按位清零置1（IO获取到值）
			ESINO.box[boxid].send_data[5] |= (Door_Exist(boxid) << 0);
			
		}else if (((ESINO.box[boxid].send_data[5]>>0)&0X01) == Door_Exist(boxid)){
			t1_count[boxid][0] = 0;
		}
		
		if((((ESINO.box[boxid].send_data[5]>>1)&0X01) != Heater_State(boxid)) && (++t1_count[boxid][1] >= DEBOUNCE_DETECT)){
			
			t1_count[boxid][1] = 0;
			ESINO.box[boxid].send_data[5] &= ~(1 << 1);
			ESINO.box[boxid].send_data[5] |= (Heater_State(boxid) << 1);
			
		}else if (((ESINO.box[boxid].send_data[5]>>1)&0X01) == Heater_State(boxid)){
			t1_count[boxid][1] = 0;
		}
		
		if((((ESINO.box[boxid].send_data[5]>>2)&0X01) != Smoke_State(boxid)) && (++t1_count[boxid][2] >= DEBOUNCE_DETECT)){
			
			t1_count[boxid][2] = 0;
			ESINO.box[boxid].send_data[5] &= ~(1 << 2);
			ESINO.box[boxid].send_data[5] |= (Smoke_State(boxid) << 2);
			
		}else if (((ESINO.box[boxid].send_data[5]>>2)&0X01) == Smoke_State(boxid)){
			t1_count[boxid][2] = 0;
		}
		
		if((((ESINO.box[boxid].send_data[5]>>3)&0X01) != Fan_State(boxid)) && (++t1_count[boxid][3] >= DEBOUNCE_DETECT)){
			
			t1_count[boxid][3] = 0;
			ESINO.box[boxid].send_data[5] &= ~(1 << 3);
			ESINO.box[boxid].send_data[5] |= (Fan_State(boxid) << 3);
			
		}else if (((ESINO.box[boxid].send_data[5]>>3)&0X01) == Fan_State(boxid)){
			t1_count[boxid][3] = 0;
		}
		
		if((((ESINO.box[boxid].send_data[5]>>4)&0X01) != Bms_State(boxid)) && (++t1_count[boxid][4] >= DEBOUNCE_DETECT)){
			
			t1_count[boxid][4] = 0;
			ESINO.box[boxid].send_data[5] &= ~(1 << 4);
			ESINO.box[boxid].send_data[5] |= (Bms_State(boxid) << 4);
			
		}else if (((ESINO.box[boxid].send_data[5]>>4)&0X01) == Bms_State(boxid)){
			t1_count[boxid][4] = 0;
		}

	}
}



void TIM1_Int_Init(uint16_t arr, uint16_t psc)
{
    timer_parameter_struct timer_initpara; // timer_initpara用于存放定时器的参数

    // 使能RCU相关时钟
    rcu_periph_clock_enable(RCU_TIMER1); // 使能TIMER1的时钟

    // 复位TIMER1
    timer_deinit(TIMER1);                    // 复位TIMER1
    timer_struct_para_init(&timer_initpara); // 初始化timer_initpara为默认值

    // 配置TIMER1
    timer_initpara.prescaler = psc;                     // 设置预分频值
    timer_initpara.counterdirection = TIMER_COUNTER_UP; // 设置向上计数模式
    timer_initpara.period = arr;                        // 设置自动重装载值
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;    // 设置时钟分频因子
    timer_init(TIMER1, &timer_initpara);                // 根据参数初始化定时器

    // 使能定时器及其中断
    timer_interrupt_enable(TIMER1, TIMER_INT_UP); 		// 使能定时器的更新中断
    nvic_irq_enable(TIMER1_IRQn, 1, 0);           		// 配置NVIC设置优先级，抢占优先级1，响应优先级0
    timer_enable(TIMER1);
}

void TIMER1_IRQHandler(void)	
{
    if (SET == timer_interrupt_flag_get(TIMER1, TIMER_INT_FLAG_UP)) // 判断定时器更新中断是否发生
    {
		ESINO.time1_flag = SET;
        timer_interrupt_flag_clear(TIMER1, TIMER_INT_FLAG_UP); // 清除定时器更新中断标志
    }
}

char check_array_non_empty(uint8_t *arr, int start, int end) {
    if (arr == NULL || start < 0 || end <= start) return 0;
    for (int i = start; i <= end; i++) {
        if (arr[i] != '\0') { 
            return 1;
        }
    }
    return 0;
}


// 计算Modbus RTU CRC校验值
uint16_t crc_modbus_RTU(const void *data, uint16_t length)
{
    uint16_t crc = 0xFFFF;
    uint16_t i;
    uint8_t j;
    for (i = 0; i < length; ++i)
    {
        crc ^= ((char *)data)[i];
        for (j = 0; j < 8; ++j)
        {
            if (crc & 0x0001)
            {
                crc >>= 1;
                crc ^= 0xA001;
            }
            else
            {
                crc >>= 1;
            }
        }
    }
    return crc;
}

// BCC校验(异或校验)
uint8_t bcc_xor_calc(const void *data, uint16_t length)
{
	uint8_t crc = 0;
	
	for(uint16_t i = 0; i<length-1; i++)
	{
		crc ^= ((char *)data)[i];
	}
	
	return crc;
}



//crc功能函数
uint8_t Crc_Function(uint8_t mode, void *buf, uint8_t len)
{
	uint8_t i = 0;
	uint16_t crc = 0x0000;
	
	if(buf == NULL || len <= 3) return crc_error;
	
	switch (mode)
	{
		case crc_clear:  //清空buf
			memset(buf, 0, len);		
			break;


		case check_crc16:
			crc = crc_modbus_RTU(buf, len-2);
			
			if(crc == (( ((char *)buf)[len-1] << 8) | ((char *)buf)[len-2])){
				//printf("1\r\n");
				return crc_true;
			}else if(crc == (( ((char *)buf)[len-2] << 8) | ((char *)buf)[len-1])){
				//printf("1\r\n");
				return crc_true;
			}else {
				//printf("0\r\n");
				return crc_error;
			}
			
			break;

		case get_crc16:
			crc = crc_modbus_RTU(buf, len);
			((char *)buf)[len+1] = (crc >> 8) & 0xFF;	
			((char *)buf)[len] = crc & 0xFF;			
			break;


		case check_bcc_xor:
			crc = bcc_xor_calc(buf, len);
			if( (uint8_t)crc ==  ((char *)buf)[len-1]){
				return crc_true;
			}else {
				return crc_error;
			}
			break;
		
		case get_bcc_xor: 
			((char *)buf)[len-1] = bcc_xor_calc(buf, len);
			break;
		
		case check_sm:
			for (uint16_t i = 2; i < len-3; i++) {
				crc += ((char *)buf)[i]; 
			}

			crc = (~crc) + 1;
			if (crc == (( ((char *)buf)[len-3] << 8) | ((char *)buf)[len-2])){
				//printf("1\r\n");
				return crc_true;
			}else {
				//printf("0\r\n");
				return crc_error;
			}
			break;
		
		default:
			break;
	}

	return crc_end;
}





//从指定地址读取一个半字 (16位数据) 
//faddr : 读取地址 (此地址必须为2的倍数!!) 
//返回值:读取到的数据 (16位)
uint16_t GDFLASH_ReadHalfWord(uint32_t faddr)
{
		return  REG16(faddr); 
}

//不检查的写入
//这个函数假设已经把原来的扇区擦除过再写入
//waddr  : 起始地址 (此地址必须为2的倍数!!)
//pbuf   : 数据指针
//length : 要写入的 半字(16位)数 
void GDFLASH_Write_NoCheck(uint32_t waddr, uint16_t *pbuf, uint16_t length)   
{ 			 		 
		uint16_t i;
		for(i=0;i<length;i++)
		{  
				fmc_halfword_program(waddr, pbuf[i]);
				waddr+=2; //地址增加2,指向下一个半字
		}  
} 

//在FLASH指定位置,写入指定长度的数据(自动擦除)
//该函数往GD32闪存控制器FMC指定位置写入指定长度的数据
//该函数会先检测要写入的页是否是空(全0XFFFF)的?, 如果
//不是, 则先擦除, 如果是, 则直接往页里面写入数据.
//Flash 只能将数据位从1写入0
//数据长度不足一页时，自动写回擦除前的数据
//waddr  : 起始地址 (此地址必须为2的倍数!!)
//pbuf   : 数据指针
//length : 要写入的 半字(16位)数 
void GDFLASH_Write(uint32_t waddr, uint16_t *pbuf, uint16_t length)	
{
    uint32_t secpos;    //扇区地址 
    uint16_t secoff;    //扇区内偏移地址(16位字计算) 
    uint16_t secremain; //扇区内剩余地址(16位字计算) 
    uint16_t i;
    uint32_t offaddr;   //去掉0X08000000后的地址 
	uint16_t FLASH_BUF[FLASH_PAGE_SIZE>>1]; //最多是2K字节
	
	if(waddr<GD32_FLASH_BASE||(waddr>=(GD32_FLASH_BASE+GD32_FLASH_SIZE)))
	{
		  return;           //非法地址
	}
	
	fmc_unlock();			//解锁FLASH
	
	offaddr=waddr-GD32_FLASH_BASE;			//实际偏移地址.
	secpos=offaddr/FLASH_PAGE_SIZE;			//扇区地址  0~127 for GD32F303RBT6
	secoff=(offaddr%FLASH_PAGE_SIZE)>>1;	//在扇区内的偏移(2个字节为基本单位.)
	secremain=(FLASH_PAGE_SIZE>>1)-secoff;	//扇区剩余空间大小   
	if(length<=secremain) secremain=length;	//不大于该扇区范围
	while(1) 
	{	
		GDFLASH_Read(secpos*FLASH_PAGE_SIZE+GD32_FLASH_BASE,FLASH_BUF,FLASH_PAGE_SIZE>>1); //读出整个扇区的内容
		for(i=0;i<secremain;i++)				//校验数据
		{
			if(FLASH_BUF[secoff+i]!=0XFFFF)break;//需要擦除  	  
		}
		if(i<secremain)//需要擦除
		{
			fmc_page_erase(secpos*FLASH_PAGE_SIZE+GD32_FLASH_BASE); //擦除这个扇区
			for(i=0;i<secremain;i++) //复制
			{
				FLASH_BUF[i+secoff]=pbuf[i];	  
			}
			GDFLASH_Write_NoCheck(secpos*FLASH_PAGE_SIZE+GD32_FLASH_BASE,FLASH_BUF,FLASH_PAGE_SIZE>>1);//写入整个扇区  
		}else GDFLASH_Write_NoCheck(waddr,pbuf,secremain);//写已经擦除了的,直接写入扇区剩余区间. 				   
		if(length==secremain) break;//写入结束了
		else //写入未结束
		{
			secpos++;			//页地址增1
			secoff=0;			//偏移位置为0 	 
			pbuf+=secremain;  	//指针偏移
			waddr+=secremain*2;	//写地址偏移(16位数据地址,需要*2)	   
			length-=secremain;	//要写入字节(16位)数递减
			if(length>(FLASH_PAGE_SIZE>>1))secremain=FLASH_PAGE_SIZE>>1;//下一个扇区还是写不完
			else secremain=length;//下一个扇区可以写完了
		}	 
	}	
	fmc_lock();//FLASH上锁
}


//从指定地址开始读出指定长度的数据
//raddr : 起始地址
//pbuf  : 数据指针
//length: 要读取的半字(16位)数,即2个字节的整数倍
void GDFLASH_Read(uint32_t raddr, uint16_t *pbuf, uint16_t length)   	
{
		uint16_t i;
		for(i=0;i<length;i++)
		{
			pbuf[i]=GDFLASH_ReadHalfWord(raddr); //读取2个字节.
			raddr+=2; //偏移2个字节.	
		}
}


// 写升级标志
void fmc_program_specific(uint32_t crc)
{
	//要写入到GD32 FLASH的数组 
	uint16_t updata[3] = {0xAABB, 0xFFFF, 0xFFFF};

	if(crc != 0){
		updata[1] = (uint16_t)((crc >> 16) & 0xFFFF);	//高16位
		updata[2] = (uint16_t)(crc & 0xFFFF);			//低16位
	}

	GDFLASH_Write(IAP_FLAGS_ADDR, (uint16_t *)updata, 3);

}



void fmc_device_data(void)
{ 
	uint16_t FLASH_BUF[FLASH_PAGE_SIZE>>1]={0};
	
	for (int boxid = 1; boxid <= BOX_NUM; boxid++){
		for(int i = 0; i < DEV_CFG_PARAM_LEN; i++){
			FLASH_BUF[(boxid - 1)*DEV_CFG_PARAM_LEN+i] = ESINO.box[boxid].device[i];
		}
	}
	
	GDFLASH_Write(DATA_START_ADDR, (uint16_t *)FLASH_BUF, FLASH_PAGE_SIZE>>1);

}

