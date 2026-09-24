
/************************* 头文件 *************************/

#include "bsp.h"


/************************ 函数定义 ************************/
void Clock_Remap_Config(void)
{
	rcu_periph_clock_enable(RCU_AF);
	gpio_pin_remap_config(GPIO_SWJ_SWDPENABLE_REMAP, ENABLE);

	rcu_periph_clock_enable(RCU_GPIOA);
	rcu_periph_clock_enable(RCU_GPIOB);
	rcu_periph_clock_enable(RCU_GPIOC);
	rcu_periph_clock_enable(RCU_GPIOD);
}
void Addr_key_init(void)
{
	gpio_init(ADDR1_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, ADDR1_PIN);

	gpio_init(ADDR2_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, ADDR2_PIN);

	gpio_init(ADDR3_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, ADDR3_PIN);
	
	gpio_init(ADDR4_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, ADDR4_PIN);
}
uint8_t get_addr(void)
{	
	uint8_t addr = 0x00;
	
	addr = !gpio_input_bit_get(ADDR1_GPIO_PORT, ADDR1_PIN)    |
		   !gpio_input_bit_get(ADDR2_GPIO_PORT, ADDR2_PIN)<<1 |
		   !gpio_input_bit_get(ADDR3_GPIO_PORT, ADDR3_PIN)<<2 |
           !gpio_input_bit_get(ADDR4_GPIO_PORT, ADDR4_PIN)<<3;
	
	return addr;
}


// LED IO初始化
void LED_Init(void)
{ 
	gpio_init(LED_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, LED_PIN);
	gpio_bit_reset(LED_GPIO_PORT, LED_PIN);
	gpio_init(RED_A_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, RED_A_PIN);
	gpio_init(GREEN_A_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GREEN_A_PIN);
	gpio_init(RED_B_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, RED_B_PIN);
	gpio_init(GREEN_B_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GREEN_B_PIN);

	gpio_bit_reset(RED_A_GPIO_PORT, RED_A_PIN);
	gpio_bit_reset(GREEN_A_GPIO_PORT, GREEN_A_PIN);
	gpio_bit_reset(RED_B_GPIO_PORT, RED_B_PIN);
	gpio_bit_reset(GREEN_B_GPIO_PORT, GREEN_B_PIN);

	gpio_init(LIGHT_A_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, LIGHT_A_PIN);
	gpio_bit_reset(LIGHT_A_GPIO_PORT, LIGHT_A_PIN);

	gpio_init(LIGHT_B_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, LIGHT_B_PIN);
	gpio_bit_reset(LIGHT_B_GPIO_PORT, LIGHT_B_PIN);
}


void gpio_togglePIN(uint32_t gpio_periph, uint32_t pin)
{
	uint32_t octl;

	octl = GPIO_OCTL(gpio_periph);

	GPIO_BOP(gpio_periph) = ((octl & pin) << 16u) | (~octl & pin);
}

// 门锁初始化
void DoorLock_Init(void)
{ 
	gpio_init(DOOR_A_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, DOOR_A_PIN);
	gpio_init(BMSK_A_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, BMSK_A_PIN);
	gpio_init(BMSEN_A_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, BMSEN_A_PIN);
	gpio_init(EXIST_A_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, EXIST_A_PIN);
	gpio_bit_reset(DOOR_A_GPIO_PORT, DOOR_A_PIN);

	gpio_init(DOOR_B_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, DOOR_B_PIN);
	gpio_init(BMSK_B_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, BMSK_B_PIN);
	gpio_init(BMSEN_B_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, BMSEN_B_PIN);
	gpio_init(EXIST_B_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, EXIST_B_PIN);
	gpio_bit_reset(DOOR_B_GPIO_PORT, DOOR_B_PIN);
}

// 继电器初始化
void Relay_Init(void)
{
	gpio_init(RELAY_A_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, RELAY_A_PIN);
	gpio_init(RELAY_B_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, RELAY_B_PIN);
	gpio_bit_reset(RELAY_A_GPIO_PORT, RELAY_A_PIN);
	gpio_bit_reset(RELAY_B_GPIO_PORT, RELAY_B_PIN);


	gpio_init(HEATER_A_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, HEATER_A_PIN);
	gpio_init(HEATER_B_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, HEATER_B_PIN);
	gpio_bit_reset(HEATER_A_GPIO_PORT, HEATER_A_PIN);
	gpio_bit_reset(HEATER_B_GPIO_PORT, HEATER_B_PIN);
}



//仓的初始化
void Box_Init(void)
{
	gpio_init(FAN_A_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, FAN_A_PIN);
	gpio_init(SMOKE_A_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, SMOKE_A_PIN);
	gpio_bit_reset(FAN_A_GPIO_PORT, FAN_A_PIN);
	
	
	gpio_init(FAN_B_GPIO_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, FAN_B_PIN);
	gpio_init(SMOKE_B_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, SMOKE_B_PIN);
	gpio_bit_reset(FAN_B_GPIO_PORT, FAN_B_PIN);
	

	gpio_init(RESV_A1_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, RESV_A1_PIN);
	gpio_init(RESV_A2_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, RESV_A2_PIN);
	gpio_init(RESV_B1_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, RESV_B1_PIN);
	gpio_init(RESV_B2_GPIO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, RESV_B2_PIN);
}

///////////////////////////////仓装置状态的读取///////////////////////////////

//门开启状态
uint8_t Door_State(int boxid)
{
	switch(boxid) 
    {
        case 1: return DOOR_A_STATE();break; 
        case 2: return DOOR_B_STATE();break;
        default: break;
    } 
    return RESET;
}



// set为开门，reset为关门
FlagStatus Door_Exist(int boxid)
{
    switch(boxid) 
    {
        case 1: 
			if(ESINO.box[boxid].device[0] == 1){
				return !DOOR_A_EXIST();
			}else{
				return DOOR_A_EXIST();
			}
			break; 
        case 2: 
            if(ESINO.box[boxid].device[0] == 1){
                return !DOOR_B_EXIST();
            }else{
                return DOOR_B_EXIST();
            }
			break; 
        default: 
			break;
    } 
    return RESET;
}

FlagStatus Bms_State(int boxid)
{
    switch(boxid) 
    {
        case 1: return RESV_A1();break; 
        case 2: return RESV_B1();break;
        default: break;
    } 
    return RESET;
}

FlagStatus Relay_State(int boxid)
{
    switch(boxid) 
    {
        case 1: return RELAY_A_STATE();break; 
        case 2: return RELAY_B_STATE();break; 
        default: break;
    } 
    return RESET;
}

FlagStatus Heater_State(int boxid)
{
    switch(boxid) 
    {
        case 1: return HEATER_A_STATE();break; 
        case 2: return HEATER_B_STATE();break; 
        default: break;
    } 
    return RESET;
}

// set为有烟雾，reset为无烟雾
FlagStatus Smoke_State(int boxid)
{
    switch(boxid) 
    {
        case 1: return SMOKE_A();break; 
        case 2: return SMOKE_B();break; 
        default: break;
    } 
    return RESET;
}

FlagStatus Light_State(int boxid)
{
    switch(boxid) 
    {
        case 1: return LIGHT_A();break; 
        case 2: return LIGHT_B();break; 
        default: break;
    } 
    return RESET;
}

FlagStatus Fan_State(int boxid)
{
    switch(boxid) 
    {
        case 1: return FAN_A();break; 
        case 2: return FAN_B();break; 
        default: break;
    } 
    return RESET;
}

/////////////////////////////////仓装置的控制/////////////////////////////////
void Door_Open(int boxid)
{
    switch(boxid) 
    {
        case 1: DOOR_A_ON();break; 
        case 2: DOOR_B_ON();break; 
        default: break;
    } 
    return;
}

void Door_Close(int boxid)
{
    switch(boxid) 
    {
        case 1: DOOR_A_OFF();break; 
        case 2: DOOR_B_OFF();break; 
        default: break;
    } 
    return;
}

void Charge_Open(int boxid)
{
    switch(boxid) 
    {
        case 1: RELAY_A_ON();break; 
        case 2: RELAY_B_ON();break; 
        default: break;
    } 
    return;
}

void Charge_Close(int boxid)
{
    switch(boxid) 
    {
        case 1: RELAY_A_OFF();break; 
        case 2: RELAY_B_OFF();break; 
        default: break;
    } 
    return;
}

void Heater_Open(int boxid)
{
    switch(boxid) 
    {
        case 1: HEATER_A_ON();break; 
        case 2: HEATER_B_ON();break; 
        default: break;
    } 
    return;
}

void Heater_Close(int boxid)
{
    switch(boxid) 
    {
        case 1: HEATER_A_OFF();break; 
        case 2: HEATER_B_OFF();break; 
        default: break;
    } 
    return;
}

void RED_Open(int boxid)
{
    switch(boxid) 
    {
        case 1: RED_A_ON();break; 
        case 2: RED_B_ON();break; 
		default: break;
    } 
    return;
}

void RED_Close(int boxid)
{
    switch(boxid) 
    {
        case 1: RED_A_OFF();break; 
        case 2: RED_B_OFF();break; 
		default: break;
    } 
    return;
}

void GREEN_Open(int boxid)
{
    switch(boxid) 
    {
        case 1: GREEN_A_ON();break; 
        case 2: GREEN_B_ON();break; 
		default: break;
    } 
    return;
}

void GREEN_Close(int boxid)
{
    switch(boxid) 
    {
        case 1: GREEN_A_OFF();break; 
        case 2: GREEN_B_OFF();break; 
		default: break;
    } 
    return;
}

void RED_Toggle(int boxid)
{
    switch(boxid) 
    {
        case 1: RED_A_TOGGLE();break; 
        case 2: RED_B_TOGGLE();break; 
		default: break;
    } 
    return;
}

void GREEN_Toggle(int boxid)
{	
    switch(boxid) 
    {
        case 1: GREEN_A_TOGGLE();break; 
        case 2: GREEN_B_TOGGLE();break; 
		default: break;
    } 
    return;
}	

void RED_to_GREEN(int boxid)
{
    switch(boxid) 
    {
        case 1: RED_A_GREEN();break; 
        case 2: RED_B_GREEN();break; 
		default: break;
    } 
    return;
}

void GREEN_to_RED(int boxid)
{
    switch(boxid) 
    {
        case 1: GREEN_A_RED();break; 
        case 2: GREEN_B_RED();break; 
		default: break;
    } 
    return;
}

void Light_Open(int boxid)
{
    switch(boxid) 
    {
        case 1: LIGHT_A_ON();break; 
        case 2: LIGHT_B_ON();break; 
		default: break;
	} 
    return;
}

void Light_Close(int boxid)
{
    switch(boxid) 
    {
        case 1: LIGHT_A_OFF();break; 
        case 2: LIGHT_B_OFF();break; 
		default: break;
    } 
    return;
}

void Fan_Open(int boxid)
{
    switch(boxid) 
    {
        case 1: FAN_A_ON();break; 
        case 2: FAN_B_ON();break; 
		default: break;
    } 
    return;
}

void Fan_Close(int boxid)
{
    switch(boxid) 
    {
        case 1: FAN_A_OFF();break; 
		case 2: FAN_B_OFF();break; 
		default: break;
    } 
	return;
}

///////////////////////////////ADC+DMA采集温度///////////////////////////////
void TIM0_PWM_Init(void)
{
	// enable TIMER0 clock 
    rcu_periph_clock_enable(RCU_TIMER0);
	
	timer_oc_parameter_struct timer_ocintpara;
    timer_parameter_struct timer_initpara;

    // TIMER0 configuration 
    timer_initpara.prescaler         = 8399;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = 9999;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER0, &timer_initpara);

    // CH0 configuration in PWM mode0 
    timer_channel_output_struct_para_init(&timer_ocintpara);
    timer_ocintpara.ocpolarity  = TIMER_OC_POLARITY_HIGH;
    timer_ocintpara.outputstate = TIMER_CCX_ENABLE;
    timer_channel_output_config(TIMER0, TIMER_CH_0, &timer_ocintpara);

    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_0, 3999);
    timer_channel_output_mode_config(TIMER0, TIMER_CH_0, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_0, TIMER_OC_SHADOW_DISABLE);

    // TIMER0 primary output enable 
    timer_primary_output_config(TIMER0, ENABLE);
    // auto-reload preload enable 
    timer_auto_reload_shadow_enable(TIMER0); 
    
    // enable TIMER0 
    timer_enable(TIMER0);
}

void DMA0_Init(void)
{
	// enable DMA clock 
    rcu_periph_clock_enable(RCU_DMA0);
	
	// ADC_DMA_channel configuration 
    dma_parameter_struct dma_data_parameter;
    
    // ADC_DMA_channel deinit 
    dma_deinit(DMA0, DMA_CH0);
    
    // initialize DMA single data mode 
    dma_data_parameter.periph_addr = (uint32_t)(&ADC_RDATA(ADC0));
    dma_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_data_parameter.memory_addr = (uint32_t)(ESINO.adc_value);
    dma_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_data_parameter.periph_width = DMA_PERIPHERAL_WIDTH_32BIT;
    dma_data_parameter.memory_width = DMA_MEMORY_WIDTH_32BIT;
    dma_data_parameter.direction = DMA_PERIPHERAL_TO_MEMORY;
    dma_data_parameter.number = 3;
    dma_data_parameter.priority = DMA_PRIORITY_HIGH;  
    dma_init(DMA0, DMA_CH0, &dma_data_parameter);
  
    dma_circulation_enable(DMA0, DMA_CH0);
  
    // enable DMA channel 
    dma_channel_enable(DMA0, DMA_CH0);
}


// 温感初始化
void NTC_Init(void)
{
	TIM0_PWM_Init();
	
	DMA0_Init();
	
	
	gpio_init(NTC_A_GPIO_PORT, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, NTC_A_PIN);
	gpio_init(NTC_B_GPIO_PORT, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, NTC_B_PIN);
	
	// enable ADC0 clock 
    rcu_periph_clock_enable(RCU_ADC0);
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV6);
	
	// configure the ADC sync mode 
    adc_mode_config(ADC_DAUL_REGULAL_FOLLOWUP_FAST);  
    // ADC scan mode function enable 
    adc_special_function_config(ADC0, ADC_SCAN_MODE, ENABLE);
    // ADC data alignment config 
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);

    // ADC channel length config 
    adc_channel_length_config(ADC0, ADC_REGULAR_CHANNEL,3);
    // ADC regular channel config 
    adc_regular_channel_config(ADC0, 1, ADC_CHANNEL_10, ADC_SAMPLETIME_239POINT5);
    adc_regular_channel_config(ADC0, 2, ADC_CHANNEL_15, ADC_SAMPLETIME_239POINT5);
  
    // ADC external trigger enable 
    adc_external_trigger_config(ADC0, ADC_REGULAR_CHANNEL, ENABLE);
    // ADC trigger config 
    adc_external_trigger_source_config(ADC0, ADC_REGULAR_CHANNEL, ADC0_1_EXTTRIG_REGULAR_T0_CH0);
   
    // enable ADC interface 
    adc_enable(ADC0);
    delay_ms(1);    
    // ADC calibration and reset calibration 
    adc_calibration_enable(ADC0);    
    // ADC DMA function enable 
    adc_dma_mode_enable(ADC0);

}

int16_t cellNtcTemp(uint16_t dataTempU)
{
	double R_NTC;

	if ((dataTempU > 0) && (dataTempU < 32767))
	{
	R_NTC = (((float)(dataTempU * R_TEMP_MEAS_BAT)) / ((float)(32767 - dataTempU)));
	float Temperature = (float)((100 * ((BETA_NTC_BOX) * 298.15) /
								 (((BETA_NTC_BOX) + (298.15 * log((double)((double)R_NTC / R_TEMP_MEAS_BAT)))))) -
								27315);

	if (Temperature > 10000)
	{
		return 10000;
	}

	if (Temperature < (-3000))
	{
		return -3000;
	}

		return Temperature;
	}

	if (dataTempU >= 32767)
	{
		return -3000;
	}

	return 10000;
}

// 得到NTC温度
int16_t Get_NTC_Temp(uint16_t adcx)
{
	int16_t temp;
	float voltage;

	voltage = (float)adcx * (3.3 / 4096);
	temp = cellNtcTemp(voltage * 10000);

	if((temp&0xF000) == 0xF000)
	{
		temp = ~temp;
		temp += 1;
		temp = (100-(temp/100))*100;
	}
	else
	{
		 temp = ((temp/100)+100)*100;
	}
	return temp;
}