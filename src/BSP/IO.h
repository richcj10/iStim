#ifndef IO_H
#define IO_H

void InitIO();
char ReadTrigger();
char ReadSwitch1();
char ReadSwitch2();
void Write5VEnable(char state);
void WriteBoostEnable(char state);
void WriteDacLoad(char state);
void WriteScreenReset(char state);
char ReadChgStat1();
char ReadChgStat2();
void WriteOutputKill(char state);
void WriteSnkEn1(char state);
void WriteSnkEn2(char state);
void WriteSrcEn1(char state);
void WriteSrcEn2(char state);
void WriteRst(char state);
void WriteTrg(char state);
char ReadDcInPg();
char ReadUsbAttach();

#endif // BSP_IO_H