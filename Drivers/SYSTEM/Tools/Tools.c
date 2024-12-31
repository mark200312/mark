

#include "Tools.h"

/************************* 宏定义 *************************/

/************************ 变量定义 ************************/

/************************ 函数定义 ************************/

void FWDGT_Init(uint8_t prer, uint16_t rlr)
{

    fwdgt_write_enable();

    fwdgt_config(rlr, prer);

    fwdgt_counter_reload();

    fwdgt_enable();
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
    rcu_periph_clock_enable(RCU_TIMER3); // 使能TIMER2的时钟

    // 复位TIMER2
    timer_deinit(TIMER3);                    // 复位TIMER2
    timer_struct_para_init(&timer_initpara); // 初始化timer_initpara为默认值

    // 配置TIMER2
    timer_initpara.prescaler = psc;                     // 设置预分频值
    timer_initpara.counterdirection = TIMER_COUNTER_UP; // 设置向上计数模式
    timer_initpara.period = arr;                        // 设置自动重装载值
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;    // 设置时钟分频因子
    timer_init(TIMER3, &timer_initpara);                // 根据参数初始化定时器

    // 使能定时器及其中断
    timer_interrupt_enable(TIMER3, TIMER_INT_UP); // 使能定时器的更新中断
    nvic_irq_enable(TIMER3_IRQn, 1, 3);           // 配置NVIC设置优先级，抢占优先级1，响应优先级3
    timer_enable(TIMER3);

    FWDGT_Init(FWDGT_PSC_DIV64, 625); // 初始化看门狗，1s溢出
}

void TIMER3_IRQHandler(void)
{
    if (timer_interrupt_flag_get(TIMER3, TIMER_INT_FLAG_UP) == SET) // 判断定时器更新中断是否发生
    {
        FWDGT_Feed();                                          // 喂狗
        LED0_TOGGLE();                                         // LED1翻转
        timer_interrupt_flag_clear(TIMER3, TIMER_INT_FLAG_UP); // 清除定时器更新中断标志
    }
}

// 计算Modbus RTU CRC校验值
uint16_t crc_modbus_RTU(const uint8_t *data, uint16_t length)
{
    uint16_t crc = 0xFFFF;
    uint16_t i;
    uint8_t j;
    for (i = 0; i < length; ++i)
    {
        crc ^= data[i];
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

void check_bits(unsigned char byte1, unsigned char byte2, bool bits[16])
{
  

      // 将两个字节合并成一个 16 位的整数
    unsigned short combined = ((unsigned short)byte1 << 8) | byte2;

    // 从高位到低位检查每一位
    for (int i = 0; i < 16; i++)
    {
        // 使用掩码检查每一位，明确类型
        bits[i] = (bool)((combined >> (15 - i)) & 1); // 明确将结果转换为 bool 类型
    }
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
//数据长度不足一页时，自动写回擦除前的数据
//waddr  : 起始地址 (此地址必须为2的倍数!!)
//pbuf   : 数据指针
//length : 要写入的 半字(16位)数 
uint16_t FLASH_BUF[FLASH_PAGE_SIZE/2]; //最多是2K字节
void GDFLASH_Write(uint32_t waddr, uint16_t *pbuf, uint16_t length)	
{
    uint32_t secpos;    //扇区地址 
    uint16_t secoff;    //扇区内偏移地址(16位字计算) 
    uint16_t secremain; //扇区内剩余地址(16位字计算) 
    uint16_t i;
    uint32_t offaddr;   //去掉0X08000000后的地址 
	
		if(waddr<GD32_FLASH_BASE||(waddr>=(GD32_FLASH_BASE+GD32_FLASH_SIZE)))
		{
			  return;           //非法地址
		}
		
		fmc_unlock();					//解锁FLASH
		
		offaddr=waddr-GD32_FLASH_BASE;		    //实际偏移地址.
		secpos=offaddr/FLASH_PAGE_SIZE;			  //扇区地址  0~127 for GD32F303RBT6
		secoff=(offaddr%FLASH_PAGE_SIZE)/2;		//在扇区内的偏移(2个字节为基本单位.)
		secremain=FLASH_PAGE_SIZE/2-secoff;		//扇区剩余空间大小   
		if(length<=secremain) secremain=length;  //不大于该扇区范围
		while(1) 
		{	
			GDFLASH_Read(secpos*FLASH_PAGE_SIZE+GD32_FLASH_BASE,FLASH_BUF,FLASH_PAGE_SIZE/2); //读出整个扇区的内容
			for(i=0;i<secremain;i++)               //校验数据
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
				GDFLASH_Write_NoCheck(secpos*FLASH_PAGE_SIZE+GD32_FLASH_BASE,FLASH_BUF,FLASH_PAGE_SIZE/2);//写入整个扇区  
			}else GDFLASH_Write_NoCheck(waddr,pbuf,secremain);//写已经擦除了的,直接写入扇区剩余区间. 				   
			if(length==secremain) break;//写入结束了
			else //写入未结束
			{
				  secpos++;				    //页地址增1
				  secoff=0;				    //偏移位置为0 	 
					pbuf+=secremain;  	//指针偏移
				  waddr+=secremain*2;	//写地址偏移(16位数据地址,需要*2)	   
					length-=secremain;	//要写入字节(16位)数递减
				  if(length>(FLASH_PAGE_SIZE/2))secremain=FLASH_PAGE_SIZE/2;//下一个扇区还是写不完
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


