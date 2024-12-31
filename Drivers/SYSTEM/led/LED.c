
/************************* 头文件 *************************/

#include "LED.h"
#include "math.h"

/************************* 宏定义 *************************/

/************************ 变量定义 ************************/

/************************ 函数定义 ************************/

// LED IO初始化
void LED_Init(void)
{ // 运行LED初始化
  rcu_periph_clock_enable(RCU_GPIOA);
  gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_0);
  LED_OFF();
  // 指示灯初始化
  gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_4);
  gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_5);
  gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6);
  gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_7);

  gpio_bit_reset(GPIOA, GPIO_PIN_4);
  gpio_bit_reset(GPIOA, GPIO_PIN_5);
  gpio_bit_reset(GPIOA, GPIO_PIN_6);
  gpio_bit_reset(GPIOA, GPIO_PIN_7);

  // 照明灯初始化
  rcu_periph_clock_enable(RCU_GPIOC);
  gpio_init(GPIOC, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_14);
  gpio_bit_reset(GPIOC, GPIO_PIN_14);

  rcu_periph_clock_enable(RCU_GPIOB);
  gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6);
  gpio_bit_reset(GPIOB, GPIO_PIN_6);
}


void gpio_togglepin(uint32_t gpio_periph, uint32_t pin)
{
  uint32_t octl;

  octl = GPIO_OCTL(gpio_periph);

  GPIO_BOP(gpio_periph) = ((octl & pin) << 16u) | (~octl & pin);
}

// 门锁初始化
void DoorLock_Init(void)
{ // 门锁初始化
  rcu_periph_clock_enable(RCU_GPIOB);
  rcu_periph_clock_enable(RCU_GPIOC);

  gpio_init(GPIOC, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_4);
  gpio_init(GPIOC, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_5);
  gpio_bit_reset(GPIOC, GPIO_PIN_4);

  gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_0);
  gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_1);
  gpio_bit_reset(GPIOB, GPIO_PIN_0);
}

// 继电器初始化
void Relay_Init(void)
{

  rcu_periph_clock_enable(RCU_AF);
  gpio_pin_remap_config(GPIO_SWJ_SWDPENABLE_REMAP, ENABLE);

  // 继电器初始化
  rcu_periph_clock_enable(RCU_GPIOC);
  rcu_periph_clock_enable(RCU_GPIOB);
  rcu_periph_clock_enable(RCU_GPIOD);
  gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_4);
  gpio_init(GPIOD, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);
  gpio_bit_reset(GPIOB, GPIO_PIN_4);
  gpio_bit_reset(GPIOD, GPIO_PIN_2);

  // 加热器初始化
  gpio_init(GPIOC, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_12);
  gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_3);
  gpio_bit_reset(GPIOC, GPIO_PIN_12);
  gpio_bit_reset(GPIOB, GPIO_PIN_3);
}

// 温感初始化
void NTC_Init(void)
{
  rcu_periph_clock_enable(RCU_GPIOC);
  gpio_init(GPIOC, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, GPIO_PIN_0);

  rcu_periph_clock_enable(RCU_ADC1); // 使能ADC1时钟

  adc_deinit(ADC1); // 复位ADC1

  // ADC时钟来自APB2,频率为120Mhz
  // 使用6分频,得到APB2/6 = 20Mhz的ADC时钟
  rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV6); // 配置ADC时钟

  adc_mode_config(ADC_MODE_FREE); // ADC独立工作模式

  adc_special_function_config(ADC1, ADC_SCAN_MODE, DISABLE);       // 非扫描模式
  adc_special_function_config(ADC1, ADC_CONTINUOUS_MODE, DISABLE); // 禁止连续模式

  adc_data_alignment_config(ADC1, ADC_DATAALIGN_RIGHT); // 数据右对齐

  adc_external_trigger_config(ADC1, ADC_REGULAR_CHANNEL, ENABLE);                               // 常规序列使能外部触发
  adc_external_trigger_source_config(ADC1, ADC_REGULAR_CHANNEL, ADC0_1_2_EXTTRIG_REGULAR_NONE); // 常规序列使用软件触发

  adc_channel_length_config(ADC1, ADC_REGULAR_CHANNEL, 1); // 规则序列长度，1个转换在规则序列中，也就是只转换规则序列1

  adc_enable(ADC1); // 使能ADC0

  adc_calibration_enable(ADC1); // 使能ADC0校准复位
}

// 获得ADC转换后的结果
// ch:通道值 0~17
// 返回值:转换结果
uint16_t Get_Adc(uint8_t ch)
{
  uint16_t adc_value = 0;

  adc_regular_channel_config(ADC1, 0, ch, ADC_SAMPLETIME_239POINT5); // 配置ADC规则通道组,选择采样时间为239.5周期,提高采样时间可以提高精确度

  adc_software_trigger_enable(ADC1, ADC_REGULAR_CHANNEL); // 软件触发使能，常规序列转换开始

  while (SET != adc_flag_get(ADC1, ADC_FLAG_EOC))
    ; // 等待转换结束

  adc_value = adc_regular_data_read(ADC1); // 读ADC规则组数据寄存器

  return adc_value; // 返回最近一次ADC0的转换结果
}

// 获取通道ch的转换值，取times次,然后平均
// ch:通道编号
// times:获取次数
// 返回值:通道ch的times次转换结果平均值
uint16_t Get_Adc_Average(uint8_t ch, uint8_t times)
{
  uint32_t temp_val = 0;
  uint8_t t;
  for (t = 0; t < times; t++)
  {
    temp_val += Get_Adc(ch); // 获取times次数据
    delay_ms(5);
  }
  return temp_val / times; // 返回平均值
}

int32_t cellNtcTemp(uint16_t dataTempU)
{
  double R_NTC;

  if ((dataTempU > 0) && (dataTempU < 32767))
  {
    R_NTC = (((float)(dataTempU * R_TEMP_MEAS_BAT)) / ((float)(32767 - dataTempU)));
    float Temperature = (float)((100 * ((BETA_NTC_BAT) * 298.15) /
                                 (((BETA_NTC_BAT) + (298.15 * log((double)((double)R_NTC / R_TEMP_MEAS_BAT)))))) -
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

int32_t Get_NTC_Temp(void)
{
  uint16_t adcx;
  float voltage;
  adcx = Get_Adc_Average(10, 20);
  voltage = (float)adcx * (3.3 / 4096);
  return cellNtcTemp(voltage * 10000);
}
