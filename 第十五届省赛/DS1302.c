#include <STC15F2K60S2.H>
#include <INTRINS.h>

/*引脚声明区*/
sbit SCK=P1^7;	//时钟线
sbit SDA=P2^3;	//数据线
sbit RST=P1^3;	//通信使能位

/*DS1302写入1Byte函数*/
void Write_Ds1302(unsigned  char temp) 
{
	/*SCK上升沿读取SDA，DS1302低位先发*/
	unsigned char i;
	for (i=0;i<8;i++)     	
	{ 
		SCK = 0;
		SDA = temp&0x01;	//每次传输temp最低位
		temp>>=1; 	//将下一位放到最低位
		SCK=1;		//产生上升沿，读取SDA
	}
}   

/*向地址写入函数*/
void Write_Ds1302_Byte( unsigned char address,unsigned char dat )     
{
	/*初始化*/
 	RST=0;	_nop_();
 	SCK=0;	_nop_();
 	RST=1; 	_nop_(); 
	
 	Write_Ds1302(address);	
 	Write_Ds1302(dat);		
 	RST=0; 
}

/*DS1302读取函数*/
unsigned char Read_Ds1302_Byte ( unsigned char address )
{
	/*SCK下降沿，读取SDA*/
	
 	unsigned char i,temp=0x00;	//temp用于存下读取的数据
	
	/*初始化*/
 	RST=0;	_nop_();
 	SCK=0;	_nop_();
 	RST=1;	_nop_();
	
	/*发送需要读取的地址*/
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

/*DS1302读取函数*/
void DS1302_Read(unsigned char *RTC)
{
	/*0x81表示秒位读取，0x83表示分位读取，0x85表示时位读取*/
	unsigned char Temp;
	Temp=Read_Ds1302_Byte(0x81);
	RTC[2]=Temp/16*10+Temp%16;
	Temp=Read_Ds1302_Byte(0x83);
	RTC[1]=Temp/16*10+Temp%16;
	Temp=Read_Ds1302_Byte(0x85);
	RTC[0]=Temp/16*10+Temp%16;
}
