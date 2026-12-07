#include <STC15F2K60S2.H>

/*LED处理函数*/
void LED_Disp(unsigned char *LED)
{
	unsigned char Temp;
	/*将LED数组的八位数据合起来*/
	Temp=LED[0]<<0|LED[1]<<1|LED[2]<<2|LED[3]<<3|LED[4]<<4|LED[5]<<5|LED[6]<<6|LED[7]<<7;
	
	/*点亮LED*/
	P2=P2&0x1F|0x80;
	P0=~Temp;	//取反，使1表示亮，0表示灭
}