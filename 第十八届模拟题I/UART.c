#include <STC15F2K60S2.H>

/*串口初始化*/
void Uart_Init(void)		//9600bps@12.000MHz
{
	SCON = 0x50;		//8位数据,可变波特率
	AUXR |= 0x01;		//串口1选择定时器2为波特率发生器
	AUXR &= 0xFB;		//定时器2时钟为Fosc/12,即12T
	T2L = 0xE6;			//设定定时初值
	T2H = 0xFF;			//设定定时初值
	AUXR |= 0x10;		//启动定时器2
	ES = 1;				//串口中断打开
	EA = 1;				//总中断打开
}

/*此函数用于供<stdio.h>文件中的printf函数调用，extern可去掉*/
extern char putchar(char ch)
{
	SBUF=ch;	//将字符放在SBUF寄存器中
	while(TI==0);	//等待发送，直接发送到接收缓冲区
	TI=0;		//发送完成后将发送中断标志位置0，用于下次发送
	return ch;	//返回值用于printf函数使用
}
