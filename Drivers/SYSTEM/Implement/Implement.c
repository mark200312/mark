
#include "Implement.h"

/************************ 变量定义 ************************/
extern uint8_t RS485_MasterData;
extern uint8_t RS485_BOX1Data;
extern uint8_t RS485_BOX2Data;
extern uint8_t rxbufferBOX1[];
extern uint8_t rxbufferBOX2[];
extern uint8_t rxbufferMaster[];
extern uint8_t rxcountBOX1;
extern uint8_t rxcountBOX2;
extern uint8_t rxcountMaster;
int32_t temp = -30;

/************************ 函数声明 **********/
void Addr_key_init(void)
{
	rcu_periph_clock_enable(RCU_GPIOB);
	gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_13);

	gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_12);

	gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_11);

	gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
}
uint8_t get_addr(void)
{	
	 uint8_t addr = 0x00 ;
	if (gpio_input_bit_get(GPIOB, GPIO_PIN_10) == SET)
	{
		addr &= ~(0x01 << 3);
	}
	else
	{
		addr |= (0x01 << 3);
	}
	if (gpio_input_bit_get(GPIOB, GPIO_PIN_11) == SET)
	{
		addr &= ~(0x01 << 2);
	}
	else
	{
		addr |= (0x01 << 2);
	}

	if (gpio_input_bit_get(GPIOB, GPIO_PIN_12) == SET)
	{
		addr &= ~(0x01 << 1);
	}
	else
	{
		addr |= (0x01 << 1);
	}

	if (gpio_input_bit_get(GPIOB, GPIO_PIN_13) == SET)
	{
		addr &= ~(0x01 << 0);
	}
	else
	{
		addr |= (0x01 << 0);
	}
	
	return addr;
}

void System_Init(void)
{
	nvic_vector_table_set(NVIC_VECTTAB_FLASH,0x8003000); //设置向量表起始位置 
	delay_init(120);
	LED_Init();
	DoorLock_Init();
	usart_init(9600);
	Relay_Init();
	Addr_key_init();
	NTC_Init();
	TIM3_Int_Init(5000-1,12000-1);            //设置10Khz的计数频率，计数5000次为500ms
}





//要写入到GD32 FLASH的数组 
const uint16_t TEXT_Buffer[] = {0xBBBB};

#define TEXT_LENTH sizeof(TEXT_Buffer)   //数组长度 

//要写入的数组大小必须是2的整数倍, 如果不是的话, 强制对齐到2的整数倍 
#define SIZE    TEXT_LENTH / 2 + ((TEXT_LENTH % 2) ? 1 : 0)

#define FLASH_SAVE_ADDR     0x0803F800   //设置FLASH 保存地址(必须为偶数，且其值要大于本代码所占用FLASH的大小 + 0X08000000) 

void Implement(void)
{
	uint16_t datatemp[SIZE];
	 
	// delay_ms(10000);
	LED_OFF();
	// Relay_A_ON();
	// Heater_B_OFF();
//	uint8_t RS485[] = {0x00, 0x0A, 0x00, 0x3C, 0x14, 0x11, 0x01, 0x32};		 // 三元锂17
//	uint8_t RS485_BOX1[] = {0x00, 0x0A, 0x00, 0x3C, 0x14, 0x14, 0x00, 0x36}; // 铁锂20
//	uint8_t RS485_BOX2[] = {0x00, 0x0A, 0xAA, 0x3C, 0x14, 0x14, 0x00, 0x9C}; // 关机
	
	while (1)
	{


		temp = Get_NTC_Temp();

		if (get_addr() == 0x00)
		{
	
	//	GDFLASH_Write(FLASH_SAVE_ADDR, (uint16_t *)TEXT_Buffer, SIZE);
			
			
		}
//			GDFLASH_Read(FLASH_SAVE_ADDR, (uint16_t *)datatemp, SIZE);  
			
				gpio_bit_reset(GPIOC, GPIO_PIN_14);
			gpio_bit_reset(GPIOA, GPIO_PIN_4);
			gpio_bit_set(GPIOA, GPIO_PIN_5);
			delay_ms(1500);
			gpio_bit_reset(GPIOA, GPIO_PIN_5);
			gpio_bit_set(GPIOA, GPIO_PIN_4);
			gpio_bit_reset(GPIOC, GPIO_PIN_14);
			delay_ms(1500);
			
		
		


		// gpio_bit_reset(GPIOA,  GPIO_PIN_8);
		// delay_ms(2000);
		// gpio_bit_set(GPIOA,  GPIO_PIN_8);

		/*

				 if (RS485_MasterData==1  )
				 {
					//LED_ON();
					uint8_t RS[]={0xAA,0xAA,0xAA,0xAA};
					RS485_MasterData=0;
					RS485_Send_MasterData(RS,4);


				 }


				 if (RS485_BOX1Data==1  ){
					LED_ON();
					 uint8_t RS[]={0x33,0x33,0x33,0x33};
					 RS485_SendBox_1_Data(RS,4);
					 RS485_BOX1Data=0;
				 }

				 if (RS485_BOX2Data==1  ){
					 uint8_t RS[]={0x55,0x55,0x55,0x55};
					 RS485_BOX2Data=0;
					 RS485_SendBox_2_Data(RS,4);
				 }


		*/

		/*

		if (gpio_input_bit_get(GPIOC, GPIO_PIN_5) == RESET)
		{
			gpio_bit_reset(GPIOC, GPIO_PIN_14);
			gpio_bit_reset(GPIOA, GPIO_PIN_4);
			gpio_bit_set(GPIOA, GPIO_PIN_5);
		}
		if (gpio_input_bit_get(GPIOC, GPIO_PIN_5) != RESET)
		{
			gpio_bit_set(GPIOC, GPIO_PIN_14);
			gpio_bit_set(GPIOA, GPIO_PIN_4);
			gpio_bit_reset(GPIOA, GPIO_PIN_5);
		}
		if (get_addr() == 0x00 && gpio_input_bit_get(GPIOC, GPIO_PIN_5) == RESET)
		{
			LED_ON();
			gpio_bit_set(GPIOC, GPIO_PIN_4);
			delay_ms(50);

			gpio_bit_reset(GPIOC, GPIO_PIN_4);
			LED_OFF();
		} */



	




















	}
}
