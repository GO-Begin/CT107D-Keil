#include <STC15F2K60S2.H>
#include <INTRINS.h>

/*引脚声明区*/
sbit sda=P2^1;	//数据线
sbit scl=P2^0;	//时钟线

#define DELAY_TIME	2

/*I2C延时函数*/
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

/*I2C起始通信信号*/
void I2CStart(void)
{
	/*时钟线为高时，数据线由高到低*/
    sda = 1;
    scl = 1;
	I2C_Delay(DELAY_TIME);
    sda = 0;
	I2C_Delay(DELAY_TIME);
    scl = 0;    
}

/*I2C结束通信信号*/
void I2CStop(void)
{
	/*时钟线为高时，数据线从低到高*/
    sda = 0;
    scl = 1;
	I2C_Delay(DELAY_TIME);
    sda = 1;
	I2C_Delay(DELAY_TIME);
}

/*I2C发送一字节函数*/
void I2CSendByte(unsigned char byt)
{
    unsigned char i;
	
	/*时钟线为高时读取数据线，I2C高位先发*/
    for(i=0; i<8; i++){
        scl = 0;
		I2C_Delay(DELAY_TIME);
        if(byt & 0x80){
            sda = 1;
        }
        else{
            sda = 0;
        }
		I2C_Delay(DELAY_TIME);
        scl = 1;
        byt <<= 1;
		I2C_Delay(DELAY_TIME);
    }
	
    scl = 0;  
}

/*I2C接收一字节函数*/
unsigned char I2CReceiveByte(void)
{
	/*从机在时钟线为低时把数据放在数据线，主机在时钟线为高时读取数据线*/
	unsigned char da;
	unsigned char i;
	for(i=0;i<8;i++){   
		scl = 1;
		I2C_Delay(DELAY_TIME);
		da <<= 1;
		if(sda) 
			da |= 0x01;
		scl = 0;
		I2C_Delay(DELAY_TIME);
	}
	return da;    
}

/*I2C等待应答*/
unsigned char I2CWaitAck(void)
{
	unsigned char ackbit;
	
	/*同接收数据*/
    scl = 1;
	I2C_Delay(DELAY_TIME);
    ackbit = sda; 
    scl = 0;
	I2C_Delay(DELAY_TIME);
	
	return ackbit;
}

/*I2C发送应答*/
void I2CSendAck(unsigned char ackbit)
{
	/*0表示ACK（应答），1表示NACK（不应答）*/
    scl = 0;
    sda = ackbit; 
	I2C_Delay(DELAY_TIME);
    scl = 1;
	I2C_Delay(DELAY_TIME);
    scl = 0; 
	sda = 1;
	I2C_Delay(DELAY_TIME);
}

/*DA发送电压*/
void DA_Send(unsigned char Data)
{
	I2CStart();
	I2CSendByte(0x90);	//0x90选中PCF8591地址
	I2CWaitAck();
	I2CSendByte(0x41);	//0x41选中PCF8591的DA通道或光敏电阻通道
	I2CWaitAck();
	I2CSendByte(Data);	//发送需要转换的电压，0~255对应0~5.0V
	I2CWaitAck();
	I2CStop();
}
