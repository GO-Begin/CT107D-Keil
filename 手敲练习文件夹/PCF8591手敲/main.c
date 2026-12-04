#include <STC15F2K60S2.H>
#include "Init.h"
#include "Timer1.h"
#include "SEG.h"
#include "PCF8591.h"

bit AD_Flag,AD1_OK,AD3_OK;
bit EA_Temp;

unsigned char SEG_Num[]={'#',10,10,10,10,10,10,10,10};
unsigned char i,AD_T1cnt;

unsigned int AD1_100x,AD3_100x,DA_100x=250;
unsigned char AD_Temp;

void main(void)
{
	System_Init();
	Timer1_Init();
	while(1)
	{
		if(AD_Flag)
		{
			EA_Temp=EA;
			EA=0;
			AD1_OK=AD_Read(0x41,&AD_Temp);
			EA=EA_Temp;
			
			if(AD1_OK)
			AD1_100x=AD_Temp*100/51.0f;
			
			EA_Temp=EA;
			EA=0;
			AD3_OK=AD_Read(0x43,&AD_Temp);
			EA=EA_Temp;
			
			if(AD3_OK)
			AD3_100x=AD_Temp*100/51.0f;
			
			DA_Write(DA_100x*51.0f/100);
			
			AD_Flag=0;
		}
		
		SEG_Num[1]=AD1_100x/100;
		SEG_Num[2]=AD1_100x/10%10;
		SEG_Num[3]=AD1_100x%10;
		
		SEG_Num[6]=AD3_100x/100;
		SEG_Num[7]=AD3_100x/10%10;
		SEG_Num[8]=AD3_100x%10;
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
	
	AD_T1cnt++;
	if(AD_T1cnt>=100)
	{
		AD_T1cnt=0;
		AD_Flag=1;
	}
}