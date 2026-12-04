#include <STC15F2K60S2.H>
#include <stdio.h>
#include <string.h>
#include "UART.h"
#include "SEG.h"
#include "Init.h"
#include "Timer1.h"

unsigned char UART_Receive_Buf[30]={0};
unsigned char SEG_Num[]={'#',10,10,10,10,10,10,10,10};

unsigned char UART_index;
unsigned char i,UART_Time;

void UART_Process(void)
{
	if(UART_Time<10)return;
	if(UART_index==0)return;
	
	if(strncmp(UART_Receive_Buf,"Hello?",6)==0)
	printf("You son of bitch.");
	
	memset(UART_Receive_Buf,0,30);
	UART_index=0;
}

void main(void)
{
	Timer1_Init();
	System_Init();
	Uart_Init();
	while(1)
	{
		UART_Process();
	}
}

void SEG_Process(void)
{
	if(++i>8)i=1;
	
	if(SEG_Num[i]>'.')
	SEG_Show(i,SEG_Num[i]-'.',1);
	else
	SEG_Show(i,SEG_Num[i],0);
}

void Timer1_ISR(void) interrupt 3
{
	UART_Time++;
	SEG_Process();
}

void UART_ISR(void) interrupt 4
{
	if(RI==1)
	{
		RI=0;
		UART_Time=0;
		UART_Receive_Buf[UART_index++]=SBUF;
	}
}