#include <STC15F2K60S2.H>
#include "SEG.h"
#include "Init.h"
#include "Timer1.h"
#include "MatrixKey.h"
#include "DS1302.h"
#include "UART.h"
#include "stdio.h"
#include "string.h"

/*Mode_t枚举用于控制界面模式*/
typedef enum{
	RTC_Scene=0,	//时钟显示模式
	Focus_Scene		//专注模式
}Mode_t;

/*Switch_t枚举用于控制计时状态*/
typedef enum{
	Turn_Init=0,	//专注模式初始状态
	Turn_ON,		//专注模式下计时开启
	Turn_OFF		//专注模式下计时暂停
}Switch_t;

/*数组变量声明区*/
unsigned char SEG_Num[9]={'#',10,10,11,10,10,11,10,10};	//SEG_Num用于定时器扫描数码管,其中数组第0位荒废，值为10表示空，11表示'-',12表示'P'
unsigned char Time_Buf[3]={23,55,55};					//Time_Buf用于设定时钟时间
unsigned char UART_Receive_Buf[10]={0};					//UART_Receive_Buf用于接收串口数据

/*变量声明区*/
unsigned char i,T1cnt_ms;				//i用于数码管位选，T1cnt_ms用于矩阵按键每10ms扫描一次					
unsigned int T1_cnt_s,T1_cnt_5s;		//T1_cnt_s用于计时（每1秒Time减1），T1_cnt_5s用于计时结束时做出对应5s操作
unsigned char Key,Time,Time_Temp;		//Key表示键值，Time表示专注模式时间，Time_Temp用于记录专注模式初始时间
unsigned char UART_index,Turn_ON_Flag;	//UART_index为UART_Receive_Buf的索引，Turn_ON_Flag是计时开启过的标志
unsigned char Finished_Cue,cnt;			//Finished_Cue为完成提示标志，cnt用于防止完成提示操作陷入死循环
unsigned char UART_Time,Num_Temp;	//UART_Time表示接收一个字节至接收到下个字节所用时间，Num_Temp用于暂存串口设置的倒计时时间

/*枚举声明区*/
Mode_t MODE;
Switch_t Switch;

/*串口处理函数*/
void UART_Process(void)
{
	unsigned char ret;	//用于判断接收的数据是用来设置专注模式时间还是用来控制计时的开启与暂停
	
	if(UART_index==0)return;	//没有接收到数据时不进入处理
	if(UART_Time<10)return;		//还在接收数据时不进入处理
	
	ret=sscanf(UART_Receive_Buf,"SET,%bu",&Num_Temp);	//将sscanf解析成功的专注模式时间赋给Num_Temp，sscanf返回值赋给ret
	
	/*判断解析是否成功*/
	if(ret==1)
	{
		/*解析成功时，若设置时间为1-60且计时未开启过，则赋对应值并输出"OK"*/
		if(Num_Temp>=1&&Num_Temp<=60&&Turn_ON_Flag==0)
		{
			Time=Time_Temp=Num_Temp;
			printf("OK");
			SEG_Num[7]=Time/10;
			SEG_Num[8]=Time%10;
		}
		
		/*否则输出"ERR"*/
		else
		printf("ERR");
		
		/*解析已经成功，直接清除此次接收的数据*/
		goto UART_CLEAR;
	}
	
	/*比较接收的数据前三位是否为"STA",为0则相等*/
	if(strncmp(UART_Receive_Buf,"STA",3)==0)
	{
		/*如果计时未开启过或处于暂停状态，则开启计时并输出"OK"*/
		if(Turn_ON_Flag==0||Switch==Turn_OFF)
		{
			Turn_ON_Flag=1;
			Switch=Turn_ON;
			
			printf("OK");
		}
		
		/*否则输出"ERR"*/
		else
		printf("ERR");
		
		/*解析成功，清除此次接收的数据*/
		goto UART_CLEAR;
	}
	
	/*若接收的数据与PAS对应*/
	else if(strncmp(UART_Receive_Buf,"PAS",3)==0)
	{
		/*处于计时开启状态则暂停计时并输出"OK"*/
		if(Switch==Turn_ON)
		{
			Switch=Turn_OFF;
			printf("OK");
		}
		
		/*否则输出"ERR"*/
		else
		printf("ERR");
		
		/*解析成功，清除此次接收的数据*/
		goto UART_CLEAR;
	}
	
	/*若均未匹配上，则格式出现问题，输出"ERR"*/
	printf("ERR");
	
	/*数据清除区*/
	UART_CLEAR:
	memset(UART_Receive_Buf,0,10);
	UART_index=0;
}

void main(void)
{	
	/*初始化区*/
	Timer1_Init();
	System_Init();
	Uart_Init();
	
	/*时钟与专注模式时间初始化*/
	RTC_Set(Time_Buf);
	Time=Time_Temp=12;
	
	while(1)
	{
		/*读取矩阵按键键值*/
		Key=Key_Get();
		
		/*对有按键按下做出对应处理*/
		if(Key)
		{
			/*S4按下时更改界面模式*/
			if(Key==4)
			{
				MODE++;
				MODE%=2;
			}
		}
		
		/*对不同模式做出对应显示*/
		switch(MODE)
		{
			/*时钟模式*/
			case RTC_Scene :
			{
				/*读取并更新时钟显示，其中数码管第3位与第6位恒为'-'*/
				RTC_Read(Time_Buf);
				SEG_Num[1]=Time_Buf[0]/10;
				SEG_Num[2]=Time_Buf[0]%10;
				SEG_Num[3]=11;
				SEG_Num[4]=Time_Buf[1]/10;
				SEG_Num[5]=Time_Buf[1]%10;
				SEG_Num[6]=11;
				SEG_Num[7]=Time_Buf[2]/10;
				SEG_Num[8]=Time_Buf[2]%10;
				
				break;
			}
			
			/*专注模式*/
			case Focus_Scene :
			{
				SEG_Num[1]=12;		//12为'P'
				SEG_Num[2]=10;		//10为空，即熄灭位
				SEG_Num[3]=10;
				SEG_Num[4]=10;
				SEG_Num[5]=10;
				SEG_Num[6]=10;
				SEG_Num[7]=Time/10;	//剩余时间的十位
				SEG_Num[8]=Time%10;	//剩余时间的个位
				
				/*专注模式下S5按下为切换计时状态*/
				if(Key==5)
				{
					Turn_ON_Flag=1;	//表示计时开启过
					
					/*状态切换*/
					Switch++;
					if(Switch>2)
					Switch=1;	//跳过Turn_Init状态
				}
				
				/*专注模式下按下S8，计时未开启过，且不会溢出时给专注模式时间+1*/
				if(Key==8&&Turn_ON_Flag==0&&Time<=59)
				{
					Time++;
					Time_Temp++;
				}
				
				/*专注模式下按下S9，计时未开启过，且不会溢出时给专注模式时间-1*/
				if(Key==9&&Turn_ON_Flag==0&&Time>0)
				{
					Time--;
					Time_Temp--;
				}
				
				/*专注模式下按下S12且计时开启过，进行复位*/
				if(Key==12&&Turn_ON_Flag==1)
				{
					/*恢复初始状态*/
					Turn_ON_Flag=0;		//开启标志位清零
					Time=Time_Temp;		//Time的初始值Time_Temp赋给Time
					Switch=Turn_Init;	//状态为专注模式初始状态
					
					/*熄灭所有LED*/
					P2=P2&0x1F|0x80;
					P0=0xFF;
				}
				
				break;
			}
		}
		
		/*倒计时结束且为第一次结束时*/
		if(Time==0&&cnt==0)
		{
			Finished_Cue=1;	//结束提示位置1
			cnt++;			//cnt自增防止重复将结束提示位置1，导致无法将提示位置0
		}
		
		/*串口处理函数*/
		UART_Process();
	}
}
	
/*数码管处理函数*/
void SEG_Process(void)
{
	/*依次显示8位*/
	if(++i>8)i=1;
	
	/*小数点处理*/
	if(SEG_Num[i]>='.')
	SEG_Show(i,SEG_Num[i]-'.',1);
	else
	SEG_Show(i,SEG_Num[i],0);
}

/*定时器1中断函数*/
void Timer1_ISR(void) interrupt 3
{
	/*数码管处理函数*/
	SEG_Process();
	
	UART_Time++;	//用于记录接收到一个字节后隔了多久，判断是否接收已完成，>10则表示数据接收完成
	
	/*每10ms进行一次矩阵按键扫描*/
	T1cnt_ms++;		
	if(T1cnt_ms>=10)
	{
		Key_loop();
		T1cnt_ms=0;
	}
	
	/*计时开启状态，每1000ms将Time-1*/
	if(Switch==Turn_ON)
	{
		T1_cnt_s++;
		if(T1_cnt_s==1000)
		{
			T1_cnt_s=0;
			if(Time)	//防止溢出
			Time--;
		}
		
		/*点亮L1*/
		P2=P2&0x1F|0x80;
		P0=0xFE;
	}
	
	/*计时暂停状态*/
	else if(Switch==Turn_OFF)
	{
		/*点亮L2*/
		P2=P2&0x1F|0x80;
		P0=0xFD;
	}
	
	/*完成提示处理区*/
	if(Finished_Cue)
	{
		MODE=Focus_Scene;	//强制切换为专注模式
		T1_cnt_5s++;		//用于判断是否已持续5s提示处理
		
		/*蜂鸣器常响*/
		P2=P2&0x1F|0xA0;
		P0=0x40;
		
		/*点亮L3*/
		P2=P2&0x1F|0x80;
		P0=0xFB;
		
		/*判断是否已持续5s*/
		if(T1_cnt_5s>=5000)
		{
			/*取消完成提示状态，恢复初始化*/
			Finished_Cue=0;		//完成提示标志置0
			T1_cnt_5s=0;		//计时器清0，用于下次进入完成提示
			cnt=0;				//计数器清0，用于下次进入完成提示
			
			/*专注模式初始化*/
			Switch=Turn_Init;	//计时状态初始化
			Time=Time_Temp;		//专注模式时间初始化
			Turn_ON_Flag=0;		//计时开启标志位清0
				
			/*关闭蜂鸣器*/
			P2=P2&0x1F|0xA0;
			P0=0x00;
		}
	}
}

/*串口中断函数*/
void UART_ISR(void) interrupt 4
{
	/*接收到数据*/
	if(RI==1)
	{
		UART_Time=0;	//重新开始计时
		UART_Receive_Buf[UART_index++]=SBUF;	//将数据存在UART_Receive_Buf中
		RI=0;		//手动将接收中断标志位置0，用于存储下个数据
	}
}
