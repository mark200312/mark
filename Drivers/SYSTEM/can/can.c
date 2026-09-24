#include "can.h"

can_trasnmit_message_struct can_tx_message;
can_receive_message_struct  can_rx_message;
CanRxBuffer canRxBuffer = {{0,{0}}, 0,0};	

void CAN0_Init(void)
{
	/* enable can clock */
    rcu_periph_clock_enable(RCU_CAN0);
    rcu_periph_clock_enable(RCU_GPIOB);
	gpio_pin_remap_config(GPIO_CAN_PARTIAL_REMAP, ENABLE); // 重映射
    
    /* configure CAN0 GPIO, CAN0_TX(PB9) and CAN0_RX(PB8) */
    gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);
    
    gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_8);
	
    can_parameter_struct can_parameter;
    can_filter_parameter_struct can_filter;
    /* initialize CAN structures */
    can_struct_para_init(CAN_INIT_STRUCT, &can_parameter);
    can_struct_para_init(CAN_FILTER_STRUCT, &can_filter);
    /* CAN寄存器初始化 */
    can_deinit(CAN0);
    
    /* CAN基本参数配置 */
    can_parameter.time_triggered = DISABLE;         /* 禁用时间触发模式 */
    can_parameter.auto_bus_off_recovery = ENABLE;   /* 使能自动总线关闭恢复 */
    can_parameter.auto_wake_up = DISABLE;           /* 禁用自动唤醒 */
    can_parameter.auto_retrans = ENABLE;            /* 使能自动重传 */
    can_parameter.rec_fifo_overwrite = DISABLE;     /* 禁用FIFO溢出覆盖 */
    can_parameter.trans_fifo_order = DISABLE;       /* 禁用发送FIFO优先级 */
    can_parameter.working_mode = CAN_NORMAL_MODE;   /* 正常模式 */
	
	/* 波特率配置 - (PCLK1=60MHz) */
	// 公式：波特率 = 时钟频率 / (BRP × (1 + TS1 + TS2))
	can_parameter.resync_jump_width = CAN_BT_SJW_1TQ;  	/* 重新同步跳跃宽度 = 1个时间量子 */
    can_parameter.time_segment_1 = CAN_BT_BS1_14TQ;		/* TS1时间段1 = 14个时间量子 */
    can_parameter.time_segment_2 = CAN_BT_BS2_5TQ;     	/* TS2时间段2 = 5个时间量子 */
    can_parameter.prescaler = 24;                    	/* BRP预分频器 = 24 */
	
    can_init(CAN0, &can_parameter);

    /* initialize filter */
    /* CAN0 filter number */
    can_filter.filter_number = 0;

    /* initialize filter */    
    can_filter.filter_mode = CAN_FILTERMODE_MASK;
    can_filter.filter_bits = CAN_FILTERBITS_32BIT;
    can_filter.filter_list_high = 0x0000;
    can_filter.filter_list_low = 0x0000;
    can_filter.filter_mask_high = 0x0000;
    can_filter.filter_mask_low = 0x0000;  
    can_filter.filter_fifo_number = CAN_FIFO0;
    can_filter.filter_enable = ENABLE;
    can_filter_init(&can_filter);
	
	/* configure CAN0 NVIC */
    nvic_irq_enable(USBD_LP_CAN0_RX0_IRQn,0,4);
	can_interrupt_enable(CAN0, CAN_INT_RFNE0);
	can_flag_clear(CAN0, CAN_INT_RFNE0);
	
	can_tx_message.tx_sfid = 0x00;
	can_tx_message.tx_efid = 0x09000030;
    can_tx_message.tx_ft = CAN_FT_DATA;
    can_tx_message.tx_ff = CAN_FF_EXTENDED;
    can_tx_message.tx_dlen = 8;
}


/*
	CAN出错--重启CAN
*/
void CAN0_Error(void)
{
	if(	can_flag_get(CAN0, CAN_FLAG_MTE2) != RESET ||
		can_flag_get(CAN0, CAN_FLAG_MTE0) != RESET ||
		can_flag_get(CAN0, CAN_FLAG_MTE1) != RESET || 
		can_flag_get(CAN0, CAN_FLAG_PERR) != RESET ||
		can_flag_get(CAN0, CAN_FLAG_WERR) != RESET)
	{
		can_flag_clear(CAN0, CAN_FLAG_MTE0);
		can_flag_clear(CAN0, CAN_FLAG_MTE1);
		can_flag_clear(CAN0, CAN_FLAG_MTE2);
		can_flag_clear(CAN0, CAN_FLAG_PERR);
		can_flag_clear(CAN0, CAN_FLAG_WERR);
		can_wakeup(CAN0);
		CAN0_Init();
	}
}

void CAN0_SendMaster_Data(uint32_t efid, void *buf, uint8_t len)
{
	uint16_t can_timeout_cnt = 0; // 简单超时计数器
	
	CAN0_Error();
	
	can_tx_message.tx_efid = efid;
		
	for(uint8_t j = 0; j < len; ){
		
		for(uint8_t i = 0; (i < can_tx_message.tx_dlen) && (j < len); i++, j++){
			
			can_tx_message.tx_data[i] = ((char *)buf)[j];
		}
		// transmit message 
		uint8_t transmit_mailbox = can_message_transmit(CAN0, &can_tx_message);
		while(CAN_TRANSMIT_OK != can_transmit_states(CAN0, transmit_mailbox)){
			delay_us(WAIT_US);
			if (++can_timeout_cnt >= MAX_TIMEOUT) {
				goto CAN_SEND_EXIT; 
			}
		}can_timeout_cnt = 0;
		//can_tx_message.tx_efid += CAN_EXID_ADD_1;
		
	}
	CAN_SEND_EXIT:
	
	return;
}


void USBD_LP_CAN0_RX0_IRQHandler(void)
{
    /* check the receive message */
    can_message_receive(CAN0, CAN_FIFO0, &can_rx_message);

	for (int boxid = 1; boxid <= BOX_NUM; boxid++)
    {
        if((can_rx_message.rx_efid != NULL) && (CAN_FF_EXTENDED == can_rx_message.rx_ff) && (8 >= can_rx_message.rx_dlen) && (0 != can_rx_message.rx_dlen)){	
			CanRxPush(&canRxBuffer, can_rx_message.rx_efid, can_rx_message.rx_data, can_rx_message.rx_dlen);
        }
    } 


	
}

// 向环形缓冲区中添加元素
void CanRxPush(CanRxBuffer *cb, uint32_t efid, void *rxdata, uint8_t len)
{
	if (cb == NULL){
		return;
	}
	cb -> write++;
    cb -> buffer[cb -> write].efid = efid;
    for(uint8_t i = 0; i < len; i++){
        cb -> buffer[cb -> write].data[i] = ((char *)rxdata)[i];
    }
}


// 跳到下个读取位置
void CanRxPop(CanRxBuffer *cb)
{
	if(cb == NULL){
		return;
	}else if((cb->buffer[cb->read].efid == NULL) && (cb->read == cb->write)){
		return;
	}
    cb -> buffer[cb -> read].efid = 0;
    for(uint8_t i = 0; i < 8; i++){
        cb -> buffer[cb -> read].data[i] = 0x00;
    }
	cb -> read++;
}
/*
// 处理can控制指令
void CAN_Data_Hardler(void)
{
	
	// 处理发送仓的情况
	static uint16_t i;
	

	for (int boxid = 1; boxid <= BOX_NUM; boxid++)
    {
		switch(canRxBuffer.buffer[canRxBuffer.read].efid)
		{
			case ESINO.box[boxid].can_rx_addr:
				
				break;
			
			case 2:
				
				break;
			
			case 3:
				
				break;
			
			case 4:
				
				break;
			
			default:
				break;
		
		}
		
		
		
		
		
		
	}




}

*/






