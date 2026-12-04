#ifndef __MatrixKey_H
#define __MatrixKey_H

typedef enum{
	KEY_IDLE=0,
	KEY_DEBOUNCE_DOWN,
	KEY_PRESSED,
	KEY_DEBOUNCE_UP
}KeyState_t;

typedef struct{
	KeyState_t state;
	unsigned char count;
	unsigned char temp_val;
}Key_t;

extern Key_t MatrixKey;
extern volatile unsigned char Key_Event;

void MatrixKey_Scan_StateMachine(Key_t *key);

#endif
