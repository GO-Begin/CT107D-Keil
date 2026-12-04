#include <STC15F2K60S2.H>
#include <String.h>
#include "Timer1.h"
#include "SEG.h"
#include "Init.h"
#include "AT24C02.h"
#include "DS1302.h"
#include "Delay.h"

#define AT24C02_Correct_Data 0xA5
#define AT24C02_Correct_Position 0x10

unsigned char SEG_Num[]={'#',10,10,11,10,10,11,10,10};
unsigned char RTC_Time[3]={12,00,00};
unsigned char RTC_Temp[3];
unsigned char i,AT24C02_Correct;

void main(void)
{
	System_Init();
	Timer1_Init();
	
	AT24C02_Read(&AT24C02_Correct,AT24C02_Correct_Position,1);
	if(AT24C02_Correct==AT24C02_Correct_Data)
	{
		AT24C02_Read(RTC_Time,0x00,3);
		if(RTC_Time[0]>23||RTC_Time[1]>59||RTC_Time[2]>59)
		{
			RTC_Time[0]=12;
			RTC_Time[1]=0;
			RTC_Time[2]=0;
		}
	}
	else
	{
		AT24C02_Correct=AT24C02_Correct_Data;
		AT24C02_Write(&AT24C02_Correct,AT24C02_Correct_Position,1);
		Delay(10);
	}
	
	DS1302_Write(RTC_Time);
	
	while(1)
	{
		DS1302_Read(RTC_Time);
		
		if(strncmp(RTC_Time,RTC_Temp,3)!=0)
		{
			AT24C02_Write(RTC_Time,0x00,3);
			Delay(10);
		}
		
		SEG_Num[1]=RTC_Time[0]/10;
		SEG_Num[2]=RTC_Time[0]%10;
	
		SEG_Num[4]=RTC_Time[1]/10;
		SEG_Num[5]=RTC_Time[1]%10;
	
		SEG_Num[7]=RTC_Time[2]/10;
		SEG_Num[8]=RTC_Time[2]%10;
		
		strncpy(RTC_Temp,RTC_Time,3);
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
