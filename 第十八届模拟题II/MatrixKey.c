#include <STC15F2K60S2.H>

unsigned char KeyNum;	//矩阵按键键值

/*获取键值函数*/
unsigned char Key_GetNum(void)
{
	unsigned char Temp;
	
	/*需关闭中断，避免影响键值读取*/
	EA=0;
	Temp=KeyNum;
	EA=1;
	
	KeyNum=0;	//将键值清0，避免重复键值对应操作
	return Temp;
}

/*矩阵按键获取状态函数*/
unsigned char MatrixKey_GetState(void)
{
	unsigned char MatrixKey_Num=0;	//没有按键按下返回0
	P44=1;P42=1;P35=1;P34=1;	//列选初始化
	
	/*第一列*/
	P44=0;
	if(P30==0)MatrixKey_Num=7;
	if(P31==0)MatrixKey_Num=6;
	if(P32==0)MatrixKey_Num=5;
	if(P33==0)MatrixKey_Num=4;
	P44=1;
	
	/*第二列*/
	P42=0;
	if(P30==0)MatrixKey_Num=11;
	if(P31==0)MatrixKey_Num=10;
	if(P32==0)MatrixKey_Num=9;
	if(P33==0)MatrixKey_Num=8;
	P42=1;
	
	/*第三列*/
	P35=0;
	if(P30==0)MatrixKey_Num=15;
	if(P31==0)MatrixKey_Num=14;
	if(P32==0)MatrixKey_Num=13;
	if(P33==0)MatrixKey_Num=12;
	P35=1;
	
	/*第四列*/
	P34=0;
	if(P30==0)MatrixKey_Num=19;
	if(P31==0)MatrixKey_Num=18;
	if(P32==0)MatrixKey_Num=17;
	if(P33==0)MatrixKey_Num=16;
	P34=1;
	
	/*返回按键状态*/
	return MatrixKey_Num;
}

/*此函数用于定时器每10ms调用，用于消抖并得到对应键值*/
void MatrixKey_loop(void)
{
	/*操作原理：连续采样三次，三次均得到同一键值可认为按下抖动已结束，则返回该键值并上锁（避免重复返回），
	*上锁状态连续三次读到0可认为按键松开抖动已结束，则解锁进行下一次读取
	*/
	static unsigned char Key_Buf[3];	//存储三次按键状态
	static unsigned char Key_lock;		//上锁标志位
	static unsigned char Key_Buf_index;	//数组下标
		
	Key_Buf[Key_Buf_index++]=MatrixKey_GetState();	//每次进入读取一次按键状态，三次则至少需要30毫秒
	if(Key_Buf_index>=3)Key_Buf_index=0;
	
	/*三次稳定得到同一键值且不在上锁状态，则可认为采样到稳定电平，按下抖动已结束，上锁并返回该键值*/
	if(Key_Buf[0]==Key_Buf[1]&&Key_Buf[0]==Key_Buf[2]&&Key_Buf[1]==Key_Buf[2]&&Key_Buf[0]&&Key_lock==0)
	{
		Key_lock=1;
		KeyNum=Key_Buf[0];
	}
	
	/*上锁时，连续三次采样到0，则可认为松开抖动已结束，开锁*/
	if(Key_Buf[0]==0&&Key_Buf[1]==0&&Key_Buf[2]==0&&Key_lock)
	{
		Key_lock=0;
	}
}