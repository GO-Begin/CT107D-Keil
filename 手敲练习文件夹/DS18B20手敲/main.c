#include <STC15F2K60S2.H>
#include "DS18B20.h"
#include "SEG.h"
#include "Timer1.h"
#include "Init.h"

bit DS18B20_Read_Flag;

unsigned char SEG_Num[]={'#',10,10,10,10,10,10,10,10};
unsigned char i;
unsigned int Temperature_100x,DS18B20_T1cnt;

void main(void)
{
	System_Init();
	Timer1_Init();
	while(1)
	{
		if(DS18B20_Read_Flag)
		{
			Temperature_100x=DS18B20_Read()*100;
			DS18B20_Read_Flag=0;
		}
		
		SEG_Num[1]=Temperature_100x/1000;
		SEG_Num[2]=Temperature_100x/100%10+'.';
		SEG_Num[3]=Temperature_100x/10%10;
		SEG_Num[4]=Temperature_100x%10;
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
	
	DS18B20_T1cnt++;
	if(DS18B20_T1cnt>=750)
	{
		DS18B20_T1cnt=0;
		DS18B20_Read_Flag=1;
	}
}