#include <STC15F2K60S2.H>
#include <INTRINS.h>

/*引脚声明区*/
sbit SCK=P1^7;	//时钟线
sbit SDA=P2^3;	//数据线
sbit RST=P1^3;	//片选

/*DS1302基础写入函数，写入一个字节*/
void Write_Ds1302(unsigned  char temp) 
{
	unsigned char i;
	
	/*SCK置0，将1bit的数据置于SDA，SCK上升沿读取SDA的值，循环8次即可传入1字节数据*/
	for (i=0;i<8;i++)     	
	{ 
		SCK = 0;
		SDA = temp&0x01;
		temp>>=1; 
		SCK=1;
	}
}   

/*DS1302写入函数，向某个地址写入数据*/
void Write_Ds1302_Byte( unsigned char address,unsigned char dat )     
{
	/*初始化，_nop_()用于给时间稳定电平*/
 	RST=0;	_nop_();
 	SCK=0;	_nop_();
 	RST=1; 	_nop_();  
	
	/*选中DS1302的寄存器地址，如0x80,0x82,0x84等*/
 	Write_Ds1302(address);	
	
	/*向该寄存器写入数据*/
 	Write_Ds1302(dat);	

	/*关闭片选*/
 	RST=0; 
}

/*读取DS1302在某个寄存器内存储的数据*/
unsigned char Read_Ds1302_Byte ( unsigned char address )
{
 	unsigned char i,temp=0x00;
 	RST=0;	_nop_();
 	SCK=0;	_nop_();
 	RST=1;	_nop_();
	
	/*选中读取地址，如0x81,0x83,0x85等*/
 	Write_Ds1302(address);
	
	/*SDA为0或1，SCK上升沿时读取SDA值并赋给temp*/
 	for (i=0;i<8;i++) 	
 	{		
		SCK=0;
		temp>>=1;	
 		if(SDA)
 		temp|=0x80;	
 		SCK=1;
	}
	
	/*读取结束操作*/
 	RST=0;	_nop_();
 	SCK=0;	_nop_();
	SCK=1;	_nop_();
	SDA=0;	_nop_();
	SDA=1;	_nop_();
	return (temp);			
}

/*设置时钟初始值，需传入一个数组*/
void RTC_Set(unsigned char* RTC_Buf)
{
	/*关闭写保护*/
	Write_Ds1302_Byte(0x8E,0x00);
	
	/*向对应DS1302的秒，分，时的寄存器写入对应BCD值*/
	Write_Ds1302_Byte(0x80,RTC_Buf[2]/10*16+RTC_Buf[2]%10);	//十进制数转化为BCD数，例如：数组存的17，转化为0x17对应的数
	Write_Ds1302_Byte(0x82,RTC_Buf[1]/10*16+RTC_Buf[1]%10);
	Write_Ds1302_Byte(0x84,RTC_Buf[0]/10*16+RTC_Buf[0]%10);
}

/*读取DS1302正在处理的时钟值，传入需存下对应值的数组*/
void RTC_Read(unsigned char* RTC_Buf)
{
	RTC_Buf[2]=Read_Ds1302_Byte(0x81)/16*10+Read_Ds1302_Byte(0x81)%16;//BCD数转化为十进制数，例如：读取的0x17,需转化为17存到数组里
	RTC_Buf[1]=Read_Ds1302_Byte(0x83)/16*10+Read_Ds1302_Byte(0x83)%16;
	RTC_Buf[0]=Read_Ds1302_Byte(0x85)/16*10+Read_Ds1302_Byte(0x85)%16;
}
