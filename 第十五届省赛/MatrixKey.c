#include <STC15F2K60S2.H>

/*全局键值*/
unsigned char Key_Num;

/*返回键值，供主循环得到键值使用*/
unsigned char Key_GetNum(void)
{
	/*定义Temp，可以返回键值并将键值变量清0*/
	unsigned char Temp;
	
	/*得到键值时需关闭中断，防止中断打断主循环键值读取导致Key_Num中途改变*/
	EA=0;
	Temp=Key_Num;
	EA=1;
	
	/*清零Key_Num，防止多次误触发*/
	Key_Num=0;
	return Temp;
}

/*得到当前按键状态*/
unsigned char Key_GetState(void)
{
	unsigned char Key_State=0;	//无按键按下则返回0
	
	P44=1;P42=1;P35=1;
	TR0=0;P34=1;TR0=1;	//P34引脚复用于NE555脉冲计数，此处需暂时关闭TR0计数
	
	/*扫描第一列*/
	P44=0;
	if(P30==0)Key_State=7;
	if(P31==0)Key_State=6;
	if(P32==0)Key_State=5;
	if(P33==0)Key_State=4;
	P44=1;
	
	/*扫描第二列*/
	P42=0;
	if(P30==0)Key_State=11;
	if(P31==0)Key_State=10;
	if(P32==0)Key_State=9;
	if(P33==0)Key_State=8;
	P42=1;
	
	/*扫描第三列*/
	P35=0;
	if(P30==0)Key_State=15;
	if(P31==0)Key_State=14;
	if(P32==0)Key_State=13;
	if(P33==0)Key_State=12;
	P35=1;
	
	/*防止干扰TR0计数，此时不扫描第四列*/
	
	return Key_State;	//返回按键状态
}

/*按键扫描函数，供中断每10ms一次使用*/
void Key_Loop(void)
{
	static unsigned char Key_Lock;		//按键状态，得到稳定键值时只返回一次键值后上锁，用于防止多次误触发
	static unsigned char Key_Num_Buf[3];	//Key_Num_Buf用于记录三次键值
	static unsigned char Key_Index;		//Key_Index为Key_Num_Buf下标
	
	/*按键状态获取*/
	Key_Num_Buf[Key_Index++]=Key_GetState();
	if(Key_Index==3)Key_Index=0;
	
	/*连续三次得到相同的键值，有按键按下，返回对应键值并上锁*/
	if(Key_Lock==0&&Key_Num_Buf[0]&&Key_Num_Buf[0]==Key_Num_Buf[1]&&Key_Num_Buf[0]==Key_Num_Buf[2]&&Key_Num_Buf[1]==Key_Num_Buf[2])
	{
		Key_Num=Key_Num_Buf[0];
		Key_Lock=1;
	}
	
	/*连续三次读到没有按键按下，表示按键已松开，开锁*/
	if(Key_Lock&&Key_Num_Buf[0]==0&&Key_Num_Buf[1]==0&&Key_Num_Buf[2]==0)
	{
		Key_Lock=0;
	}
}