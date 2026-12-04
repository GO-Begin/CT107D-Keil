#include <STC15F2K60S2.H>

unsigned char Key_Num;	//表示当前键值

/*此函数用于返回Key_Num并清空Key_Num*/
unsigned char Key_Get(void)
{
	unsigned char Temp;
	EA=0;
	Temp=Key_Num;
	EA=1;
	Key_Num=0;
	return Temp;
}

/*此函数用于捕捉当前矩阵按键的引脚变化并返回该引脚对应的键值*/
unsigned char Key_GetState(void)
{
	unsigned char KeyNum=0;	//没有按键按下则返回0
	P44=1;P42=1;P35=1;P34=1;	//列初始化
	
	/*选中第一列S4-S7，检测是否有按键按下*/
	P44=0;
	if(P30==0)KeyNum=7;
	if(P31==0)KeyNum=6;
	if(P32==0)KeyNum=5;
	if(P33==0)KeyNum=4;
	P44=1;
	
	/*选中第二列S8-S11，检测是否有按键按下*/
	P42=0;
	if(P30==0)KeyNum=11;
	if(P31==0)KeyNum=10;
	if(P32==0)KeyNum=9;
	if(P33==0)KeyNum=8;
	P42=1;
	
	/*选中第三列S12-S15，检测是否有按键按下*/
	P35=0;
	if(P30==0)KeyNum=15;
	if(P31==0)KeyNum=14;
	if(P32==0)KeyNum=13;
	if(P33==0)KeyNum=12;
	P35=1;
	
	/*选中第四列S16-S19，检测是否有按键按下*/
	P34=0;
	if(P30==0)KeyNum=19;
	if(P31==0)KeyNum=18;
	if(P32==0)KeyNum=17;
	if(P33==0)KeyNum=16;
	P34=1;
	
	/*将检测到的键值返回*/
	return KeyNum;
}

/*此函数用于定时器扫描，确定当前哪个按键被按下*/
void Key_loop(void)
{
	/*操作原理：连续采样3次，当三次均相同且非0则进入上锁状态（防止反复赋值）
	*			并将该键值赋给Key_Num（未被上锁时才赋值），
	*			当上锁状态连续三次读到低电平状态，可认为已按键已松开，自动解锁*/
	static unsigned char Key_buf[3];	//用于存下三次采样的键值
	static unsigned char Key_lock;		//上锁标志位
	static unsigned char Key_index;		//数组索引
	
	/*每次进入该函数时进行矩阵按键扫描，并不断刷新索引，防止越界*/
	Key_buf[Key_index++]=Key_GetState();
	if(Key_index>=3)Key_index=0;
	
	/*上锁状态判定：连续三次读到有按键按下且三次值相同并且未被上锁*/
	if(Key_buf[2]==Key_buf[1]&&Key_buf[1]==Key_buf[0]&&Key_buf[0]&&Key_lock==0)
	{
		Key_lock=1;		//进入上锁状态
		Key_Num=Key_buf[0];	//将该键值赋给Key_Num
	}
	
	/*解锁状态判定：连续三次读到无按键按下*/
	if(Key_buf[2]==Key_buf[1]&&Key_buf[1]==Key_buf[0]&&Key_buf[0]==0)
		Key_lock=0;		//开锁，可继续检测下一次的键值
}