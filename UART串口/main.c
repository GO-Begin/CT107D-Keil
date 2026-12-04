#include <STC15F2K60S2.H>
#include "SEG.h"
#include "Timer1.h"
#include "Init.h"
#include "UART.h"
#include "stdio.h"
#include "string.h"
#include "LED.h"

unsigned char i;
unsigned char SEG_Num[]={'#',10,10,10,10,10,10,10,10};
unsigned char UART_index;
unsigned char UART_Receive_Buf[20]={0};
unsigned char UART_Time;
unsigned char LED_Num;
unsigned char LED_Buf[8];


void SEG_Process(void)
{
	if(++i>8)i=1;
	
	if(SEG_Num[i]>='.')
	SEG_Show(i,SEG_Num[i]-'.',1);
	else
	SEG_Show(i,SEG_Num[i],0);
}

void UART_Process(void)
{
	if(UART_index==0)return;
	if(UART_Time<10)return;
	
	printf("%s",UART_Receive_Buf);
	
	sscanf(UART_Receive_Buf,"LED:%bu",&LED_Num);
	
	LED_Buf[0]=0;
	LED_Buf[1]=0;
	LED_Buf[2]=0;
	LED_Buf[3]=0;
	LED_Buf[4]=0;
	LED_Buf[5]=0;
	LED_Buf[6]=0;
	LED_Buf[7]=0;
	
	LED_Buf[LED_Num]=1;
	
	memset(UART_Receive_Buf,0,20);
	UART_index=0;
}

void main(void)
{
	Timer1_Init();
	Uart_Init();
	System_Init();
	
	while(1)
	{
		UART_Process();
	}
}

void Timer1_Routine(void) interrupt 3
{
	UART_Time++;
	SEG_Process();
	LED(LED_Buf);
}

void UART_Routine(void) interrupt 4
{
	if(RI==1)
	{
		UART_Time=0;
		UART_Receive_Buf[UART_index++]=SBUF;
		RI=0;
	}
}
