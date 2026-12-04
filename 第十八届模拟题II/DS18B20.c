#include <STC15F2K60S2.H>

sbit DQ=P1^4;	//单总线

unsigned char High,Low;		//温度的高低8位

/*单总线延迟函数*/
void Delay_OneWire(unsigned int t)  
{
	unsigned char i;
	while(t--){
		for(i=0;i<12;i++);
	}
}

/*单总线写入函数*/
void Write_DS18B20(unsigned char dat)
{
	unsigned char i;
	for(i=0;i<8;i++)
	{
		/*对传输数据部分关闭中断*/
		EA=0;
		DQ = 0;
		DQ = dat&0x01;
		EA=1;
		
		Delay_OneWire(5);
		/*对传输数据部分关闭中断*/
		EA=0;
		DQ = 1;
		dat >>= 1;
		EA=1;
	}
	Delay_OneWire(5);
}

/*单总线读取函数*/
unsigned char Read_DS18B20(void)
{
	unsigned char i;
	unsigned char dat;
  
	for(i=0;i<8;i++)
	{
		/*对读取部分关闭中断*/
		EA=0;
		DQ = 0;
		dat >>= 1;
		DQ = 1;
		
		if(DQ)
		{
			dat |= 0x80;
		}
		EA=1;
		
		Delay_OneWire(5);
	}
	return dat;
}

/*DS18B20初始化函数*/
bit init_ds18b20(void)
{
  	bit initflag = 0;
  	
  	DQ = 1;
  	Delay_OneWire(12);
  	DQ = 0;
  	Delay_OneWire(80);
  	DQ = 1;
  	Delay_OneWire(10); 
    initflag = DQ;     
  	Delay_OneWire(5);
  
  	return initflag;
}

/*读取DS18B20温度转化值*/
float DS18B20_Read(void)
{
	init_ds18b20();		//初始化
	Write_DS18B20(0xCC);//跳过ROM选择
	Write_DS18B20(0x44);//开启温度转换
	
	init_ds18b20();		//初始化
	Write_DS18B20(0xCC);//跳过ROM选择
	Write_DS18B20(0xBE);//读取温度转换
	
	Low=Read_DS18B20();	//先读低八位
	High=Read_DS18B20();//再读高八位
	
	return (High<<8|Low)*0.0625f;	//返回对应温度
}
