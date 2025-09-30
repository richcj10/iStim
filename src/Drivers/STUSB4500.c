#include "STUSB4500.h"
#include "../BSP/I2C.h"
#include <stdio.h>
#include <math.h>
#include <zephyr/kernel.h>

char sector[5][8];
char readSectors = 0;

void InitstUSB4500()
{
    char CheckByte[2];
    int I2CError = i2c_read_reg8(STUSB4500_I2C_ADDR, STUSB_REG_DEVICE_ID, CheckByte, 1); // WHO_AM_I register
    if(I2CError != 0){
        printf("I2C Error: %d\n", I2CError);
        return;
    }
    else{
        if(CheckByte[0] == STUSB_DEVICE_ID){
            printf("STUSB Detected!\n");
            //lis2du12_config(LIS2DU12_ODR_100, LIS2DU12_BW_ODR_2, LIS2DU12_FS_2G);
        } else {
            printf("No STUSB Detected!\n");
            printf("STUSB Return: %02x\n", CheckByte[0]);
        }
    }
}

void STUSB4500Config()
{
  //Set PDO1 to 5V/3A
  //stusb4500_setCurrent(1, 1);

  //Set PDO2 to 9V/3A
  stusb4500_setVoltage(2, 9);
  stusb4500_setCurrent(2, 2);
  stusb4500_setUpperVoltageLimit(2, 20); //Set OVP to 9.5V
  stusb4500_setLowerVoltageLimit(2, 20); //Set UVP to 8.5V

  //Set PDO3 to 12V/3A
  stusb4500_setVoltage(3, 9);
  stusb4500_setCurrent(3, 2);
  stusb4500_setUpperVoltageLimit(3, 20); //Set OVP to 12.5V
  stusb4500_setLowerVoltageLimit(3, 20); //Set UVP to 11.5V

  //Set number of PDOs to 3
  //stusb4500_setUsbCommCapable(1);
  //stusb4500_setPowerAbove5vOnly(0); // if set true it will only charge w/ +9v, it will never work with a computer
  stusb4500setPdoNumber(3);
  //stusb4500_setFlexCurrent(2.0); //Set the flexible current to 3A
  //stusb4500_write(0); //Write new PDO values to NVM
  //stusb4500_write(0); //Write new PDO values to NVM
  //printf("PDO2 V: %f A: %f\n", stusb4500_getVoltage(2), stusb4500_getCurrent(2));
  //printf("PDO3 V: %f A: %f\n", stusb4500_getVoltage(3), stusb4500_getCurrent(3));
}

void STUSB450Debug(){
    //printf("PDO1 V: %f A: %f\n", stusb4500_getVoltage(1), stusb4500_getCurrent(1));
    //printf("PDO2 V: %f A: %f\n", stusb4500_getVoltage(2), stusb4500_getCurrent(2));
    //printf("PDO3 V: %f A: %f\n", stusb4500_getVoltage(3), stusb4500_getCurrent(3));
    //stusb4500setPdoNumber(2);
    //stusb4500_setVoltage(2,9.0);
    //stusb4500_setCurrent(2,1);
    //stusb4500_setVoltage(3,9.0);
    //stusb4500_setCurrent(3,2.0);
    stusb4500_softReset();
}

void stusb4500_write(char defaultVals)
{
  if(defaultVals == 0)
  {
  	char nvmCurrent[] = { 0, 0, 0};
  	double voltage[] = { 0, 0, 0};

  	long digitalVoltage=0;

  	//Load current values into NVM
  	for(unsigned char i=0; i<3; i++)
  	{
  	  long pdoData = stusb4500_readPDO(i+1);
  	  double current = (pdoData&0x3FF)*0.01; //The current is the first 10-bits of the 32-bit PDO register (10mA resolution)

  	  if(current > MAX_CURRENT) current = MAX_CURRENT; //Constrain current value to 5A max

  	  /*Convert current from float to 4-bit value
       -current from 0.5-3.0A is set in 0.25A steps
       -current from 3.0-5.0A is set in 0.50A steps
      */
  	  if(current < 0.5)     nvmCurrent[i] = 0;
  	  else if(current <= 3) nvmCurrent[i] = (4*current)-1;
  	  else                  nvmCurrent[i] = (2*current)+5;


  	  digitalVoltage = (pdoData>>10)&0x3FF; //The voltage is bits 10:19 of the 32-bit PDO register
  	  voltage[i] = digitalVoltage/20.0; //Voltage has 50mV resolution

  	  // Make sure the minimum voltage is between 5-20V
  	  if(voltage[i] < 5.0)       voltage[i] = 5.0;
  	  else if(voltage[i] > 20.0) voltage[i] = 20.0;
  	}

  	// load current for PDO1 (sector 3, byte 2, bits 4:7)
    sector[3][2] &= 0x0F;             //clear bits 4:7
    sector[3][2] |= (nvmCurrent[0]<<4);    //load new amperage for PDO1

    // load current for PDO2 (sector 3, byte 4, bits 0:3)
    sector[3][4] &= 0xF0;             //clear bits 0:3
    sector[3][4] |= nvmCurrent[1];     //load new amperage for PDO2

    // load current for PDO3 (sector 3, byte 5, bits 4:7)
    sector[3][5] &= 0x0F;           //clear bits 4:7
    sector[3][5] |= (nvmCurrent[2]<<4);  //set amperage for PDO3

    // The voltage for PDO1 is 5V and cannot be changed

    // PDO2
	// Load voltage (10-bit)
	// -bit 9:2 - sector 4, byte 1, bits 0:7
	// -bit 0:1 - sector 4, byte 0, bits 6:7	
	digitalVoltage = voltage[1] * 20;          //convert votlage to 10-bit value
	sector[4][0] &= 0x3F;                        //clear bits 6:7
	sector[4][0] |= ((digitalVoltage&0x03)<<6);  //load voltage bits 0:1 into bits 6:7
	sector[4][1] = (digitalVoltage>>2);          //load bits 2:9

    // PDO3
    // Load voltage (10-bit)
    // -bit 8:9 - sector 4, byte 3, bits 0:1
    // -bit 0:7 - sector 4, byte 2, bits 0:7
    digitalVoltage = voltage[2] * 20;   //convert voltage to 10-bit value
    sector[4][2] = 0xFF & digitalVoltage; //load bits 0:7
    sector[4][3] &= 0xFC;                 //clear bits 0:1
    sector[4][3] |= (digitalVoltage>>8);  //load bits 8:9

    
    // Load highest priority PDO number from memory
    char Buffer[1];
    i2c_read_reg8(STUSB4500_I2C_ADDR, STUSB_REG_DPM_PDO_NUMB, Buffer, 1);
  
    //load PDO number (sector 3, byte 2, bits 2:3) for NVM saving
    sector[3][2] &= 0xF9;
    sector[3][2] |= (Buffer[0]<<1);


	stusb4500_CUST_EnterWriteMode(SECTOR_0 | SECTOR_1  | SECTOR_2 | SECTOR_3  | SECTOR_4 );
    CUST_WriteSector(0,&sector[0][0]);
    CUST_WriteSector(1,&sector[1][0]);
    CUST_WriteSector(2,&sector[2][0]);
    CUST_WriteSector(3,&sector[3][0]);
    CUST_WriteSector(4,&sector[4][0]);
    CUST_ExitTestMode();
  }
  else
  {
	char default_sector[5][8] = 
    {
      {0x00,0x00,0xB0,0xAA,0x00,0x45,0x00,0x00},
      {0x10,0x40,0x9C,0x1C,0xFF,0x01,0x3C,0xDF},
      {0x02,0x40,0x0F,0x00,0x32,0x00,0xFC,0xF1},
      {0x00,0x19,0x56,0xAF,0xF5,0x35,0x5F,0x00},
      {0x00,0x4B,0x90,0x21,0x43,0x00,0x40,0xFB}
    };
  
	stusb4500_CUST_EnterWriteMode(SECTOR_0 | SECTOR_1  | SECTOR_2 | SECTOR_3  | SECTOR_4 );
    CUST_WriteSector(0,&default_sector[0][0]);
    CUST_WriteSector(1,&default_sector[1][0]);
    CUST_WriteSector(2,&default_sector[2][0]);
    CUST_WriteSector(3,&default_sector[3][0]);
    CUST_WriteSector(4,&default_sector[4][0]);
    CUST_ExitTestMode();
  }
  
}

long stusb4500_readPDO(char pdo_numb)
{
  long pdoData=0;
  char Buffer[4];

  //PDO1:0x85, PDO2:0x89, PDO3:0x8D
  i2c_read_reg8(STUSB4500_I2C_ADDR, 0x85 + ((pdo_numb-1)*4), Buffer, 4);

  //Combine the 4 buffer bytes into one 32-bit integer
  for(unsigned char i=0; i<4; i++)
  {
    long tempData = Buffer[i];
    tempData = (tempData<<(i*8));
    pdoData += tempData;
  }

  return pdoData;
}

void stusb4500_writePDO(char pdo_numb, long pdoData)
{
  char Buffer[4];

  Buffer[0] = (pdoData)    & 0xFF;
  Buffer[1] = (pdoData>>8) & 0xFF;
  Buffer[2] = (pdoData>>16)& 0xFF;
  Buffer[3] = (pdoData>>24)& 0xFF;

  i2c_write_reg8(STUSB4500_I2C_ADDR, 0x85 + ((pdo_numb-1)*4), Buffer, 4);
}


void stusb4500_setVoltage(char pdo_numb, float voltage)
{
  if(pdo_numb < 1) pdo_numb = 1;
  else if(pdo_numb > 3) pdo_numb = 3;

  //Constrain voltage variable to 5-20V
  if(voltage < 5) voltage = 5;
  else if(voltage > 20) voltage = 20;

  // Load voltage to volatile PDO memory (PDO1 needs to remain at 5V)
  if(pdo_numb == 1) voltage = 5;
  
  voltage *= 20; 

  //Replace voltage from bits 10:19 with new voltage
  long pdoData = stusb4500_readPDO(pdo_numb);

  pdoData &= ~(0xFFC00);
  pdoData |= ((long)(voltage)<<10);

  stusb4500_writePDO(pdo_numb, pdoData);
}

float stusb4500_getVoltage(char pdo_numb)
{
  float voltage=0;
  uint32_t pdoData = stusb4500_readPDO(pdo_numb);

  pdoData = (pdoData>>10)&0x3FF;
  voltage = pdoData / 20.0;

  return voltage;
}

void stusb4500_setCurrent(char pdo_numb, double current)
{
  // Load current to volatile PDO memory
  current /= 0.01;
  
  long intCurrent = current;
  intCurrent &= 0x3FF;

  long pdoData = stusb4500_readPDO(pdo_numb);
  pdoData &= ~(0x3FF);
  pdoData |= intCurrent;

  stusb4500_writePDO(pdo_numb, pdoData);
}

float stusb4500_getCurrent(char pdo_numb)
{
  uint32_t pdoData = stusb4500_readPDO(pdo_numb);

  pdoData &= 0x3FF;

  return pdoData * 0.01;
}

void stusb4500_setFlexCurrent(float value)
{
  //Constrain value to 0-5A
  if(value > 5) value = 5;
  else if(value < 0) value = 0;
  
  uint16_t flex_val = value*100;

  sector[4][3] &= 0x03;                 //clear bits 2:6
  sector[4][3] |= ((flex_val&0x3F)<<2); //set bits 2:6
  
  sector[4][4] &= 0xF0;                 //clear bits 0:3
  sector[4][4] |= ((flex_val&0x3C0)>>6);//set bits 0:3
}

void stusb4500_setLowerVoltageLimit(char pdo_numb, char value)
{
  //Constrain value to 5-20%
  if(value < 5) value = 5;
  else if(value > 20) value = 20;
  
  //UVLO1 fixed

  if(pdo_numb == 2) //UVLO2
  {
    //load UVLO (sector 3, byte 4, bits 4:7)
    sector[3][4] &= 0x0F;             //clear bits 4:7
    sector[3][4] |= (value-5)<<4;  //load new UVLO value
  }
  else if(pdo_numb == 3) //UVLO3
  {
    //load UVLO (sector 3, byte 6, bits 0:3)
    sector[3][6] &= 0xF0;
    sector[3][6] |= (value-5);
  }
}

void stusb4500_setUpperVoltageLimit(char pdo_numb, char value)
{
  //Constrain value to 5-20%
  if(value < 5) value = 5;
  else if(value > 20) value = 20;

  if(pdo_numb == 1) //OVLO1
  {
    //load OVLO (sector 3, byte 3, bits 4:7)
    sector[3][3] &= 0x0F;             //clear bits 4:7
    sector[3][3] |= (value-5)<<4;  //load new OVLO value
  }
  else if(pdo_numb == 2) //OVLO2
  {
    //load OVLO (sector 3, byte 5, bits 0:3)
    sector[3][5] &= 0xF0;             //clear bits 0:3
    sector[3][5] |= (value-5);     //load new OVLO value
  }
  else if(pdo_numb == 3) //OVLO3
  {
    //load OVLO (sector 3, byte 6, bits 4:7)
    sector[3][6] &= 0x0F;
    sector[3][6] |= ((value-5)<<4);
  }
}

void stusb4500_setUsbCommCapable(char value)
{
  if(value != 0) value = 1;
  
  //load USB_COMM_CAPABLE (sector 3, byte 2, bit 0)
  sector[3][2] &= 0xFE; //clear bit 0
  sector[3][2] |= (value);
}

void stusb4500_setPowerAbove5vOnly(char value)
{
  if(value != 0) value = 1;
  
  //load POWER_ONLY_ABOVE_5V (sector 4, byte 6, bit 3)
  sector[4][6] &= 0xF7; //clear bit 3
  sector[4][6] |= (value<<3); //set bit 3
}

void stusb4500setPdoNumber(char value)
{
  char Buffer[1];
  if(value > 3) value = 3;

  //load PDO number to volatile memory
  Buffer[0] = value;
  i2c_write_reg8(STUSB4500_I2C_ADDR, STUSB_REG_DPM_PDO_NUMB, Buffer,1);
}

char stusb4500_CUST_EnterWriteMode(unsigned char ErasedSector)
{
  char Buffer[1];
  
  
  Buffer[0]=FTP_CUST_PASSWORD;   /* Set Password*/
  if ( i2c_write_reg8(STUSB4500_I2C_ADDR, FTP_CUST_PASSWORD_REG, Buffer,1) != 0 )return -1;
  
  
  Buffer[0]= 0 ;   /* this register must be NULL for Partial Erase feature */
  if ( i2c_write_reg8(STUSB4500_I2C_ADDR, RW_BUFFER, Buffer,1) != 0 )return -1;

  {
    //NVM Power-up Sequence
    //After STUSB start-up sequence, the NVM is powered off.
    
    Buffer[0]= 0;  /* NVM internal controller reset */
    if ( i2c_write_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_0, Buffer,1)  != 0 ) return -1;
    
    Buffer[0]= FTP_CUST_PWR | FTP_CUST_RST_N; /* Set PWR and RST_N bits */
    if ( i2c_write_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_0, Buffer,1) != 0 ) return -1;
  }
  
  
  Buffer[0]=((ErasedSector << 3) & FTP_CUST_SER) | ( WRITE_SER & FTP_CUST_OPCODE) ;  /* Load 0xF1 to erase all sectors of FTP and Write SER Opcode */
  if ( i2c_write_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_1, Buffer,1) != 0 )return -1; /* Set Write SER Opcode */
  
  Buffer[0]=FTP_CUST_PWR | FTP_CUST_RST_N | FTP_CUST_REQ ; 
  if ( i2c_write_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_0, Buffer,1)  != 0 )return -1; /* Load Write SER Opcode */

  do
  {
      k_msleep(500);
      if ( i2c_read_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_0, Buffer,1) != 0 )return -1; /* Wait for execution */
  }
  while(Buffer[0] & FTP_CUST_REQ);

  Buffer[0]=  SOFT_PROG_SECTOR & FTP_CUST_OPCODE ;
  if ( i2c_write_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_1, Buffer,1) != 0 )return -1;  /* Set Soft Prog Opcode */

  Buffer[0]=FTP_CUST_PWR | FTP_CUST_RST_N | FTP_CUST_REQ ;
  if ( i2c_write_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_0, Buffer,1)  != 0 )return -1; /* Load Soft Prog Opcode */

  do
  {
    if ( i2c_read_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_0, Buffer,1) != 0 )return -1; /* Wait for execution */
  }
  while(Buffer[0] & FTP_CUST_REQ);

  Buffer[0]= ERASE_SECTOR & FTP_CUST_OPCODE ;
  if ( i2c_write_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_1, Buffer,1) != 0 )return -1; /* Set Erase Sectors Opcode */

  Buffer[0]=FTP_CUST_PWR | FTP_CUST_RST_N | FTP_CUST_REQ ;
  if ( i2c_write_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_0, Buffer,1)  != 0 )return -1; /* Load Erase Sectors Opcode */

  do
  {
    if ( i2c_read_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_0, Buffer,1) != 0 )return -1; /* Wait for execution */
  }
  while(Buffer[0] & FTP_CUST_REQ);  
    
  return 0;
}

char CUST_WriteSector(char SectorNumber, char* Data)
{
  char Buffer[1];
  unsigned char i;
  
  for(i=0;i<8;i++)
  {
    Buffer[0]=Data[i];
    if ( i2c_write_reg8(STUSB4500_I2C_ADDR, RW_BUFFER, Buffer,1) != 0 )return -1; /* Load data in RAM buffer */
  }
  
  Buffer[0]= SectorNumber & FTP_CUST_SECT | ( WRITE_PL & FTP_CUST_OPCODE) ;
  if ( i2c_write_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_1, Buffer,1) != 0 )return -1; /* Set Write PL Opcode */

  Buffer[0]=FTP_CUST_PWR | FTP_CUST_RST_N | FTP_CUST_REQ ;
  if ( i2c_write_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_0, Buffer,1)  != 0 )return -1; /* Load Write PL Opcode */

  do
  {
    if ( i2c_read_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_0, Buffer,1) != 0 )return -1; /* Wait for execution */
  }
  while(Buffer[0] & FTP_CUST_REQ);  

  return 0;
}

char CUST_ExitTestMode(void)
{
  char Buffer[1];
  
  Buffer[0]= 0 ;   /* this register must be NULL for Partial Erase feature */
  if ( i2c_write_reg8(STUSB4500_I2C_ADDR, RW_BUFFER, Buffer,1) != 0 )return -1;

  Buffer[0]= 0;  /* NVM internal controller reset */
  if ( i2c_write_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_0, Buffer,1)  != 0 ) return -1;
  
  Buffer[0]= FTP_CUST_PWR | FTP_CUST_RST_N; /* Set PWR and RST_N bits */
  if ( i2c_write_reg8(STUSB4500_I2C_ADDR, FTP_CTRL_0, Buffer,1) != 0 ) return -1;

  stusb4500_softReset();

  return 0;
}

void stusb4500_softReset( void )
{
  char Buffer[1];

  //Soft Reset
  Buffer[0] = 0x0D; //SOFT_RESET
  i2c_write_reg8(STUSB4500_I2C_ADDR, TX_HEADER_LOW, Buffer,1);

  Buffer[0] = 0x26; //SEND_COMMAND
  i2c_write_reg8(STUSB4500_I2C_ADDR, PD_COMMAND_CTRL, Buffer,1);
}