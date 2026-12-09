#ifndef __MatrixKey_H
#define __MatrixKey_H

extern unsigned int Key_Now;

#define  S7  0x8000
#define  S6  0x4000
#define  S5  0x2000
#define  S4  0x1000

#define  S11 0x0800
#define  S10 0x0400
#define  S9  0x0200
#define  S8  0x0100

#define  S15 0x0080
#define  S14 0x0040
#define  S13 0x0020
#define  S12 0x0010

#define  S19 0x0008
#define  S18 0x0004
#define  S17 0x0002
#define  S16 0x0001

void Key_Loop(void);
unsigned int Key_GetPress(void);
unsigned int Key_GetRelease(void);
unsigned int Key_GetLong(void);

#endif