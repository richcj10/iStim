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

#endif // BSP_IO_H