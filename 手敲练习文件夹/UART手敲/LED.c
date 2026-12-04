#include <STC15F2K60S2.H>

/*LED处理函数*/
void LED(unsigned char *led)
{
	/*将每个LED的状态放在Temp中*/
	unsigned char Temp;
	Temp=led[0]<<0|led[1]<<1|led[2]<<2|led[3]<<3|led[4]<<4|led[5]<<5|led[6]<<6|led[7]<<7;
	
	/*操作P0寄存器，防止中断也操作P0寄存器造成干扰，关闭EA*/
	EA=0;
	P2=P2&0x1F|0x80;
	P0=~Temp;	//因实际0表示亮，1表示灭，这里取反，使1表示亮，0表示灭
	EA=1;
}