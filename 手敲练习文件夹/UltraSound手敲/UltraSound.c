#include <STC15F2K60S2.H>
#include <INTRINS.h>

sbit US_TX=P1^0;
sbit US_RX=P1^1;

void Delay12us()
{
	unsigned char i;

	_nop_();
	_nop_();
	i = 33;
	while (--i);
}


unsigned char UltraSound_Read(void)
{
	unsigned int Time=0x00;
	CMOD=0x00;
	CH=CL=0;
	CF=0;
	
	US_TX=1;
	Delay12us();
	US_TX=0;
	while(US_RX==0);
	
	CR=1;
	while(US_RX==1&&CF==0);
	CR=0;
	
	if(US_RX==0)
	{
		Time=CH<<8|CL;
		return Time*0.017;
	}
	else
	{
		CF=0;
		return 0;
	}
}