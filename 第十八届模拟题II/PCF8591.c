#include <STC15F2K60S2.H>
#include <INTRINS.h>

sbit SCL=P2^0;	//I2C时钟线
sbit SDA=P2^1;	//I2C数据线

#define DELAY_TIME	2	//设定为2，进行一次通信大概需0.55ms，对整个通信关闭中断也不会干扰数码管扫描

/*I2C专业延时函数*/
static void I2C_Delay(unsigned char n)
{
    do
    {
        _nop_();_nop_();_nop_();_nop_();_nop_();
        _nop_();_nop_();_nop_();_nop_();_nop_();
        _nop_();_nop_();_nop_();_nop_();_nop_();		
    }
    while(n--);      	
}

/*I2C起始函数*/
void I2CStart(void)
{
	/*在时钟线居高时拉低数据线，准备通信*/
    SDA = 1;
    SCL = 1;
	I2C_Delay(DELAY_TIME);
    SDA = 0;
	I2C_Delay(DELAY_TIME);
    SCL = 0;   //需拉低时钟线，便于发送第一个bit 
}

/*I2C终止函数*/
void I2CStop(void)
{
	/*在时钟线居高时拉高数据线，通信结束*/
    SDA = 0;
    SCL = 1;
	I2C_Delay(DELAY_TIME);
    SDA = 1;
	I2C_Delay(DELAY_TIME);
}

/*I2C发送1个字节函数*/
void I2CSendByte(unsigned char byt)
{
    unsigned char i;
	
	/*时钟线高电平读取SDA数据*/
    for(i=0; i<8; i++){
        SCL = 0;
		I2C_Delay(DELAY_TIME);
        if(byt & 0x80){
            SDA = 1;
        }
        else{
            SDA = 0;
        }
		I2C_Delay(DELAY_TIME);
        SCL = 1;
        byt <<= 1;
		I2C_Delay(DELAY_TIME);
    }
	
    SCL = 0;  
}

/*I2C接收1字节函数*/
unsigned char I2CReceiveByte(void)
{
	unsigned char da;
	unsigned char i;
	
	/*释放数据线，时钟线高电平时读取SDA*/
	for(i=0;i<8;i++){   
		SCL = 1;
		I2C_Delay(DELAY_TIME);
		da <<= 1;
		if(SDA) 
			da |= 0x01;
		SCL = 0;
		I2C_Delay(DELAY_TIME);
	}
	return da;    
}

/*等待应答函数，返回0则正常应答，返回1则无应答*/
unsigned char I2CWaitAck(void)
{
	unsigned char AckBit;
	
    SCL = 1;
	I2C_Delay(DELAY_TIME);
    AckBit = SDA; 
    SCL = 0;
	I2C_Delay(DELAY_TIME);
	
	return AckBit;
}

/*发送应答函数，发送0表示还要接着发数据，发送1表示接收结束*/
void I2CSendAck(unsigned char AckBit)
{
    SCL = 0;
    SDA = AckBit; 
	I2C_Delay(DELAY_TIME);
    SCL = 1;
	I2C_Delay(DELAY_TIME);
    SCL = 0; 
	SDA = 1;
	I2C_Delay(DELAY_TIME);
}

unsigned char AD_Read(unsigned char Address,unsigned char *Value)
{
	unsigned char Temp;
	
	I2CStart();
	I2CSendByte(0x90);	//选中PCF8591地址
	if(I2CWaitAck())goto fail;	//无应答则返回0
	I2CSendByte(Address);	//选择PCF8591对应转换方式（0x41为光敏电阻，0x43为滑动变阻器）
	if(I2CWaitAck())goto fail;	//无应答则返回0
	
	I2CStart();
	I2CSendByte(0x91);	//选中读取地址
	if(I2CWaitAck())goto fail;	//无应答则返回0
	
	I2CReceiveByte();	//空接收，保证本次接收到的都是最新的值
	I2CSendAck(0);
	
	Temp=I2CReceiveByte();	//最新的转换值
	I2CSendAck(1);
	I2CStop();
	
	*Value=Temp;	//赋值，得到转换值
	return 1;	//返回1，表示通信正常
	
	fail:
	I2CStop();	//仍需结束通信
	return 0;	//返回0，表示通信异常
}
