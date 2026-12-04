#include <STC15F2K60S2.H>
#include "Init.h"
#include "SEG.h"
#include "Timer1.h"
#include "UltraSound.h"

bit UltraSound_Read_Flag;

unsigned char SEG_Num[]={'#',10,10,10,10,10,10,10,10};
unsigned char i,UltraSound_T1cnt;

unsigned char Distence;

void main(void)
{
	Timer1_Init();
	System_Init();
	while(1)
	{
		if(UltraSound_Read_Flag)
		{
			Distence=UltraSound_Read();
			UltraSound_Read_Flag=0;
		}
		
		SEG_Num[1]=Distence/100;
		SEG_Num[2]=Distence/10%10;
		SEG_Num[3]=Distence%10;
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
	
	if(++UltraSound_T1cnt>60)
	{
		UltraSound_T1cnt=0;
		UltraSound_Read_Flag=1;
	}
}