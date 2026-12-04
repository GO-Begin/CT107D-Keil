#include <STC15F2K60S2.H>
#include "SEG.h"
#include "Init.h"
#include "DS1302.h"
#include "Timer1.h"

unsigned char SEG_Num[]={'#',10,10,11,10,10,11,10,10};
unsigned char i;

unsigned char RTC_Num[3]={23,55,55};

void main(void)
{
	Timer1_Init();
	System_Init();
	
	DS1302_Write(RTC_Num);
	while(1)
	{
		DS1302_Read(RTC_Num);
		
		SEG_Num[1]=RTC_Num[0]/10;
		SEG_Num[2]=RTC_Num[0]%10;
		
		SEG_Num[4]=RTC_Num[1]/10;
		SEG_Num[5]=RTC_Num[1]%10;
		
		SEG_Num[7]=RTC_Num[2]/10;
		SEG_Num[8]=RTC_Num[2]%10;
	}
}

void SEG_Process(void)
{
	if(++i>8)i=1;
	
	if(SEG_Num[i]>='.')
	SEG_Show(i,SEG_Num[i]-'.',1);
	else
	SEG_Show(i,SEG_Num[i],0);	
}

void Timer1_ISR(void) interrupt 3
{
	SEG_Process();
}
