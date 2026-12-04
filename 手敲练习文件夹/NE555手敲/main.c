#include <STC15F2K60S2.H>
#include "Timer0.h"
#include "Timer1.h"
#include "SEG.h"
#include "Init.h"

unsigned char SEG_Num[]={'#',10,10,10,10,10,10,10,10};
unsigned char i,NE555_T1cnt;

unsigned int Freq,Temp;

void main(void)
{
	System_Init();
	Timer1_Init();
	Timer0_Init();
	while(1)
	{
		SEG_Num[1]=Freq/10000;
		SEG_Num[2]=Freq/1000%10;
		SEG_Num[3]=Freq/100%10;
		SEG_Num[4]=Freq/10%10;
		SEG_Num[5]=Freq%10;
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
	
	NE555_T1cnt++;
	if(NE555_T1cnt>=200)
	{
		NE555_T1cnt=0;
		
		Freq=TH0<<8|TL0;
		Freq*=5;
		TH0=TL0=0;
	}
}
