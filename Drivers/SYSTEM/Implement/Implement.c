
#include "Implement.h"

/************************ 变量定义 ************************/
Master_DataType ESINO;



/************************ 函数声明 **********/
void System_Init(void)
{
	//nvic_vector_table_set(NVIC_VECTTAB_FLASH,0x8003000); //设置A区向量表起始位置 ,boot中已经偏移了
	//__enable_irq();
	delay_init(120);
	Clock_Remap_Config();
	LED_Init();
	DoorLock_Init();
	Relay_Init();
	Box_Init();
	Addr_key_init();
	NTC_Init();
	TIM3_Int_Init(1000-1,12000-1);    //100ms
}

void Box_Control_Handler(int boxid, uint8_t box_status)
{
	switch (box_status)
	{
		//空闲状态，主控每次发送一次查询给BMS/充电器，model都会置为空闲，下一轮状态机循环就进入空闲，然后判断串口有没有接收到数据，然后解析
		case sys_idle:
			Box_Receive_Handle(boxid);
			Data_Handler(boxid);
			break;
		// ============================================= BMS电池查询状态 =====================================================
		case tower_28id:
			//读取铁塔28ID信息
			Search_BatInfo(boxid, tower_28id);
			break;

		case tower_26id:
			//读取铁塔26ID信息
			Search_BatInfo(boxid, tower_26id);
			break;

		case tower_analog:
			//读取铁塔模拟量信息
			Search_BatInfo(boxid, tower_analog);
			break;

		case tower_state:
			//读取铁塔开关量信息
			Search_BatInfo(boxid, tower_state);
			break;
		
		case sm_analog:
			//读取四美模拟量信息
			Search_BatInfo(boxid, sm_analog);
			break;

		case sm_cell:
			//读取四美电芯电压
			Search_BatInfo(boxid, sm_cell);
			break;

		// ============================================== 充电器控制状态 ======================================================	
		case nt_hard:
			//宁泰硬件开始充电
			NTCharge_Hardware_Handler(boxid, NT_TRUE_ON);
			break;

		case nt_soft:
			//宁泰软件开始充电
			NTCharge_Software_Handler(boxid, NT_TRUE_ON);
			break;
		
		case zy_charger_on:
			//振源开启充电器
			ZYCharge_Handler(boxid, zy_charger_on);
			break; 
		
		case zy_charger_check:
			//振源查询电压电流
			ZYCharge_Handler(boxid, zy_charger_check);
			break;
		
		case zy_charger_control:
			//振源设置充电电压电流
			ZYCharge_Handler(boxid, zy_charger_control);
			break;
		
		case hx_charger1_on:
			//浩鑫单通道开启充电器
			HX1Charge_Handler(boxid, hx_charger1_on);
			break; 
		
		case hx_charger1_check:
			//浩鑫单通道查询电压电流
			HX1Charge_Handler(boxid, hx_charger1_check);
			break;
		
		case hx_charger2_on:
			//浩鑫双通道开始充电
			HX2Charge_Handler(boxid, hx_charger2_on);
			break;
		
		case hx_charger2_check:
			//浩鑫双通道查询电压电流
			HX2Charge_Handler(boxid, hx_charger2_check);
			break;
		
		case charge_off:
			//停止充电
			switch(ESINO.box[boxid].charger_model)
			{
				case charger_NT:
				case charger_XX:
				case charger_HX1:
					NTCharge_Hardware_Handler(boxid, NT_TRUE_OFF);
					break;
				
				case charger_ZY:
					ZYCharge_Handler(boxid, charge_off);
					break;
				
				case charger_HX2:
					HX2Charge_Handler(boxid, charge_off);
					break;
				
				default:
					Recheck_Charge_Model_OnSendCmd(boxid);
					break;
			}
			
			break;
		
		default:

			break;
	}
}


void init_data(void)
{
	ESINO.addr = BOX_ADDRESS;							
	ESINO.rs485_addr = ESINO.addr;
//	ESINO.can_tx_addr = (BOX_SEND_CAN_START_EXID | (ESINO.addr << 8));
//	ESINO.can_rx_addr = (BOX_RECEIVE_CAN_START_EXID | ESINO.addr);
	//485 从站地址 = (拨码基地址 << 1) + 仓口号
	for (int boxid = 1; boxid <= BOX_NUM; boxid++)
	{
		ESINO.box[boxid].addr = (ESINO.addr << 1) + boxid;
		ESINO.box[boxid].rs485_addr = ESINO.box[boxid].addr;
		ESINO.box[boxid].can_tx_addr = (BOX_SEND_CAN_START_EXID | (ESINO.box[boxid].addr << 8));
		ESINO.box[boxid].can_rx_addr = (BOX_RECEIVE_CAN_START_EXID | ESINO.box[boxid].addr);

		
		
		for(int i = 0; i < DEV_CFG_PARAM_LEN; i++){
			ESINO.box[boxid].device[i] = GDFLASH_ReadHalfWord(DATA_START_ADDR+(boxid-1)*(DEV_CFG_PARAM_LEN<<1)+(i<<1));
		}
		

		if(ESINO.box[boxid].device[0] > 1)
		{
			ESINO.box[boxid].device[0] = 0;
		}

		if(ESINO.box[boxid].device[1] >= 0xF0)
		{
			ESINO.box[boxid].device[1] = tower;
		}
	
		if(ESINO.box[boxid].device[2] >= 0xF0)
		{
			ESINO.box[boxid].device[2] = 0;
		}

		if ((ESINO.box[boxid].device[49] <= 0) || (ESINO.box[boxid].device[49] > 100)){
			ESINO.box[boxid].device[49] = 80;
		}
		

		//查询AB仓版本信息， 是发给主控的仓状态数据，初始化时写入
		ESINO.box[boxid].send_data[0] = WCFH;
		ESINO.box[boxid].send_data[1] = ESINO.box[boxid].rs485_addr;
		ESINO.box[boxid].send_data[2] = POLL_COMMS;
		ESINO.box[boxid].send_data[3] = (SEND_LEN)>>8;
		ESINO.box[boxid].send_data[4] = (SEND_LEN)&0xFF;
		ESINO.box[boxid].send_data[8] = ESINO.box[boxid].device[0];
		ESINO.box[boxid].send_data[9] = 0x00;
		ESINO.box[boxid].send_data[10] = ESINO.box[boxid].device[1];
		ESINO.box[boxid].send_data[13] = CLIENT_CODE;
		ESINO.box[boxid].send_data[14] = VER_SOFE & 0xFF;
		//ESINO.box[boxid].send_data[15] = (VER_HARD >> 8) & 0xFF;
		ESINO.box[boxid].send_data[16] = VER_HARD & 0xFF;

		//控制命令的回复数据
		ESINO.box[boxid].reply_data[0] = WCFH;
		ESINO.box[boxid].reply_data[1] = ESINO.box[boxid].rs485_addr;	
		ESINO.box[boxid].reply_data[3] = 0X00;
		ESINO.box[boxid].reply_data[4] = 0X01;
		//开启充电器
		Charge_Open(boxid);
		
	}
	usart_1_init(115200);			//和主控通信
	usart_0_2_init(9600);			//和仓通信
	//CAN0_Init();
	TIM1_Int_Init(10-1,12000-1); 
	
	if((ESINO.box[A_BOX].device[1] == 0x03) && (ESINO.box[B_BOX].device[1] == 0x03)){
		TIM2_Int_Init(4000-1,12000-1);
	}else{
		TIM2_Int_Init(3000-1,12000-1);
	}


}


void Implement(void)
{	
	while (1)
	{
			// uint8_t data [] = "hello word";
  			// RS485_Sendbox_0_Data(data, sizeof(data));
		//执行 1A、2B 仓状态机
		for (int boxid = 1; boxid <= BOX_NUM; boxid++)
		{
			Box_Control_Handler(boxid, ESINO.box[boxid].model);
			
		}
		TIM1_1ms_Handler(); 			//1ms定时任务（状态上报、GPIO消抖）
		TIM2_300ms_Handler(); 			// 300ms定时任务（充电策略、LED、BMS轮询）
		FWDGT_Feed(); 					//喂狗
	} 
}


