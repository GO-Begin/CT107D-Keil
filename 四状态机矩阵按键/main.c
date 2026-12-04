#include <STC15F2K60S2.H>
#include "Timer1.h"
#include "SEG.h"
#include "Init.h"
#include "MatrixKey.h"

unsigned char SEG_Num[]={'#',0,10,10,10,10,10,10,10};
unsigned char i;
unsigned char T1cnt;

void main(void)
{
	System_Init();
	Timer1_Init();
	
	while(1)
	{
		if(Key_Event!=0)
		{
			if(Key_Event==4)
			SEG_Num[1]++;
			
			Key_Event=0;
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

void Timer1_Routine(void) interrupt 3
{
	T1cnt++;
	if(T1cnt>=10)
	{
		T1cnt=0;
		MatrixKey_Scan_StateMachine(&MatrixKey);
	}
	
	SEG_Process();
}
