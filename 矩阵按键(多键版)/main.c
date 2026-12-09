#include <STC15F2K60S2.H>
#include "SEG.h"
#include "Init.h"
#include "Timer1.h"
#include "MatrixKey.h"

bit Long_Flag;

unsigned int KeyPress,KeyNow,KeyLong,KeyRelease;

unsigned char SEG_Num[]={'#',0,0,10,10,10,10,10,10};
unsigned char i,Key_T1cnt,Long_T1cnt;

void main(void)
{
	System_Init();
	Timer1_Init();
	while(1)
	{
		KeyPress=Key_GetPress();
		KeyLong=Key_GetLong();
		KeyRelease=Key_GetRelease();
		
		EA=0;
		KeyNow=Key_Now;
		EA=1;
		
		if(KeyNow==(S4|S5|S6|S7)&&KeyPress&(S4|S5|S6|S7))
		{
			SEG_Num[1]++;
			SEG_Num[1]%=10;
		}
		if((KeyLong&S6)&&Long_Flag)
		{
			SEG_Num[2]++;
			SEG_Num[2]%=10;
			Long_Flag=0;
		}
		if((KeyLong&S5)&&Long_Flag)
		{
			if(SEG_Num[2]==0)
			SEG_Num[2]=9;
			else
			SEG_Num[2]--;
			
			Long_Flag=0;
		}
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
	
	if(++Key_T1cnt>=10)
	{
		Key_T1cnt=0;
		Key_Loop();
	}
	
	if(++Long_T1cnt>=200)
	{
		Long_T1cnt=0;
		Long_Flag=1;
	}
}