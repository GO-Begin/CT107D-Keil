//错误1：在主循环里不断执行Freq+=Adjust_Parameter，导致Adjust_Parameter不为0时，Freq值非常不稳定
//解决办法：删掉Freq+=Adjust_Parameter语句，仅在主循环开头Freq_Temp=Freq+Adjust_Parameter，即使不断被执行也不会累加

//错误2：中断内每200ms执行一次闪烁，又在中断每1ms执行LED常量导致无法闪烁
//解决办法：定义LED_Blink变量，在中断中每200ms的区域内LED_Blink=!LED_Blink，再给需要闪烁的LED赋LED_Blink，需要常量的直接赋1，灭的直接赋0

//错误3：即使不在参数界面，按下S8或S9也可以控制加减
//解决办法：在对应的判断里加上Display_Mode==Parameter，确保在参数界面下有效

//错误4：NE555计数占用P34引脚，而矩阵按键也占用P34引脚，此时计数会产生误差
//解决办法：在矩阵按键扫描中涉及P34电平改变的地方暂时关闭TR0计数(仍有误差),或直接删除最后一排按键的扫描（没用到最后一排）

//错误5：仅在Display_Mode==Time的时候才读取时钟值，导致如果不在Time模式下，记录的最大值的时间不是实时的
//解决办法：把DS1302_Read函数放在主循环开头，每次都读取，实时更新

//小建议1：题目没要求给DS1302赋初值，不需要DS1302_Write
//小建议2：long的位数大，对long赋值时最好关中断
//小建议3：读取NE555的脉冲时，先关闭计数，清零后再打开计数，并给TH<<8强制转化为unsignedint
//小建议4：下次需要用LED时不要一个个写寄存器了，直接封装LED函数
//小建议5：系统初始化可以放在初始化区最前面
//小建议6：输出线性DA时，注意两个整数相除是整除（仅为0或1）

#include <STC15F2K60S2.H>
#include <string.h>
#include "Timer1.h"
#include "Timer0.h"
#include "SEG.h"
#include "Init.h"
#include "MatrixKey.h"
#include "PCF8591.h"
#include "DS1302.h"
#include "LED.h"

/*枚举定义区*/
typedef enum{
	Frequency=0,
	Parameter,
	Time,
	Echo
}Display_Mode_t;	//显示界面

typedef enum{
	Over=0,
	Adjust
}Parameter_Mode_t;	//参数界面

typedef enum{
	Frequency_Echo=0,
	Time_Echo
}Echo_Mode_t;	//回显界面

/*枚举声明区*/
Display_Mode_t Display_Mode;
Parameter_Mode_t Parameter_Mode;
Echo_Mode_t Echo_Mode;

/*bit位声明区*/
bit DA_Flag,EA_Temp;	//DA_Flag配合DA_T1cnt达到每100ms输出一次DA的目的，EA_Temp用于规范化保护部分主循环程序
bit LED_Blink;			//LED_Blink用于表示LED闪烁的状态（定时器每200ms执行LED_Blink=!LED_Blink，再将LED_Blink赋值给LED数组）

/*数组声明区*/
unsigned char SEG_Num[]={'#',10,10,10,10,10,10,10,10};	//SEG_Num表示数码管对应位的段选显示，其中10~16表示"空 H F A - P L"
unsigned char Freq_Max_Time[3]={0};	//Freq_Max_Time用于记录最大频率出现的时间
unsigned char LED_Buf[8]={0};	//LED_Buf表示L1~L8的状态，1表示亮，0表示灭
unsigned char RTC_Num[3]={0};		//RTC_Num表示实时时钟值

/*char变量声明区*/
unsigned char i,Key_T1cnt,NE555_T1cnt,DA_T1cnt,LED_T1cnt;	//i用于数码管位选及SEG_Num下标，剩下均为对应模块计数器，控制调用的频率
unsigned char KeyNum;	//KeyNum表示矩阵按键键值

int Adjust_Parameter,Adjust_Parameter_Temp;	//Adjust_Parameter表示校准值（可为负数），Adjust_Parameter_Temp表示校准值的绝对值，用于数码管显示
long Freq,Freq_Temp;		//Freq表示得到的频率，Freq_Temp表示校准后的频率（可为负数）
unsigned int Over_Parameter=2000;	//Over_Parameter表示超限参数
unsigned int Freq_Max,DA;	//Freq_Max表示最大频率，DA表示需要输出的电压值（0-500对应0V到5.0V）

void main(void)
{
	/*初始化*/
	System_Init();	//系统初始化，关闭一切模块
	Timer1_Init();	//定时器1初始化，用于中断调用一些模块
	Timer0_Init();	//定时器0初始化，仅用于记NE555的脉冲
	
	while(1)
	{
		DS1302_Read(RTC_Num);	//读取实时时钟
		
		/*读取频率的校准值，Freq_Temp是long类型，Adjust_Parameter是int类型，避免出现撕裂，暂时关闭中断*/
		EA_Temp=EA;
		EA=0;
		Freq_Temp=Freq+Adjust_Parameter;
		EA=EA_Temp;
		
		/*按键处理区*/
		KeyNum=Key_GetNum();	//得到当前键值
		if(KeyNum)
		{
			/*S4按下，切换显示模式，并将参数模式与回显模式调回默认界面*/
			if(KeyNum==4)
			{
				Display_Mode++;
				Parameter_Mode=0;
				Echo_Mode=0;
				if(Display_Mode>3)
				Display_Mode=0;
			}
			/*S5按下，在参数模式下切换显示数据（超限参数与校准值），在回显模式下切换最大频率显示与对应时间显示*/
			if(KeyNum==5)
			{
				if(Display_Mode==Parameter)
				Parameter_Mode=!Parameter_Mode;
				if(Display_Mode==Echo)
				Echo_Mode=!Echo_Mode;
			}
			/*S8按下，在参数模式下，在超限参数显示下+1000Hz，在校准值显示下+100Hz，有防溢出*/
			if(KeyNum==8&&Display_Mode==Parameter)
			{
				if(Parameter_Mode==Over&&Over_Parameter<9000)
				Over_Parameter+=1000;
				if(Parameter_Mode==Adjust&&Adjust_Parameter<900)
				Adjust_Parameter+=100;
			}
			/*S9按下，在参数模式下，在超限参数显示下-1000Hz，在校准值显示下-100Hz，有防溢出*/
			if(KeyNum==9&&Display_Mode==Parameter)
			{
				if(Parameter_Mode==Over&&Over_Parameter>1000)
				Over_Parameter-=1000;
				if(Parameter_Mode==Adjust&&Adjust_Parameter>-900)
				Adjust_Parameter-=100;
			}
		}
		
		/*显示处理区*/
		switch(Display_Mode)
		{
			/*频率显示模式*/
			case Frequency :
			{	
				/*前缀F*/
				SEG_Num[1]=12;
				SEG_Num[2]=10;
				SEG_Num[3]=10;
				
				/*Freq_Temp不为负，正常显示，并做消0处理*/
				if(Freq_Temp>=0)
				{
					if(Freq_Temp/10000==0)
					SEG_Num[4]=10;
					else
					SEG_Num[4]=Freq_Temp/10000;
					
					if(Freq_Temp/10000==0&&Freq_Temp/1000%10==0)
					SEG_Num[5]=10;	
					else
					SEG_Num[5]=Freq_Temp/1000%10;
					
					if(Freq_Temp/10000==0&&Freq_Temp/1000%10==0&&Freq_Temp/100%10==0)
					SEG_Num[6]=10;	
					else
					SEG_Num[6]=Freq_Temp/100%10;
					
					if(Freq_Temp/10000==0&&Freq_Temp/1000%10==0&&Freq_Temp/100%10==0&&Freq_Temp/10%10==0)
					SEG_Num[7]=10;
					else
					SEG_Num[7]=Freq_Temp/10%10;
					
					SEG_Num[8]=Freq_Temp%10;
				}
				/*Freq_Temp为负数，异常，显示"LL"*/
				else
				{
					SEG_Num[4]=10;
					SEG_Num[5]=10;
					SEG_Num[6]=10;
					SEG_Num[7]=16;
					SEG_Num[8]=16;
				}
				break;
			}
			/*参数显示模式*/
			case Parameter :
			{
				/*超限参数显示*/
				if(Parameter_Mode==Over)
				{
					/*前缀P1*/
					SEG_Num[1]=15;
					SEG_Num[2]=1;
					SEG_Num[3]=10;
					SEG_Num[4]=10;
					
					/*超限参数精度仅为1000，所以6，7，8位数码管始终为0*/
					SEG_Num[5]=Over_Parameter/1000;
					SEG_Num[6]=0;
					SEG_Num[7]=0;
					SEG_Num[8]=0;
				}
				/*校准值显示*/
				else
				{
					/*前缀P2*/
					SEG_Num[1]=15;
					SEG_Num[2]=2;
					SEG_Num[3]=10;
					SEG_Num[4]=10;
					
					/*校准值为负*/
					if(Adjust_Parameter<0)
					{
						SEG_Num[5]=14;	//显示'-'
						Adjust_Parameter_Temp=-Adjust_Parameter; //并得到校准值的绝对值
					}
					else
					{
						SEG_Num[5]=10;	//不显示符号
						Adjust_Parameter_Temp=Adjust_Parameter;	//得到校准值绝对值
					}
					
					/*显示校准值，仍需消0处理（需要显示0而不是000）*/
					if(Adjust_Parameter_Temp/100==0)
					SEG_Num[6]=10;
					else
					SEG_Num[6]=Adjust_Parameter_Temp/100;
					
					if(Adjust_Parameter_Temp/100==0&&Adjust_Parameter_Temp/10%10==0)
					SEG_Num[7]=10;
					else
					SEG_Num[7]=Adjust_Parameter_Temp/10%10;
					
					SEG_Num[8]=0;
				}
				break;
			}
			/*时间显示模式*/
			case Time :
			{
				SEG_Num[1]=RTC_Num[0]/10;
				SEG_Num[2]=RTC_Num[0]%10;
				SEG_Num[3]=14;
				SEG_Num[4]=RTC_Num[1]/10;
				SEG_Num[5]=RTC_Num[1]%10;
				SEG_Num[6]=14;
				SEG_Num[7]=RTC_Num[2]/10;
				SEG_Num[8]=RTC_Num[2]%10;
				break;
			}
			/*回显显示模式*/
			case Echo :
			{
				/*最大频率显示*/
				if(Echo_Mode==Frequency_Echo)
				{
					/*前缀HF*/
					SEG_Num[1]=11;
					SEG_Num[2]=12;
					SEG_Num[3]=10;
					
					/*显示最大频率，并做消0处理*/
					if(Freq_Max/10000==0)
					SEG_Num[4]=10;
					else
					SEG_Num[4]=Freq_Max/10000;
					
					if(Freq_Max/10000==0&&Freq_Max/1000%10==0)
					SEG_Num[5]=10;	
					else
					SEG_Num[5]=Freq_Max/1000%10;
					
					if(Freq_Max/10000==0&&Freq_Max/1000%10==0&&Freq_Max/100%10==0)
					SEG_Num[6]=10;	
					else
					SEG_Num[6]=Freq_Max/100%10;
					
					if(Freq_Max/10000==0&&Freq_Max/1000%10==0&&Freq_Max/100%10==0&&Freq_Max/10%10==0)
					SEG_Num[7]=10;
					else
					SEG_Num[7]=Freq_Max/10%10;
					
					SEG_Num[8]=Freq_Max%10;
				}
				/*最大频率对应的时间显示*/
				else
				{
					/*前缀HA*/
					SEG_Num[1]=11;
					SEG_Num[2]=13;
					
					SEG_Num[3]=Freq_Max_Time[0]/10;
					SEG_Num[4]=Freq_Max_Time[0]%10;
					SEG_Num[5]=Freq_Max_Time[1]/10;
					SEG_Num[6]=Freq_Max_Time[1]%10;
					SEG_Num[7]=Freq_Max_Time[2]/10;
					SEG_Num[8]=Freq_Max_Time[2]%10;
				}
				break;
			}
		}
		/*DA值输出区*/
		if(DA_Flag)
		{
			/*输出当前DA值，并关闭中断避免影响I2C通信*/
			EA_Temp=EA;
			EA=0;
			DA_Send(DA*51.0f/100);
			EA=EA_Temp;
			
			DA_Flag=0;
		}
		
		/*最大频率及时间读取区*/
		if(Freq_Temp>Freq_Max)
		{
			Freq_Max=Freq_Temp;					//得到最大频率
			strncpy(Freq_Max_Time,RTC_Num,3);	//得到最大频率对应的时间
		}
		
		/*DA值刷新区*/
		if(Freq_Temp<=500&&Freq_Temp>=0)	//当前频率校准值不足500Hz但为正数
		DA=100;		//输出1.0V
		else if(Freq_Temp<0)	//频率校准值异常
		DA=0;		//输出0V
		else if(Freq_Temp>500&&Freq_Temp<=Over_Parameter)	//在500Hz到超限参数之间
		DA=100+(((float)(Freq_Temp)-500)/((float)(Over_Parameter)-500)*400);	//得到对应线性电压（1.0V~5.0V）
		else if(Freq_Temp>Over_Parameter)	//频率校准值超限
		DA=500;		//输出5.0V
		
		/*LED显示区，中断中有对寄存器操作，此处需关闭中断*/
		EA_Temp=EA;
		EA=0;
		LED_Disp(LED_Buf);
		EA=EA_Temp;
	}
}

/*数码管处理函数*/
void SEG_Process(void)
{
	if(++i>8)i=1;	//位选及SEG_Num下标，快速依次从1~8刷新
	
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
	
	/*按键扫描周期，每10ms进行一次扫描*/
	if(++Key_T1cnt>=10)
	{
		Key_Loop();
		Key_T1cnt=0;
	}
	
	/*NE555读取周期，每200ms得到一次Freq*/
	if(++NE555_T1cnt>=200)
	{
		NE555_T1cnt=0;
		
		/*读取T0计数器需暂时关闭计数TR0*/
		TR0=0;
		Freq=(unsigned int)TH0<<8|TL0;	//先将TH0转换为16为再合并
		Freq*=5;
		
		TH0=TL0=0;	//清零T0计数器
		TR0=1;
	}
	
	/*DA输出周期，每100ms刷新一次DA输出值*/
	if(++DA_T1cnt>=100)
	{
		DA_T1cnt=0;
		DA_Flag=1;
	}
	
	/*LED状态刷新周期，每200ms刷新一次*/
	if(++LED_T1cnt>=200)
	{
		/*对LED对应数组赋0为熄灭，赋1为常亮，赋LED_Blink闪烁变量为闪烁*/
		
		LED_T1cnt=0;
		LED_Blink=!LED_Blink;	//设置LED_Blink闪烁变量，每次进入改函数翻转一次LED_Blink，给需要闪烁的LED赋值
		
		/*L1处理区*/
		if(Display_Mode==Frequency)	//频率显示模式，需要L1闪烁
		LED_Buf[0]=LED_Blink;
		else		//退出频率显示模式时，L1需熄灭
		LED_Buf[0]=0;
		
		/*L2处理区*/
		if(Freq_Temp<0)	//频率校准为负，需要L2常亮，直接赋1
		LED_Buf[1]=1;
		else if(Freq_Temp>Over_Parameter)	//频率超限，需要L2闪烁，赋闪烁变量
		LED_Buf[1]=LED_Blink;
		else 		//其他情况均熄灭L2
		LED_Buf[1]=0;
	}
}
