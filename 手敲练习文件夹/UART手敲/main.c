#include <STC15F2K60S2.H>
#include <stdio.h>
#include <string.h>
#include "UART.h"
#include "Timer1.h"
#include "SEG.h"
#include "Init.h"
#include "LED.h"

/*变量声明区*/
unsigned char SEG_Num[]={'#',10,10,10,10,10,10,10,10};	//用于数码管显示及SEG_Num下标
unsigned char i;	//用于数码管位选
unsigned char UART_Receive_Buf[20]={0};	//接收UART数据
unsigned char UART_index,UART_Time;	//UART_index为UART_Receive_Buf下标，UART_Time表示接收一个字节后间隔的时间
unsigned char LED_Buf[8]={0},LED_Num;	//LED_Buf表示八个LED的亮灭，1为亮；LED_Num是sscanf输入数

/*串口处理函数*/
void UART_Process(void)
{
	if(UART_index==0)return;	//没有接收到数据，则不处理
	if(UART_Time<10)return;		//还在接收数据，则不处理
	
	/*接收数据处理区*/
	if(sscanf(UART_Receive_Buf,"LED:%bu",&LED_Num))
	{
		LED_Buf[LED_Num-1]=!LED_Buf[LED_Num-1];	//给对应的LED状态取反
		printf("OK");	//回应OK
		goto UART_Clear;	//结束处理
	}
	
	printf("ERR");	//没有匹配的数据，格式错误，回复ERR
	
	/*数据清除区*/
	UART_Clear:
	memset(UART_Receive_Buf,0,20);
	UART_index=0;
}

void main(void)
{
	/*初始化*/
	System_Init();
	Timer1_Init();
	Uart_Init();
	
	while(1)
	{
		UART_Process();	//主循环使用UART处理函数
		LED(LED_Buf);	//LED处理函数
	}
}

/*数码管处理函数*/
void SEG_Process(void)
{
	if(++i>8)i=1;	//对应位选及SEG_Num数组下标
	
	/*小数点处理*/
	if(SEG_Num[i]>='.')
	SEG_Show(i,SEG_Num[i]-'.',1);
	else
	SEG_Show(i,SEG_Num[i],0);
}

/*定时器1中断函数*/
void Timer1_ISR(void) interrupt 3
{
	SEG_Process();	//调用数码管处理函数
	
	UART_Time++;	//并自增串口接收间隔时间
}

/*串口中断函数*/
void UART_ISR(void) interrupt 4
{
	/*接收数据处理*/
	if(RI==1)
	{
		UART_Receive_Buf[UART_index++]=SBUF;	//UART_Receive_Buf存下对应数据
		
		UART_Time=0;	//并清空间隔时间，重新计数
		RI=0;
	}
}