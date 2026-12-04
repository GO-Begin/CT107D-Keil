#include <STC15F2K60S2.H>
#include "SEG.h"
#include "Timer1.h"
#include "Init.h"
#include "MatrixKey.h"
#include "DS18B20.h"
#include "PCF8591.h"

/*数码管显示'C''H''P'*/
#define C 11
#define H 12
#define P 13

/*枚举状态区*/
/*基础模式：分环境监测模式和参数设置模式*/
typedef enum{
	Environment_mode=0,
	Parameter_mode,
}MODE_t;

/*继电器操作模式：分自动操作和手动操作*/
typedef enum{
	Auto=0,
	Manual
}Relay_t;

/*参数设置类型：分温度限制设置和光照限制设置*/
typedef enum{
	Temperature=0,
	Sun
}Parameter_t;

/*继电器状态：分关闭和打开*/
typedef enum{
	Relay_OFF=0,
	Relay_ON
}Relay_State_t;

/*温度状态：分正常状态和异常状态*/
typedef enum{
	Temperature_OK=0,
	Temperature_Over
}Temperature_State_t;

/*光照状态：分正常状态和低光状态*/
typedef enum{
	Sun_OK=0,
	Sun_Low
}Sun_State_t;

/*标志位声明区*/
bit EA_Temp;		//用于记下EA状态，保护主循环时避免误关中断
bit AD_ReadOK;		//用于记下AD读写函数的返回值（0或1），确定I2C通信是否正确
bit AD_Flag;		//AD在定时器中的标志位，确保至少100ms读取一次AD
bit DS18B20_Flag;	//DS18B20在定时器的标志位，确保至少750ms读取一次温度转化值
bit Manual_Relay_Flag;

/*数组变量声明区*/
unsigned char SEG_Num[]={'#',10,10,10,10,10,10,10,10};	//数码管段选数组，0~9对应数字，10对应空，11~13对应'C''H''P'

/*变量声明区*/
unsigned char i;		//i用于数码管位选与SEG_Num的下标
unsigned char Key_T1cnt,MatrixKey_Num;	//Key_T1cnt用于控制每10ms扫描一次矩阵按键，MatrixKey_Num表示键值
unsigned char AD_T1cnt;		//AD_T1cnt配合AD_Flag，确保至少100ms读取一次AD
unsigned int AD3_100x,DS18B20_T1cnt;	//AD3_100x表示对应AD转化（0-5.0V）的一百倍，DS18B20_T1cnt搭配DS18B20_Flag，确保至少750ms读取一次温度转化值
float Temperature_RealTime;		//表示读取的温度
unsigned char LED=0xFF;		//需点亮LED时，通过位运算修改对应的值，在主循环最后统一点亮
unsigned char AD;	//表示AD的值，用作AD_Read函数的第二个参数，得到对应AD值（0-2.55）

unsigned int Temperature_limit=35;	//温度限制值
unsigned int Sun_limit=100;		//光度限制值

/*枚举状态声明区*/
MODE_t MODE;
Relay_t Relay_mode;
Parameter_t Parameter;
Relay_State_t Relay_State;
Temperature_State_t Temperature_State;
Sun_State_t Sun_State;

void main(void)
{
	/*初始化*/
	System_Init();
	Timer1_Init();
	
	while(1)
	{
		/*键值处理区*/
		MatrixKey_Num=Key_GetNum();	//得到实时键值
		if(MatrixKey_Num)
		{
			if(MatrixKey_Num==4)	//S4按下，切换基础模式
			{
				MODE=!MODE;
				if(MODE==Parameter_mode)	//切换参数设置模式时，默认为温度限制模式
				Parameter=Temperature;
			}
			
			if(MatrixKey_Num==5)	//S5按下，切换继电器控制模式（Manual和Auto）
			Relay_mode=!Relay_mode;
			
			if(MatrixKey_Num==6&&MODE==Parameter_mode)	//S6按下且在参数设置模式时，切换参数限制类型（Temperature和Sun）
			Parameter=!Parameter;
			
			if(MatrixKey_Num==7&&Relay_mode==Manual)	//S7按下时且在手动控制模式时，切换继电器状态（ON与OFF）
			Relay_State=!Relay_State;
			
			if(MatrixKey_Num==8&&MODE==Parameter_mode)
			{
				if(Parameter==Temperature&&Temperature_limit<40)//S8按下时且在温度限制设置界面，并Temperature在范围内，按下S8则+1
				Temperature_limit++;
				if(Parameter==Sun&&Sun_limit<500)//S8按下时且在光照限制设置界面，并Sun在范围内，按下S8则+10
				Sun_limit=Sun_limit+10;
			}
			
			if(MatrixKey_Num==9&&MODE==Parameter_mode)
			{
				if(Parameter==Temperature&&Temperature_limit>20)//S9按下时且在温度限制设置界面，并Temperature在范围内，按下S9则-1
				Temperature_limit--;
				if(Parameter==Sun&&Sun_limit>0)//S9按下时且在光照限制设置界面，并Sun在范围内，按下S9则-10
				Sun_limit=Sun_limit-10;
			}
		}
		
		/*DS18B20读取区*/
		if(DS18B20_Flag)	//标志位至少750ms置1
		{
			Temperature_RealTime=DS18B20_Read();
			if(Temperature_RealTime>Temperature_limit-2&&Temperature_RealTime<=Temperature_limit)
			Temperature_State=Temperature_OK;	//Temperature_limit-2<Temperature_RealTime≤Temperature_limit则在正常范围内
			else if(Temperature_RealTime>Temperature_limit)
			Temperature_State=Temperature_Over;	//否则温度异常
		}
		
		/*AD读取区*/
		if(AD_Flag)		//标志位至少100ms置1
		{
			EA_Temp=EA;
			EA=0;
			AD_ReadOK=AD_Read(0x43,&AD);	//保护I2C通信正常不被中断干扰，防止通信异常读出0
			EA=EA_Temp;
			
			if(AD_ReadOK)	//读取正常，读取异常则不改变AD3_100x的值
			AD3_100x=AD*100/51.0f;	//将0~255的范围转化成0~500
			
			AD_Flag=0;	//及时清空标志位
			
			/*对得到的AD值进行判断*/
			if(AD3_100x<Sun_limit)
			Sun_State=Sun_Low;	//低于设定光照限制则进入低光模式
			else
			Sun_State=Sun_OK;	//否则进入正常模式
		}
		
		/*对基础模式做出不同显示*/
		switch(MODE)
		{
			/*环境监测模式显示*/
			case Environment_mode:
			{
				SEG_Num[1]=C;
				SEG_Num[2]=(unsigned int)(Temperature_RealTime*10)/100;
				SEG_Num[3]=(unsigned int)Temperature_RealTime%10+'.';
				SEG_Num[4]=(unsigned int)(Temperature_RealTime*10)%10;
				SEG_Num[5]=H;
				SEG_Num[6]=AD3_100x/100;
				SEG_Num[7]=AD3_100x/10%10;
				SEG_Num[8]=AD3_100x%10;
				break;
			}
			/*参数设置模式显示*/
			case Parameter_mode:
			{
				if(Parameter==Temperature)	//温度限制界面显示
				{
					SEG_Num[1]=P;
					SEG_Num[2]=C;
					SEG_Num[3]=10;
					SEG_Num[4]=10;
					SEG_Num[5]=10;
					SEG_Num[6]=10;
					SEG_Num[7]=Temperature_limit/10;
					SEG_Num[8]=Temperature_limit%10;
				}
				
				if(Parameter==Sun)	//光度限制模式显示
				{
					SEG_Num[1]=P;
					SEG_Num[2]=H;
					SEG_Num[3]=10;
					SEG_Num[4]=10;
					SEG_Num[5]=10;
					SEG_Num[6]=Sun_limit/100;
					SEG_Num[7]=Sun_limit/10%10;
					SEG_Num[8]=Sun_limit%10;
				}
				break;
			}
		}
		
		/*继电器状态*/
		switch(Relay_State)
		{
			case Relay_OFF:
			{
				EA_Temp=EA;
				EA=0;
				P2=P2&0x1F|0xA0;	//对寄存器操作，需关闭中断
				P0=0x00;
				EA=EA_Temp;
				
				LED|=0x80;	//位操作对应LED灯
				break;
			}
			case Relay_ON:
			{
				EA_Temp=EA;
				EA=0;
				P2=P2&0x1F|0xA0;	//对寄存器操作，需关闭中断
				P0=0x10;
				EA=EA_Temp;
				
				LED&=0x7F;	//位操作对应LED灯
				break;
			}
		}
		
		/*温度状态*/
		switch(Temperature_State)
		{
			case Temperature_OK:
			{
				LED|=0x01;	//温度正常，位操作对应LED灯
				break;
			}
			case Temperature_Over:
			{
				LED&=0xFE;	//温度异常，位操作对应LED灯
				break;
			}
		}
		
		/*继电器自动模式下对光照状态做出处理*/
		if(Relay_mode==Auto)
		{
			switch(Sun_State)
			{
				case Sun_OK:	//光照正常
				{
					Relay_State=Relay_OFF;	//关闭继电器
					LED|=0x02;	//位操作对应LED灯
					break;
				}
				case Sun_Low:	//低光状态
				{
					Relay_State=Relay_ON;	//打开继电器
					LED&=0xFD;	//位操作对应LED灯
					break;
				}
			}
		}
		
		/*继电器控制模式*/
		switch(Relay_mode)
		{
			case Manual:	//手动状态
			{
				LED|=0x04;	//位操作对应LED灯
				break;
			}
			case Auto:	//自动状态
			{
				LED&=0xFB;	//位操作对应LED灯
				break;
			}
		}
		
		/*统一点亮LED*/
		EA_Temp=EA;
		EA=0;
		P2=P2&0x1F|0x80;	//需操作寄存器，关闭中断
		P0=LED;
		EA=EA_Temp;
	}
}

/*数码管处理函数*/
void SEG_Process(void)
{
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
	/*每10ms扫描一次矩阵按键*/
	Key_T1cnt++;
	if(Key_T1cnt>=10)
	{
		Key_T1cnt=0;
		MatrixKey_loop();
	}
	
	/*每100ms读取一次AD值*/
	AD_T1cnt++;
	if(AD_T1cnt>=100)
	{
		AD_T1cnt=0;
		AD_Flag=1;
	}
	
	/*每750ms读取一次温度转换值*/
	DS18B20_T1cnt++;
	if(DS18B20_T1cnt>=750)
	{
		DS18B20_Flag=1;
		DS18B20_T1cnt=0;
	}
	
	/*数码管处理函数*/
	SEG_Process();
}