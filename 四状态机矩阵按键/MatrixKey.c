#include <STC15F2K60S2.H>
#include "MatrixKey.h"

volatile unsigned char Key_Event=0;
Key_t MatrixKey={KEY_IDLE,0,0};

unsigned char MatrixKey_GetState(void)
{
	unsigned char KeyNum=0;
	P30=1;P31=1;P32=1;P33=1;
	P44=1;P42=1;P35=1;P34=1;
	
	P44=0;
	if(P30==0)KeyNum=7;
	if(P31==0)KeyNum=6;
	if(P32==0)KeyNum=5;
	if(P33==0)KeyNum=4;
	P44=1;
	
	P42=0;
	if(P30==0)KeyNum=11;
	if(P31==0)KeyNum=10;
	if(P32==0)KeyNum=9;
	if(P33==0)KeyNum=8;
	P42=1;
	
	P35=0;
	if(P30==0)KeyNum=15;
	if(P31==0)KeyNum=14;
	if(P32==0)KeyNum=13;
	if(P33==0)KeyNum=12;
	P35=1;
	
	P34=0;
	if(P30==0)KeyNum=19;
	if(P31==0)KeyNum=18;
	if(P32==0)KeyNum=17;
	if(P33==0)KeyNum=16;
	P34=1;
	
	return KeyNum;
}

void MatrixKey_Scan_StateMachine(Key_t *key)
{
	unsigned char current_val=MatrixKey_GetState();;
	
	switch(key->state)
	{
		case KEY_IDLE :
			if(current_val!=0)
			{
				key->state=KEY_DEBOUNCE_DOWN;
				key->count=0;
				key->temp_val=current_val;
			}
			break;
			
		case KEY_DEBOUNCE_DOWN :
			if(current_val!=0&&key->temp_val==current_val)
			{
				key->count++;
				if(key->count>=2)
				{
					key->state=KEY_PRESSED;
					Key_Event=current_val;
				}
			}
			else
			{
				key->state=KEY_IDLE;
			}
			break;
			
		case KEY_PRESSED :
			if(current_val==0)
			{
				key->state=KEY_DEBOUNCE_UP;
				key->count=0;
			}
			else
			{
				if(current_val!=key->temp_val)
				key->state=KEY_IDLE;
			}
			break;
			
		case KEY_DEBOUNCE_UP :
			if(current_val==0)
			{
				key->count++;
				if(key->count>=2)
				{
					key->state=KEY_IDLE;
					key->count=0;
				}
			}
			else
			key->state=KEY_PRESSED;
			break;
	}
}