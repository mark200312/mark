#ifndef __HEADERFILES_H
#define __HEADERFILES_H

// 全局宏定义
#define DATA_LEN                    256         // 定义最大缓存字节数 256 ，刚好是uint8_t的最大数，再加就归0
// 1. 定义超时配置
#define WAIT_US       				3			// 每次循环短暂延时2us，避免空循环占用CPU
#define MAX_TIMEOUT   				800			// 最大超时次数，总超时时间=3us*800=2400us（2.4ms）

#include "gd32f30x.h"
#include "sys.h"
#include "bsp.h"
#include "can.h"
#include "usart.h"		
#include "delay.h"
#include "Implement.h"
#include "tools.h"
#include "charger.h"
#include "battery.h"

#include <stdio.h>
#include <string.h>
#include <math.h>


#endif

