#include <STC15F2K60S2.H>
#include <INTRINS.h>

sbit SCL=P2^0;
sbit SDA=P2^1;

#define DELAY_TIME	2

//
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

//
void I2CStart(void)
{
    SDA = 1;
    SCL = 1;
	I2C_Delay(DELAY_TIME);
    SDA = 0;
	I2C_Delay(DELAY_TIME);
    SCL = 0;    
}

//
void I2CStop(void)
{
    SDA = 0;
    SCL = 1;
	I2C_Delay(DELAY_TIME);
    SDA = 1;
	I2C_Delay(DELAY_TIME);
}

//
void I2CSendByte(unsigned char byt)
{
    unsigned char i;
	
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

//
unsigned char I2CReceiveByte(void)
{
	unsigned char da;
	unsigned char i;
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

//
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

//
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
	unsigned Temp;
	
	I2CStart();
	I2CSendByte(0x90);
	if(I2CWaitAck())goto fail;
	I2CSendByte(Address);
	if(I2CWaitAck())goto fail;
	
	I2CStart();
	I2CSendByte(0x91);
	if(I2CWaitAck())goto fail;
	I2CReceiveByte();
	I2CSendAck(0);
	Temp=I2CReceiveByte();
	I2CSendAck(1);
	I2CStop();
	
	*Value=Temp;
	return 1;
	
	fail:
	I2CStop();
	return 0;
}

void DA_Write(unsigned char Data)
{
	I2CStart();
	I2CSendByte(0x90);
	I2CWaitAck();
	I2CSendByte(0x41);
	I2CWaitAck();
	I2CSendByte(Data);
	I2CWaitAck();
	I2CStop();
}
