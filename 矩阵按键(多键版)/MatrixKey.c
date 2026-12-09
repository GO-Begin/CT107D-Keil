#include <STC15F2K60S2.H>

unsigned int Key_Now,Key_Press,Key_Release,Key_Long;

unsigned int MatrixKey_GetState(void)
{
	unsigned int Key_Num=0x0000;
	P44=1;P42=1;P35=1;P34=1;
	
	P44=0;
	if(P30==0)Key_Num|=0x8000;
	if(P31==0)Key_Num|=0x4000;
	if(P32==0)Key_Num|=0x2000;
	if(P33==0)Key_Num|=0x1000;
	P44=1;
	
	P42=0;
	if(P30==0)Key_Num|=0x0800;
	if(P31==0)Key_Num|=0x0400;
	if(P32==0)Key_Num|=0x0200;
	if(P33==0)Key_Num|=0x0100;
	P42=1;
	
	P35=0;
	if(P30==0)Key_Num|=0x0080;
	if(P31==0)Key_Num|=0x0040;
	if(P32==0)Key_Num|=0x0020;
	if(P33==0)Key_Num|=0x0010;
	P35=1;
	
	P34=0;
	if(P30==0)Key_Num|=0x0008;
	if(P31==0)Key_Num|=0x0004;
	if(P32==0)Key_Num|=0x0002;
	if(P33==0)Key_Num|=0x0001;
	P34=1;
	
	return Key_Num;
}

void Key_Loop(void)
{
	static unsigned int Key_Buf[3];
	static unsigned char Key_Index,Key_Long_DuringTime;
	unsigned int Last=Key_Now;
	unsigned int Now;
	
	Key_Buf[Key_Index++]=MatrixKey_GetState();
	if(Key_Index==3)Key_Index=0;
	
	if(Key_Buf[0]!=Key_Buf[1]||Key_Buf[1]!=Key_Buf[2])
	return;
	
	Now=Key_Buf[0];
	Key_Press|=Now&~Last;
	Key_Release|=Last&~Now;
	Key_Now=Now;
	
	if(Key_Now&&Key_Now==Last)
	{
		if(++Key_Long_DuringTime>=100)
		{
			Key_Long_DuringTime=0;
			Key_Long=Now;
		}
	}
	else
	{
		Key_Long_DuringTime=0;
		Key_Long=0;
	}
}

unsigned int Key_GetPress(void)
{
	unsigned int Temp;
	EA=0;
	Temp=Key_Press;
	EA=1;
	Key_Press=0;
	return Temp;
}

unsigned int Key_GetRelease(void)
{
	unsigned int Temp;
	EA=0;
	Temp=Key_Release;
	EA=1;
	Key_Release=0;
	return Temp;
}

unsigned int Key_GetLong(void)
{
	return Key_Long;
}