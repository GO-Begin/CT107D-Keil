#ifndef __AT24C02_H
#define __AT24C02_H

void AT24C02_Write(unsigned char *Buf,unsigned char Address,unsigned char len);
void AT24C02_Read(unsigned char *Buf,unsigned char Address,unsigned char len);

#endif
