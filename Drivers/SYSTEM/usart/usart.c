
#include "usart.h"


/* MDK下需要重定义fputc函数, printf函数最终会通过调用fputc输出字符串到串口 */
int fputc(int ch, FILE *f)
{
	gpio_bit_set(GPIOA, GPIO_PIN_1);

	usart_data_transmit(USART1, (uint8_t)ch);

	while (RESET == usart_flag_get(USART1, USART_FLAG_TC))


	gpio_bit_reset(GPIOA, GPIO_PIN_1);

	return ch;
}

/******************************************************************************************/
uint8_t rxbufferMaster[DATA_LEN] = {0};
uint8_t tempbuffer[DATA_LEN] = {0};
CircularBuffer rxCircularMaster = {{0},0,0};

volatile uint8_t rxcountMaster = 0;
volatile uint8_t RS485_MasterData= 0;
uint8_t tempcount = 0;


// 串口02初始化函数
// bound: 波特率, 根据自己需要设置波特率值
void usart_0_2_init(uint32_t bound)
{

	rcu_periph_clock_enable(RCU_GPIOA);  // 使能GPIOA时钟
	rcu_periph_clock_enable(RCU_AF);     // 使能复用时钟
	rcu_periph_clock_enable(RCU_USART0); // 使能串口时钟

	// 配置TX的GPIO
	gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);

	// 配置RX的GPIO
	gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_10);

	// 配置USART的参数
	usart_deinit(USART0);                                 // RCU配置恢复默认值
	usart_baudrate_set(USART0, bound);                    // 设置波特率
	usart_stop_bit_set(USART0, USART_STB_1BIT);           // 一个停止位
	usart_word_length_set(USART0, USART_WL_8BIT);         // 字长为8位数据格式
	usart_parity_config(USART0, USART_PM_NONE);           // 无奇偶校验位
	usart_receive_config(USART0, USART_RECEIVE_ENABLE);   // 使能接收
	usart_transmit_config(USART0, USART_TRANSMIT_ENABLE); // 使能发送
	usart_interrupt_enable(USART0, USART_INT_RBNE);       // 使能接收缓冲区非空中断
	usart_interrupt_enable(USART0, USART_INT_IDLE);       // 使能空闲中断
	// 配置NVIC，并设置中断优先级
	nvic_irq_enable(USART0_IRQn, 0, 2); // 抢占优先级0，子优先级2

	// 使能串口
	usart_enable(USART0);

	gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_11);
	gpio_bit_reset(GPIOA, GPIO_PIN_11);

	// 使能GPIO时钟和复用时钟
	rcu_periph_clock_enable(RCU_USART2);
	rcu_periph_clock_enable(RCU_GPIOC);
	gpio_pin_remap_config(GPIO_USART2_PARTIAL_REMAP, ENABLE); // 重映射

	// 配置TX的GPIO
	gpio_init(GPIOC, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_10);

	// 配置RX的GPIO
	gpio_init(GPIOC, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_11);

	// 配置USART的参数
	usart_deinit(USART2);                                 // RCU配置恢复默认值
	usart_baudrate_set(USART2, bound);                    // 设置波特率
	usart_stop_bit_set(USART2, USART_STB_1BIT);           // 一个停止位
	usart_word_length_set(USART2, USART_WL_8BIT);         // 字长为8位数据格式
	usart_parity_config(USART2, USART_PM_NONE);           // 无奇偶校验位
	usart_receive_config(USART2, USART_RECEIVE_ENABLE);   // 使能接收
	usart_transmit_config(USART2, USART_TRANSMIT_ENABLE); // 使能发送
	usart_interrupt_enable(USART2, USART_INT_RBNE);       // 使能接收缓冲区非空中断
	usart_interrupt_enable(USART2, USART_INT_IDLE);       // 使能空闲中断
	// 配置NVIC，并设置中断优先级
	nvic_irq_enable(USART2_IRQn, 0, 3); // 抢占优先级0，子优先级3

	// 使能串口
	usart_enable(USART2);

	gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_15);

	gpio_bit_reset(GPIOA, GPIO_PIN_15);
}


// 串口1初始化函数
// bound: 波特率, 根据自己需要设置波特率值
void usart_1_init(uint32_t bound)
{
	rcu_periph_clock_enable(RCU_USART1); // 使能串口时钟
	
	// 配置TX的GPIO
	gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);

	// 配置RX的GPIO
	gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_3);

	// 配置USART的参数
	usart_deinit(USART1);                                 // RCU配置恢复默认值
	usart_baudrate_set(USART1, bound);                    // 设置波特率
	usart_stop_bit_set(USART1, USART_STB_1BIT);           // 一个停止位
	usart_word_length_set(USART1, USART_WL_8BIT);         // 字长为8位数据格式
	usart_parity_config(USART1, USART_PM_NONE);           // 无奇偶校验位
	usart_receive_config(USART1, USART_RECEIVE_ENABLE);   // 使能接收
	usart_transmit_config(USART1, USART_TRANSMIT_ENABLE); // 使能发送
	usart_interrupt_enable(USART1, USART_INT_RBNE);       // 使能接收缓冲区非空中断
	usart_interrupt_enable(USART1, USART_INT_IDLE);       // 使能空闲中断
	// 配置NVIC，并设置中断优先级
	nvic_irq_enable(USART1_IRQn, 0, 1); // 抢占优先级0，子优先级1
	// 使能串口
	usart_enable(USART1);

	gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_1);

	gpio_bit_reset(GPIOA, GPIO_PIN_1);
	
	clear_rxbufferMaster();
}

void USART1_IRQHandler(void)
{
	if ((RESET != usart_interrupt_flag_get(USART1, USART_INT_FLAG_RBNE)) &&
		(RESET != usart_flag_get(USART1, USART_FLAG_RBNE))) // 接收到数据
	{
		rxbufferMaster[rxcountMaster++] = usart_data_receive(USART1);
			
		usart_interrupt_flag_clear(USART1, USART_INT_FLAG_RBNE); // 清中断标志
	}
	if (RESET != usart_interrupt_flag_get(USART1, USART_INT_FLAG_IDLE))
	{
		usart_interrupt_flag_clear(USART1, USART_INT_FLAG_IDLE);
		usart_data_receive(USART1); // 清除接收完成标志位 

		RS485_MasterData = SET;
	}
}


// 向环形缓冲区中添加元素
void Rs485Push(CircularBuffer *cb, uint8_t *rxdata, uint8_t len) {


	if (cb == NULL || rxdata == NULL || len > 12 || len <= RX_DATA_LEN){
		
		return;
		
	}
	uint16_t size = ((rxdata[3] << 8) | rxdata[4]);
    
    if (size != 1 && size != 5) {
        return;
    }
	

	if ((cb->write + 12) >= DATA_LEN) {

		cb->write = 0; 
	}


	for (uint8_t i = 0; i < len; cb->write++, i++)
	{
		cb->buffer[cb->write] = rxdata[i];
	}

}

// 处理下个读取位置
void Rs485Pop(CircularBuffer *cb) {
	
	if(cb == NULL){
		return;
	}else if((cb->buffer[cb->read] != MCFH) && (cb->read == cb->write)){
		return;
	}else if((cb->buffer[cb->read] != MCFH) && (cb->read != cb->write)){

        while (cb->read != cb->write) {
            cb->buffer[cb->read++] = 0x00;

            if (cb->buffer[cb->read] == MCFH) {
                return; 
            }
        }
		return;
	}

    uint8_t  read_pos = (((cb->read + 4) >= DATA_LEN) ? 0 : cb->read);
	
	uint16_t len = ((cb->buffer[read_pos+3]<<8) | cb->buffer[read_pos+4]) + RX_DATA_LEN; 
	
	for (uint16_t i = 0; i < len; cb->read++, i++)
	{
		cb->buffer[(cb->read)] = 0x00;
	}

	if ((cb->read + 12) >= DATA_LEN){
		
		cb->read = 0;
	}

}

// 处理接收到的主控数据
void Serial_Receive_Handle(void)
{
	
	for(uint8_t i = 0; i<rxcountMaster; i++)
	{

		if((rxbufferMaster[i] == MCFH) 
		&& ( ((rxbufferMaster[i+1] == GLOBAL_CMD) && (rxbufferMaster[i+2] == BOX_CFG_CMD))
		||   ((rxbufferMaster[i+1] == ESINO.box[A_BOX].rs485_addr) && (rxbufferMaster[i+2] != BOX_CONTROL_CMD))
		||   ((rxbufferMaster[i+1] == ESINO.box[B_BOX].rs485_addr) && (rxbufferMaster[i+2] != BOX_CONTROL_CMD))
		|| 	 ((rxbufferMaster[i+1] == ESINO.rs485_addr) && (rxbufferMaster[i+2] == BOX_CONTROL_CMD))))
		{
			clear_tempbuffer();
			tempbuffer[tempcount++] = rxbufferMaster[i];
			i++;
			tempbuffer[tempcount++] = rxbufferMaster[i];  

		}
		else if((tempbuffer[0] == MCFH) 
		&& ((tempbuffer[1] == ESINO.box[A_BOX].rs485_addr) 
		||  (tempbuffer[1] == ESINO.box[B_BOX].rs485_addr) 
		||  (tempbuffer[1] == ESINO.rs485_addr)
		||	(tempbuffer[1] == GLOBAL_CMD)))
		{
			if(tempcount < 5)
			{
				tempbuffer[tempcount++] = rxbufferMaster[i];  
			}
			else if(tempcount < ((tempbuffer[3] << 8) + tempbuffer[4] + RX_DATA_LEN))
			{
				tempbuffer[tempcount++] = rxbufferMaster[i]; 

			}
			
			if((tempcount == ((tempbuffer[3] << 8) + tempbuffer[4] + RX_DATA_LEN))
			&& (crc_true == Crc_Function(check_crc16, tempbuffer, tempcount-TAIL_LEN)))
			{
				Rs485Push(&rxCircularMaster, tempbuffer, tempcount); 
				clear_tempbuffer();
			}
			else if(tempcount == ((tempbuffer[3] << 8) + tempbuffer[4] + RX_DATA_LEN))
			{
				clear_tempbuffer();
			}

		}

	}	  

}
//清理
void clear_rxbufferMaster(void) {									//	USART1中断接收的原始字节

    memset(rxbufferMaster, 0, rxcountMaster+1); 
    rxcountMaster = 0;
    RS485_MasterData = data_null;
}

void clear_tempbuffer(void) {										//	临时缓存区,正在拼装的一帧数据		

    memset(tempbuffer, 0, tempcount+1);
    tempcount = 0;
}

void clear_rxCircularMaster(void) {									//	环形缓存区,已经校验成功、等待执行的完整帧
    memset(rxCircularMaster.buffer, 0, DATA_LEN);
    rxCircularMaster.write = 0;
	rxCircularMaster.read = 0;
}


void USART2_IRQHandler(void)
{
	if ((RESET != usart_interrupt_flag_get(USART2, USART_INT_FLAG_RBNE)) &&
		(RESET != usart_flag_get(USART2, USART_FLAG_RBNE))) // 接收到数据
	{
		ESINO.box[A_BOX].rxbuff[ESINO.box[A_BOX].rxcount++] = usart_data_receive(USART2); 
		
		usart_interrupt_flag_clear(USART2, USART_INT_FLAG_RBNE); // 清中断标志
	}
	if (RESET != usart_interrupt_flag_get(USART2, USART_INT_FLAG_IDLE))
	{
		usart_interrupt_flag_clear(USART2, USART_INT_FLAG_IDLE);
		
		usart_data_receive(USART2); /* 清除接收完成标志位 */

		ESINO.box[A_BOX].rxflag = SET;

	}
}

void USART0_IRQHandler(void)
{
	if ((RESET != usart_interrupt_flag_get(USART0, USART_INT_FLAG_RBNE)) &&
		(RESET != usart_flag_get(USART0, USART_FLAG_RBNE))) // 接收到数据
	{
		ESINO.box[B_BOX].rxbuff[ESINO.box[B_BOX].rxcount++] = usart_data_receive(USART0); 

		usart_interrupt_flag_clear(USART0, USART_INT_FLAG_RBNE); // 清中断标志
	}
	if (RESET != usart_interrupt_flag_get(USART0, USART_INT_FLAG_IDLE))
	{
		usart_interrupt_flag_clear(USART0, USART_INT_FLAG_IDLE);
		
		usart_data_receive(USART0); /* 清除接收完成标志位 */

		ESINO.box[B_BOX].rxflag = SET;
	}
}


// 处理仓控接收到的数据(仓和BMS/充电模块的485通信)
void Box_Receive_Handle(int boxid)	
{
	if (SET != ESINO.box[boxid].rxflag) return;									//只有串口收到一帧完整数据时才处理,处理完后立刻清空 rxflag
	else{ESINO.box[boxid].rxflag = data_null;}
	
	if(crc_true == Crc_Function(check_crc16, ESINO.box[boxid].rxbuff, ESINO.box[boxid].rxcount)){
		if((ESINO.box[boxid].rxbuff[0] == TOWER_ADDR) && (ESINO.box[boxid].rxbuff[1] == READ_REGISTER) && 
			((ESINO.box[boxid].rxbuff[2] == TOWER_28BT) || (ESINO.box[boxid].rxbuff[2] == TOWER_26BT))){
			ESINO.box[boxid].rxflag = tower_id;
		}
		else if((ESINO.box[boxid].rxbuff[0] == TOWER_ADDR) && (ESINO.box[boxid].rxbuff[1] == READ_REGISTER) && 
			(ESINO.box[boxid].rxbuff[2] == TOWER_ANALOG1_LEN || ESINO.box[boxid].rxbuff[2] == TOWER_ANALOG3_LEN )){
			ESINO.box[boxid].rxflag = tower_analog;
		}
		else if((ESINO.box[boxid].rxbuff[1] == READ_SWITCH_STATE) && (ESINO.box[boxid].rxbuff[2] == TOWER_STATE_LEN)){
			ESINO.box[boxid].rxflag = tower_state;
		}
		else if((ESINO.box[boxid].rxbuff[1] == HX1_CHARGE_REGS) && (ESINO.box[boxid].rxbuff[2] == HX1_CHARGE_LEN)){
			ESINO.box[boxid].rxflag = hx_charger1_check;
		}
		else if(((ESINO.box[boxid].rxbuff[1] == HX1_OFF_REGS) && (ESINO.box[boxid].rxbuff[3] == HX1_OFF_LEN))
			|| ((ESINO.box[boxid].rxbuff[1] == HX1_SETOUT_REGS) && (ESINO.box[boxid].rxbuff[5] == HX1_SETOUT_LEN))){
			ESINO.box[boxid].rxflag = hx_charger1_control;
		}
		else if((ESINO.box[boxid].rxbuff[1] == HX2_CHARGE_REGS) && (ESINO.box[boxid].rxbuff[2] == HX2_CHARGE_LEN)){
			ESINO.box[boxid].rxflag = hx_charger2_check;
		}
		else if((ESINO.box[boxid].rxbuff[2] == HX2_FIXED_REGS) && (ESINO.box[boxid].rxbuff[3] == HX2_FIXED_LEN)){
			ESINO.box[boxid].rxflag = hx_charger2_control;
		}
		else if((ESINO.box[boxid].rxbuff[1] == ZY_CHECK_REGS) && (ESINO.box[boxid].rxbuff[2] == ZY_CHECK_LEN)){
			ESINO.box[boxid].rxflag = zy_charger_check;
		}
		else if((ESINO.box[boxid].rxbuff[1] == ZY_CONTROL_REGS) 
			&& ((ESINO.box[boxid].rxbuff[2] == ZY_CHARGE_REGS)|| (ESINO.box[boxid].rxbuff[2] == ZY_NOFF_REGS))){
			ESINO.box[boxid].rxflag = zy_charger_control;
		}
		else if((ESINO.box[boxid].rxbuff[1] == ZY_CHECK_REGS) && (ESINO.box[boxid].rxbuff[2] == ZY_INFO_LEN)){
			ESINO.box[boxid].rxflag = zy_charger_info;
		}
		else if((ESINO.box[boxid].rxbuff[1] == HX_INFO_REGS) && (ESINO.box[boxid].rxbuff[2] == HX_INFO_LEN)){
			ESINO.box[boxid].rxflag = hx_charger_info;
		}
		
	}else if(crc_true == Crc_Function(check_bcc_xor, ESINO.box[boxid].rxbuff, ESINO.box[boxid].rxcount)){
		if(ESINO.box[boxid].rxbuff[1] == NT_SOFT_RX_COMMAND){
			ESINO.box[boxid].rxflag = nt_soft;
		}
		else if(ESINO.box[boxid].rxbuff[1] == NT_HARD_RX_COMMAND){
			ESINO.box[boxid].rxflag = nt_hard;
		}

	}else if(crc_true == Crc_Function(check_sm, ESINO.box[boxid].rxbuff, ESINO.box[boxid].rxcount)){
		if(ESINO.box[boxid].rxbuff[0] == SM_FRAME_HEADER && ESINO.box[boxid].rxbuff[1] == SM_ANALOG_REGS && ESINO.box[boxid].rxbuff[ESINO.box[boxid].rxcount-1] == SM_TAIL_HEADER){
			ESINO.box[boxid].rxflag = sm_analog;
		}
		else if(ESINO.box[boxid].rxbuff[0] == SM_FRAME_HEADER && ESINO.box[boxid].rxbuff[1] == SM_CELL_REGS && ESINO.box[boxid].rxbuff[ESINO.box[boxid].rxcount-1] == SM_TAIL_HEADER){
			ESINO.box[boxid].rxflag = sm_cell;
		}

	}


}


void Clear_Rxbuffer_Box(int boxid) {
    memset(ESINO.box[boxid].rxbuff, 0, ESINO.box[boxid].rxcount);
    ESINO.box[boxid].rxcount = 0;
    ESINO.box[boxid].rxflag = data_null;
}
 // 发送数据
int RS485_Sendbox_0_Data(const void *buf, const uint8_t len)
{
	uint16_t uart_timeout_cnt = 0;
	
	gpio_bit_set(GPIOA, GPIO_PIN_1);				// 485发送使能

	for (uint8_t i = 0; i < len; i++)
	{
		while (RESET == usart_flag_get(USART1, USART_FLAG_TBE)){
			delay_us(WAIT_US);
			if (++uart_timeout_cnt >= MAX_TIMEOUT) {
				goto UART_SEND_EXIT;
			}
		}uart_timeout_cnt = 0;
		usart_data_transmit(USART1, ((char *)buf)[i]);
		while (RESET == usart_flag_get(USART1, USART_FLAG_TC)){
			delay_us(WAIT_US);
			if (++uart_timeout_cnt >= MAX_TIMEOUT) {

				goto UART_SEND_EXIT; 
			}
		}uart_timeout_cnt = 0;
	}
	
	Rs485Pop(&rxCircularMaster);
	UART_SEND_EXIT:
	gpio_bit_reset(GPIOA, GPIO_PIN_1);				// 485接收使能

	return 0;
}		

int RS485_Sendbox_1_Data(const void *buf, const uint8_t len)
{
	uint16_t uart_timeout_cnt = 0;
	
	gpio_bit_set(GPIOA, GPIO_PIN_15);
	
	Clear_Rxbuffer_Box(A_BOX);

	for (uint8_t i = 0; i < len; i++)
	{
		while (RESET == usart_flag_get(USART2, USART_FLAG_TBE)){
			delay_us(WAIT_US);
			if (++uart_timeout_cnt >= MAX_TIMEOUT) {
				goto UART_SEND_EXIT;
			}
		}uart_timeout_cnt = 0;
		
		usart_data_transmit(USART2, ((char *)buf)[i]);
		while (RESET == usart_flag_get(USART2, USART_FLAG_TC)){
			delay_us(WAIT_US);
			if (++uart_timeout_cnt >= MAX_TIMEOUT) {
				goto UART_SEND_EXIT;
			}
		}uart_timeout_cnt = 0;
	}
	
	UART_SEND_EXIT:
	gpio_bit_reset(GPIOA, GPIO_PIN_15); 
	ESINO.box[A_BOX].model = sys_idle;

	return 0;
}

int RS485_Sendbox_2_Data(const void *buf, const uint8_t len)
{
	uint16_t uart_timeout_cnt = 0;
	
	gpio_bit_set(GPIOA, GPIO_PIN_11);
	
	Clear_Rxbuffer_Box(B_BOX);

	for (uint8_t i = 0; i < len; i++)
	{
		while (RESET == usart_flag_get(USART0, USART_FLAG_TBE)){
			delay_us(WAIT_US);
			if (++uart_timeout_cnt >= MAX_TIMEOUT) {
				goto UART_SEND_EXIT;
			}
		}uart_timeout_cnt = 0;
		
		usart_data_transmit(USART0, ((char *)buf)[i]);
		while (RESET == usart_flag_get(USART0, USART_FLAG_TC)){
			delay_us(WAIT_US);
			if (++uart_timeout_cnt >= MAX_TIMEOUT) {
				goto UART_SEND_EXIT;
			}
		}uart_timeout_cnt = 0;
	}
	UART_SEND_EXIT:
	gpio_bit_reset(GPIOA, GPIO_PIN_11);
	ESINO.box[B_BOX].model = sys_idle;

	return 0;
}

// 选择发送数据的仓
int Send_Box_Data(const int boxid, const void *buf, const uint8_t len)
{
	switch (boxid)
	{
		case 0:RS485_Sendbox_0_Data(buf, len);break;
		case 1:RS485_Sendbox_1_Data(buf, len);break;
		case 2:RS485_Sendbox_2_Data(buf, len);break;
		default:break;
	}
	return 0;
}

//解析回复主控数据
void Reply_MasterData(void)
{
	static uint8_t door_open_count = 0;
	static uint16_t count = 0;

	for (int boxid = 1; boxid <= BOX_NUM; boxid++)
	{
		switch(rxCircularMaster.buffer[(rxCircularMaster.read)+2])
		{
			case POLL_COMMS://基本轮询通讯功能码
				if((ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1])
				&& (RXCMD_LEN_1					== rxCircularMaster.buffer[(rxCircularMaster.read)+4])
				&& (0x00						== rxCircularMaster.buffer[(rxCircularMaster.read)+5])){
					
					
					Crc_Function(get_crc16, ESINO.box[boxid].send_data, PREFIX_LEN+SEND_LEN);

					Send_Box_Data(MAST_BOX, ESINO.box[boxid].send_data, PREFIX_LEN+SEND_LEN+CRC16_LEN+TAIL_LEN);
					
					ESINO.rs485_txflag = RESET;
					
				}else if(ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]){

					Rs485Pop(&rxCircularMaster); 
					
				}
				break;

			case CONTROL_DOOR://控制门
				ESINO.box[boxid].reply_data[2] = CONTROL_DOOR;
			
			
				if((ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) 
				&& (RXCMD_LEN_1					== rxCircularMaster.buffer[(rxCircularMaster.read)+4])
				&& (DOOR_OPEN 					== rxCircularMaster.buffer[(rxCircularMaster.read)+5]))
				{
					if((count%DOOR_OPERATE_PERIOD) < HALF_DOOR_PERIOD){
						door_open_count = 0;
						Door_Open(boxid);
					}else if((count%DOOR_OPERATE_PERIOD) >= HALF_DOOR_PERIOD){
						Door_Close(boxid);
					}
					
					
					if (door_open_count >= DEBOUNCE_DETECT){

						count = 0;
						
						Door_Close(boxid);
						Light_Open(boxid);
						ESINO.box[boxid].reply_data[5] = REPLY_OK;
						ESINO.box[boxid].charge_flag = charge_off;
						ESINO.box[boxid].send_data[5] &= (~0x40);
						Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

						Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);
					}
					else if ((SET == Door_State(boxid)) && (SET == Door_Exist(boxid)))
					{
						door_open_count++;
					}
					
					if (++count >= OPEN_DOOR_TIMEOUT)
					{
						count = 0;
						
						Door_Close(boxid);
						ESINO.box[boxid].reply_data[5] = REPLY_ERROR;

						Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

						Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);
					}
				}else if(ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) {
					ESINO.box[boxid].reply_data[5] = REPLY_ERROR;

					Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);
				}
				break;

			case DISABLE_BOX://禁用仓
				ESINO.box[boxid].reply_data[2] = DISABLE_BOX;
				
				if((ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) 
				&& (RXCMD_LEN_1					== rxCircularMaster.buffer[(rxCircularMaster.read)+4])
				&& (UNDISABLE == rxCircularMaster.buffer[(rxCircularMaster.read)+5]))
				{
					ESINO.box[boxid].led_mode = disable_cloose;
					
					ESINO.box[boxid].reply_data[5] = REPLY_OK;

					Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);
				}
				else if((ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) 
				&& (RXCMD_LEN_1		   				 == rxCircularMaster.buffer[(rxCircularMaster.read)+4])
				&& (DISABLE == rxCircularMaster.buffer[(rxCircularMaster.read)+5]))
				{
					ESINO.box[boxid].led_mode = disable_open;
					
					ESINO.box[boxid].reply_data[5] = REPLY_OK;

					Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);
				}else if(ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) {
					
					ESINO.box[boxid].reply_data[5] = REPLY_ERROR;

					Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);
				}
				break;

			case CHARGE_SWITCH://充电器开关
				if((ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) 
				&& (RXCMD_LEN_5					== rxCircularMaster.buffer[(rxCircularMaster.read)+4])
				&& (0X00 						!= rxCircularMaster.buffer[(rxCircularMaster.read)+5])
				&& (CHARGE_OPEN 				== rxCircularMaster.buffer[(rxCircularMaster.read)+9])
				&& (RESET == Door_Exist(boxid)) && (ESINO.box[boxid].device[1] != blind))//门关闭且不是盲充，软件版充电
				{
					ESINO.box[boxid].charge_flag = charge_on;
					
					Charge_Open(boxid);
					ESINO.box[boxid].charge_data[0] = rxCircularMaster.buffer[(rxCircularMaster.read)+5];
					ESINO.box[boxid].charge_data[1] = rxCircularMaster.buffer[(rxCircularMaster.read)+6];
					ESINO.box[boxid].charge_data[2] = rxCircularMaster.buffer[(rxCircularMaster.read)+7];
					ESINO.box[boxid].charge_data[3] = rxCircularMaster.buffer[(rxCircularMaster.read)+8];

					//ESINO.box[boxid].reply_data[5] = REPLY_OK;

					//Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					//Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);
				}
				else if((ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) 
				&& (RXCMD_LEN_5						 == rxCircularMaster.buffer[(rxCircularMaster.read)+4])
				&& (CHARGE_OPEN 					 == rxCircularMaster.buffer[(rxCircularMaster.read)+9])
				&& ((0X00 							 == rxCircularMaster.buffer[(rxCircularMaster.read)+5])
				|| (blind == ESINO.box[boxid].device[1]))
				&& ((RESET == Door_Exist(boxid)) && (ESINO.box[boxid].device[2] == 0)))//门关闭，硬件版充电
				{
					ESINO.box[boxid].charge_flag = nt_hard;
					
					Charge_Open(boxid);
					
					if(ESINO.box[boxid].device[1] == blind){
						// 电池信息
						ESINO.box[boxid].charge_mode = nt_hard;
						ESINO.box[boxid].nt_hard_data[0] = rxCircularMaster.buffer[(rxCircularMaster.read)+5];
						ESINO.box[boxid].nt_hard_data[1] = rxCircularMaster.buffer[(rxCircularMaster.read)+6];
						ESINO.box[boxid].nt_hard_data[2] = rxCircularMaster.buffer[(rxCircularMaster.read)+7];
						ESINO.box[boxid].nt_hard_data[3] = rxCircularMaster.buffer[(rxCircularMaster.read)+8];
					}

				}
				else if((ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) 
				&& (RXCMD_LEN_5						  == rxCircularMaster.buffer[(rxCircularMaster.read)+4])
				&& (CHARGE_CLOSE 					  == rxCircularMaster.buffer[(rxCircularMaster.read)+9])){
					
					//停止充电 
					Charge_Close(boxid);
					ESINO.box[boxid].charge_flag = charge_off;
					
					
					//ESINO.box[boxid].reply_data[5] = REPLY_OK;

					//Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					//Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);
				}
				if(ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) {
					Rs485Pop(&rxCircularMaster);
				}
				break;

			case HEATER_SWITCH://加热器开关
				ESINO.box[boxid].reply_data[2] = HEATER_SWITCH;
				
				if((ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) 
				&& (RXCMD_LEN_1					== rxCircularMaster.buffer[(rxCircularMaster.read)+4])
				&& (HEATER_OPEN 				== rxCircularMaster.buffer[(rxCircularMaster.read)+5]))
				{
					Heater_Open(boxid);
					ESINO.box[boxid].reply_data[5] = REPLY_OK;

					Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);
				}else if((ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) 
				&& (RXCMD_LEN_1						 == rxCircularMaster.buffer[(rxCircularMaster.read)+4])
				&& (HEATER_CLOSE					 == rxCircularMaster.buffer[(rxCircularMaster.read)+5]))
				{
					Heater_Close(boxid);
					ESINO.box[boxid].reply_data[5] = REPLY_OK;

					Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);
				}else if(ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) {
					ESINO.box[boxid].reply_data[5] = REPLY_ERROR;

					Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);
				}
				break;
				
			case THRESHOLD_CMD://换电阈值设置
				ESINO.box[boxid].reply_data[2] = THRESHOLD_CMD;
			
				if((ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) 
				&& (RXCMD_LEN_1			    	== rxCircularMaster.buffer[(rxCircularMaster.read)+4])
				&& (rxCircularMaster.buffer[(rxCircularMaster.read)+5] <= 100))
				{
					ESINO.box[boxid].reply_data[5] = REPLY_OK;
					ESINO.box[boxid].device[49] = rxCircularMaster.buffer[(rxCircularMaster.read)+5];

					Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN);
				}
				else if(ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1])
				{
					ESINO.box[boxid].reply_data[5] = REPLY_ERROR;

					Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN);
					
				}
				break;
				
			case FAN_CMD://风扇指令
				ESINO.box[boxid].reply_data[2] = FAN_CMD;
				
				if((ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) 
				&& (RXCMD_LEN_1			    	== rxCircularMaster.buffer[(rxCircularMaster.read)+4])
				&& (FAN_TURNON 					== rxCircularMaster.buffer[(rxCircularMaster.read)+5])){

					Fan_Open(boxid);
					ESINO.box[boxid].reply_data[5] = REPLY_OK;

					Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);

				}else if((ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) 
				&& (RXCMD_LEN_1				  		  == rxCircularMaster.buffer[(rxCircularMaster.read)+4])
				&& (FAN_TURNOFF 					  == rxCircularMaster.buffer[(rxCircularMaster.read)+5])){

					Fan_Close(boxid);
					ESINO.box[boxid].reply_data[5] = REPLY_OK;

					Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);

				}else if(ESINO.box[boxid].rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) {
					ESINO.box[boxid].reply_data[5] = REPLY_ERROR;

					Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);

					Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);
				}
				break;
				
			case BOX_CFG_CMD://配置仓控信息
				if((GLOBAL_CMD  != rxCircularMaster.buffer[(rxCircularMaster.read)+1]) 
				&& (RXCMD_LEN_5 != rxCircularMaster.buffer[(rxCircularMaster.read)+4])){
					Rs485Pop(&rxCircularMaster);
					break;
				}
				
				for (int boxid = 1; boxid <= BOX_NUM; boxid++) {
					ESINO.box[boxid].device[0] = rxCircularMaster.buffer[(rxCircularMaster.read)+5];
					ESINO.box[boxid].device[1] = rxCircularMaster.buffer[(rxCircularMaster.read)+6];
					ESINO.box[boxid].device[2] = rxCircularMaster.buffer[(rxCircularMaster.read)+7];
					
				}
				
				fmc_device_data();
				
				Rs485Pop(&rxCircularMaster);
				break;

			case BOX_CONTROL_CMD://仓控指令（升级指令）
				ESINO.box[boxid].reply_data[1] = ESINO.rs485_addr;
				ESINO.box[boxid].reply_data[2] = BOX_CONTROL_CMD;

				if((ESINO.rs485_addr == rxCircularMaster.buffer[(rxCircularMaster.read)+1]) 
				&& (RXCMD_LEN_1 		   == rxCircularMaster.buffer[(rxCircularMaster.read)+4])
				&& (UPDATA_NO_CRC32_FLAG   == rxCircularMaster.buffer[(rxCircularMaster.read)+5])){


					ESINO.box[boxid].reply_data[5] = REPLY_OK;

					Crc_Function(get_crc16, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN);
			
					Send_Box_Data(MAST_BOX, ESINO.box[boxid].reply_data, PREFIX_LEN+REPLY_1BYTE_LEN+CRC16_LEN+TAIL_LEN);
					
					fmc_program_specific(0U); // 写升级标志

					NVIC_SystemReset();

				}
				ESINO.box[boxid].reply_data[1] = ESINO.box[boxid].rs485_addr;
				Rs485Pop(&rxCircularMaster); 
				break;

			default:
				//非正常功能码
				//rxCircularMaster.buffer[rxCircularMaster.read] = 0;
				Rs485Pop(&rxCircularMaster); // 处理下个读取位置
				break;
		}
	}

	static uint8_t delay_1ms = 0;

	if ((RS485_MasterData == SET) && (++delay_1ms >= DELAY_485_SEND))
	{
		delay_1ms = 0;
		
		RS485_MasterData = RESET;

		Serial_Receive_Handle();

		clear_rxbufferMaster(); 
	}
}












