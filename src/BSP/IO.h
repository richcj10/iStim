#ifndef IO_H
#define IO_H

// ---- Interrupt Callback Type ----
// Callback function pointer type for GPIO interrupts
// Parameters: user_data - optional data passed when registering callback
typedef void (*gpio_callback_t)(void *user_data);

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

// ---- Display (DT010ATFT) I/O Control ----
void WriteDisplayDC(char state);   // Data/Command pin control (P1.06)
void WriteDisplayCS(char state);   // Chip Select pin control (P1.07)

// ---- Accelerometer Interrupt Control ----

/**
 * Register a callback function for accelerometer interrupt (P0.16)
 * @param callback Function pointer to call when interrupt fires
 * @param user_data Optional user data to pass to callback
 * @return 0 on success, negative error code on failure
 */
int RegisterAccelInterrupt(gpio_callback_t callback, void *user_data);

/**
 * Enable the accelerometer interrupt
 * @return 0 on success, negative error code on failure
 */
int EnableAccelInterrupt(void);

/**
 * Disable the accelerometer interrupt
 * @return 0 on success, negative error code on failure
 */
int DisableAccelInterrupt(void);

/**
 * Read current state of accelerometer interrupt pin
 * @return 1 if pin is high, 0 if low, negative on error
 */
int ReadAccelInterrupt(void);

#endif // BSP_IO_H