#include <STC15F2K60S2.H>
#include <INTRINS.h>

sbit SCK=P1^7;
sbit SDA=P2^3;
sbit RST=P1^3;

//
void Write_Ds1302(unsigned  char temp) 
{
	unsigned char i;
	for (i=0;i<8;i++)     	
	{ 
		SCK = 0;
		SDA = temp&0x01;
		temp>>=1; 
		SCK=1;
	}
}   

//
void Write_Ds1302_Byte( unsigned char address,unsigned char dat )     
{
 	RST=0;	_nop_();
 	SCK=0;	_nop_();
 	RST=1; 	_nop_();  
 	Write_Ds1302(address);	
 	Write_Ds1302(dat);		
 	RST=0; 
}

//
unsigned char Read_Ds1302_Byte ( unsigned char address )
{
 	unsigned char i,temp=0x00;
 	RST=0;	_nop_();
 	SCK=0;	_nop_();
 	RST=1;	_nop_();
 	Write_Ds1302(address);
 	for (i=0;i<8;i++) 	
 	{		
		SCK=0;
		temp>>=1;	
 		if(SDA)
 		temp|=0x80;	
 		SCK=1;
	} 
 	RST=0;	_nop_();
 	SCK=0;	_nop_();
	SCK=1;	_nop_();
	SDA=0;	_nop_();
	SDA=1;	_nop_();
	return (temp);			
}

void DS1302_Write(unsigned char *RTC)
{
	Write_Ds1302_Byte(0x8E,0x00);
	Write_Ds1302_Byte(0x80,RTC[2]/10*16+RTC[2]%10);
	Write_Ds1302_Byte(0x82,RTC[1]/10*16+RTC[1]%10);
	Write_Ds1302_Byte(0x84,RTC[0]/10*16+RTC[0]%10);
}

void DS1302_Read(unsigned char *RTC)
{
	unsigned char Temp;
	
	Temp=Read_Ds1302_Byte(0x81);
	RTC[2]=Temp/16*10+Temp%16;
	
	Temp=Read_Ds1302_Byte(0x83);
	RTC[1]=Temp/16*10+Temp%16;
	
	Temp=Read_Ds1302_Byte(0x85);
	RTC[0]=Temp/16*10+Temp%16;
}
