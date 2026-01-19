/**
  ******************************************************************************
  * @file    Templates/Inc/main.h 
  * @author  MCD Application Team
  * @brief   Header for main.c module
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2017 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
  
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __DEFINITIONS_H
#define __DEFINITIONS_H


/* Used for Preprocessor defines based on module*/
//#define STM32L452xx

/* Includes ------------------------------------------------------------------*/

#include "stdbool.h"
#include "stdint.h"


/*from nordic nRF52833:   */
/** @defgroup NRF_ERRORS_BASE Error Codes Base number definitions
 * @{ */


/**
 * @defgroup sdk_module_codes Codes reserved as identification for module where the error occurred.
 * BSP errors @{
 */
#define NRF_ERROR_MEMORY_MANAGER_ERR_BASE   (0x8100)    /**< Base address for Memory Manager related errors. */
#define NRF_ERROR_PERIPH_DRIVERS_ERR_BASE   (0x8200)    /**< Base address for Peripheral drivers related errors. */
#define NRF_ERROR_GAZELLE_ERR_BASE          (0x8300)    /**< Base address for Gazelle related errors. */
#define NRF_ERROR_BLE_IPSP_ERR_BASE         (0x8400)    /**< Base address for BLE IPSP related errors. */
#define NRF_ERROR_CRYPTO_ERR_BASE           (0x8500)    /**< Base address for crypto related errors. */
#define NRF_ERROR_FDS_ERR_BASE              (0x8600)    /**< Base address for FDS related errors. */
/** @} */


/**
 * @defgroup sdk_iot_errors Codes reserved as identification for IoT errors.
 * @{
 */
#define NRF_ERROR_IOT_ERR_BASE_START        (0xA000)
#define NRF_ERROR_IOT_ERR_BASE_STOP         (0xAFFF)
/** @} */  
   
#define NRF_ERROR_BASE_NUM      (0x0)       ///< Global error base
#define NRF_ERROR_SDM_BASE_NUM  (0x1000)    ///< SDM error base
#define NRF_ERROR_SOC_BASE_NUM  (0x2000)    ///< SoC error base
#define NRF_ERROR_STK_BASE_NUM  (0x3000)    ///< STK error base
/** @} */

#define NRF_SUCCESS                           (NRF_ERROR_BASE_NUM + 0)  ///< Successful command
#define NRF_ERROR_SVC_HANDLER_MISSING         (NRF_ERROR_BASE_NUM + 1)  ///< SVC handler is missing
#define NRF_ERROR_SOFTDEVICE_NOT_ENABLED      (NRF_ERROR_BASE_NUM + 2)  ///< SoftDevice has not been enabled
#define NRF_ERROR_INTERNAL                    (NRF_ERROR_BASE_NUM + 3)  ///< Internal Error
#define NRF_ERROR_NO_MEM                      (NRF_ERROR_BASE_NUM + 4)  ///< No Memory for operation
#define NRF_ERROR_NOT_FOUND                   (NRF_ERROR_BASE_NUM + 5)  ///< Not found
#define NRF_ERROR_NOT_SUPPORTED               (NRF_ERROR_BASE_NUM + 6)  ///< Not supported
#define NRF_ERROR_INVALID_PARAM               (NRF_ERROR_BASE_NUM + 7)  ///< Invalid Parameter
#define NRF_ERROR_INVALID_STATE               (NRF_ERROR_BASE_NUM + 8)  ///< Invalid state, operation disallowed in this state
#define NRF_ERROR_INVALID_LENGTH              (NRF_ERROR_BASE_NUM + 9)  ///< Invalid Length
#define NRF_ERROR_INVALID_FLAGS               (NRF_ERROR_BASE_NUM + 10) ///< Invalid Flags
#define NRF_ERROR_INVALID_DATA                (NRF_ERROR_BASE_NUM + 11) ///< Invalid Data
#define NRF_ERROR_DATA_SIZE                   (NRF_ERROR_BASE_NUM + 12) ///< Data size exceeds limit
#define NRF_ERROR_TIMEOUT                     (NRF_ERROR_BASE_NUM + 13) ///< Operation timed out
#define NRF_ERROR_NULL                        (NRF_ERROR_BASE_NUM + 14) ///< Null Pointer
#define NRF_ERROR_FORBIDDEN                   (NRF_ERROR_BASE_NUM + 15) ///< Forbidden Operation
#define NRF_ERROR_INVALID_ADDR                (NRF_ERROR_BASE_NUM + 16) ///< Bad Memory Address
#define NRF_ERROR_BUSY                        (NRF_ERROR_BASE_NUM + 17) ///< Busy

/**
 * @defgroup sdk_common_errors Codes reserved as identification for common errors.
 *  SDK errors @{
 */
   
/**
 * @defgroup sdk_err_base Base defined for SDK Modules
 * @{
 */
#define NRF_ERROR_SDK_ERROR_BASE         (NRF_ERROR_BASE_NUM + 0x8000)   /**< Base value defined for SDK module identifiers. */
#define NRF_ERROR_SDK_COMMON_ERROR_BASE  (NRF_ERROR_BASE_NUM + 0x0080)   /**< Base error value to be used for SDK error values. */
/** @} */   
#define NRF_ERROR_MODULE_NOT_INITIALIZED     (NRF_ERROR_SDK_COMMON_ERROR_BASE + 0x0000) ///< Module not initialized
#define NRF_ERROR_MUTEX_INIT_FAILED          (NRF_ERROR_SDK_COMMON_ERROR_BASE + 0x0001) ///< Mutex initialization failed
#define NRF_ERROR_MUTEX_LOCK_FAILED          (NRF_ERROR_SDK_COMMON_ERROR_BASE + 0x0002) ///< Mutex lock failed
#define NRF_ERROR_MUTEX_UNLOCK_FAILED        (NRF_ERROR_SDK_COMMON_ERROR_BASE + 0x0003) ///< Mutex unlock failed
#define NRF_ERROR_MUTEX_COND_INIT_FAILED     (NRF_ERROR_SDK_COMMON_ERROR_BASE + 0x0004) ///< Mutex conditional initialization failed
#define NRF_ERROR_MODULE_ALREADY_INITIALIZED (NRF_ERROR_SDK_COMMON_ERROR_BASE + 0x0005) ///< Module already initialized
#define NRF_ERROR_STORAGE_FULL               (NRF_ERROR_SDK_COMMON_ERROR_BASE + 0x0006) ///< Storage full
#define NRF_ERROR_API_NOT_IMPLEMENTED        (NRF_ERROR_SDK_COMMON_ERROR_BASE + 0x0010) ///< API not implemented
#define NRF_ERROR_FEATURE_NOT_ENABLED        (NRF_ERROR_SDK_COMMON_ERROR_BASE + 0x0011) ///< Feature not enabled
#define NRF_ERROR_IO_PENDING                 (NRF_ERROR_SDK_COMMON_ERROR_BASE + 0x0012) ///< Input/Output pending
/** @} */


/**
 * @defgroup drv_specific_errors Error / status codes specific to drivers.
 * @{
 */
#define NRF_ERROR_DRV_TWI_ERR_OVERRUN        (NRF_ERROR_PERIPH_DRIVERS_ERR_BASE + 0x0000)
#define NRF_ERROR_DRV_TWI_ERR_ANACK          (NRF_ERROR_PERIPH_DRIVERS_ERR_BASE + 0x0001)
#define NRF_ERROR_DRV_TWI_ERR_DNACK          (NRF_ERROR_PERIPH_DRIVERS_ERR_BASE + 0x0002)
/** @} */

/**
 * @defgroup ble_ipsp_errors IPSP codes
 * @brief Error and status codes specific to IPSP.
 * @{
 */
#define NRF_ERROR_BLE_IPSP_RX_PKT_TRUNCATED       (NRF_ERROR_BLE_IPSP_ERR_BASE + 0x0000)
#define NRF_ERROR_BLE_IPSP_CHANNEL_ALREADY_EXISTS (NRF_ERROR_BLE_IPSP_ERR_BASE + 0x0001)
#define NRF_ERROR_BLE_IPSP_LINK_DISCONNECTED      (NRF_ERROR_BLE_IPSP_ERR_BASE + 0x0002)
#define NRF_ERROR_BLE_IPSP_PEER_REJECTED          (NRF_ERROR_BLE_IPSP_ERR_BASE + 0x0003)
/* @} */


/**
 * @brief API Result.
 *
 * @details Indicates success or failure of an API procedure. In case of failure, a comprehensive
 *          error code indicating cause or reason for failure is provided.
 *
 *          Though called an API result, it could used in Asynchronous notifications callback along
 *          with asynchronous callback as event result. This mechanism is employed when an event
 *          marks the end of procedure initiated using API. API result, in this case, will only be
 *          an indicative of whether the procedure has been requested successfully.
 */

#define HAL_DAC_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED
#define HAL_ADC_MODULE_ENABLED
#define HAL_TIM_MODULE_ENABLED

#define NMT_Start_Nodes               0x01    
#define NMT_Stop_Nodes                0x02
#define NMT_Enter_Patient_Operation   0x03
#define NMT_Enter_X_Manual            0x04
#define NMT_Enter_Y_Manual            0x05
#define NMT_Enter_Stop_Stim           0x06    
#define NMT_Enter_Wait_Mode           0x07    /* Command to return to waiting for next */
#define NMT_Enter_Patient_Manual      0x08    /* corresponds to 'Test Patient Mode ' */
#define NMT_Enter_Produce_X_Manual    0x09
#define NMT_Do_Save_Cmd               0x0A
#define NMT_Do_Restore_Cmd            0x0B
#define NMT_Enter_Record_X            0x0C
#define NMT_Net_PDO_On                0x0D
#define NMT_Net_PDO_Off               0x0E
#define NMT_Enter_Charging_Mode       0x0F
#define NMT_Enter_RT_Stim_Mode        0xBC 
    
#define NMT_Start_SDO_Graph           0xA1
#define NMT_Stop_SDO_Graph            0xA2
#define NMT_Start_HS_Graph            0xA3
#define NMT_Stop_HS_Graph             0xA4  
    
#define NMT_Radio_WOR_ON              0x8B
#define NMT_Radio_WOR_OFF             0x8C    

/*------------------------------------------------------------------*/
#define OD_SUCCESSFUL 	             0x00000000
#define OD_READ_NOT_ALLOWED          0x06010001
#define OD_WRITE_NOT_ALLOWED         0x06010002
#define OD_NO_SUCH_OBJECT            0x06020000
#define OD_NOT_MAPPABLE              0x06040041
#define OD_LENGTH_DATA_INVALID       0x06070010
#define OD_NO_SUCH_SUBINDEX 	     0x06090011
#define OD_VALUE_RANGE_EXCEEDED      0x06090030 /* Value range test result */
#define OD_VALUE_TOO_LOW             0x06090031 /* Value range test result */
#define OD_VALUE_TOO_HIGH            0x06090032 /* Value range test result */

#define APPCODE_ADDRESS		0x04	// power module
#define TOWER_ADDRESS		0x03	// control tower
#define CHANNEL_ADDRESS         0x00
#define BOOTCODE_ADDRESS	0xBC
#define OLD_TOWER_ADDRESS	0xBD


//#define EEPROM    
                                                                                        
#define  BSP_PIN_GPIOB_LED2        14u        //  14 = RT  -- HEARTBEAT*/ 

#define CAMERA_Pin GPIO_PIN_11
#define CAMERA_GPIO_Port GPIOB

#define BUZZER_Pin GPIO_PIN_4
#define BUZZER_GPIO_Port GPIOB

#define MAX_PB GPIO_PIN_5
#define MAX_PB_GPIO_Port GPIOB

#define THRESH_PB GPIO_PIN_6
#define THRESH_PB_GPIO_Port GPIOB
  
#define NEXT_PB GPIO_PIN_10
#define NEXT_PB_GPIO_Port GPIOB
  
#define BACK_PB GPIO_PIN_7
#define BACK_PB_GPIO_Port GPIOB
    
#define STIM_LED_Pin  GPIO_PIN_13// stim LED ON/OFF 13
#define STIM_LED_GPIO_Port GPIOB
    
#define STIM_POT_PB GPIO_PIN_13
#define STIM_POT_PB_GPIO_Port GPIOC
    
/* StimOut I/O definitions --------------------*/
#define DACWAV_Pin GPIO_PIN_4
#define DACWAV_GPIO_Port GPIOA  

#define STIMGEN_SRCEN1PIN	GPIO_PIN_0
#define STIMGEN_SRCEN1PORT	GPIOA
    
#define STIMGEN_SRCEN2PIN	GPIO_PIN_1
#define STIMGEN_SRCEN2PORT	GPIOA

#define STIMGEN_SNKEN1PIN	GPIO_PIN_2
#define STIMGEN_SNKEN1PORT	GPIOA
    
#define STIMGEN_SNKEN2PIN	GPIO_PIN_3
#define STIMGEN_SNKEN2PORT	GPIOA

#define STIMGEN_PGSTARTPIN	GPIO_PIN_8
#define STIMGEN_PGSTARTPORT	GPIOA

#define STIMGEN_PGCLRPIN	GPIO_PIN_9
#define STIMGEN_PGCLRPORT	GPIOA

#define STIM_EN_Pin             GPIO_PIN_3
#define STIM_EN_GPIO_PORT       GPIOB

#define STIMGEN_PDPIN		GPIO_PIN_10
#define STIMGEN_PDPORT		GPIOA
    

/* Definition for ADCx clock resources */
#define ADCx                            ADC1
#define ADCx_CLK_ENABLE()               __HAL_RCC_ADC_CLK_ENABLE()
#define ADCx_CHANNEL_GPIO_CLK_ENABLE()  __HAL_RCC_GPIOA_CLK_ENABLE()

#define ADCx_FORCE_RESET()              __HAL_RCC_ADC_FORCE_RESET()
#define ADCx_RELEASE_RESET()            __HAL_RCC_ADC_RELEASE_RESET()
    
#define ADCy                            ADC2
#define ADCy_CLK_ENABLE()               __HAL_RCC_ADC_CLK_ENABLE()
#define ADCy_CHANNEL_GPIO_CLK_ENABLE()  __HAL_RCC_GPIOA_CLK_ENABLE()

#define ADCx_FORCE_RESET()              __HAL_RCC_ADC_FORCE_RESET()
#define ADCx_RELEASE_RESET()            __HAL_RCC_ADC_RELEASE_RESET()
    
/*---------------------------USB Definitions ---------------------------------*/
#define USB_DM_PIN                      GPIO_PIN_11
#define USB_DM_GPIO_Port                GPIOA

#define USB_DP_PIN                      GPIO_PIN_12
#define USB_DP_GPIO_Port                GPIOA

/* -----------------------Definition for ADCx Channel Pin --------------------*/
#define ADC_POT_PIN GPIO_PIN_1
#define ADC_POT_GPIO_Port GPIOB

/*-------------------------------SPI1 - RADIO -------------------------------*/
#define RADIO_CS                        GPIO_PIN_0
#define RADIO_CS_GPIO_Port              GPIOB

#define RADIO_INT                       GPIO_PIN_2
#define RADIO_INT_GPIO_Port             GPIOB

#define RADIO_MISO_BUSY                 GPIO_PIN_6
#define RADIO_MISO_BUSY_Port            GPIOA
    
#define SPIx_SCK_PIN                     GPIO_PIN_5 // SPI1
#define SPIx_SCK_GPIO_PORT               GPIOA
#define SPIx_SCK_AF                      GPIO_AF5_SPI1

#define SPIx_MISO_PIN                    GPIO_PIN_6
#define SPIx_MISO_GPIO_PORT              GPIOA
#define SPIx_MISO_AF                     GPIO_AF5_SPI1

#define SPIx_MOSI_PIN                    GPIO_PIN_7
#define SPIx_MOSI_GPIO_PORT              GPIOA
#define SPIx_MOSI_AF                     GPIO_AF5_SPI1

#define SPIx_CLK_ENABLE()                __HAL_RCC_SPI1_CLK_ENABLE()
#define SPIx_SCK_GPIO_CLK_ENABLE()       __HAL_RCC_GPIOA_CLK_ENABLE()
#define SPIx_MISO_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOA_CLK_ENABLE()
#define SPIx_MOSI_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOA_CLK_ENABLE()

#define SPIx_FORCE_RESET()               __HAL_RCC_SPI1_FORCE_RESET()
#define SPIx_RELEASE_RESET()             __HAL_RCC_SPI1_RELEASE_RESET()
    
 /*------------------------------SPI3--EEPROM----------------------------*/   
#define WRITE_PIN_SPI3                   GPIO_PIN_8  // hold high
#define WRITE_PIN_SPI3_PORT              GPIOC
    
#define HOLD_PIN_SPI3                    GPIO_PIN_9  // hold high
#define HOLD_PIN_SPI3_PORT               GPIOC 

#define EEPROM_MISO_BUSY                 GPIO_PIN_11
#define EEPROM_MISO_BUSY_Port            GPIOC

#define EEPROM_CS_SPI3                   GPIO_PIN_15 // 15
#define EEPROM_CS_PORT                   GPIOA    

#define SPI3_SCK_PIN                     GPIO_PIN_10
#define SPI3_SCK_GPIO_PORT               GPIOC
#define SPI3_SCK_AF                      GPIO_AF6_SPI3

#define SPI3_MISO_PIN                    GPIO_PIN_11
#define SPI3_MISO_GPIO_PORT              GPIOC
#define SPI3_MISO_AF                     GPIO_AF6_SPI3

#define SPI3_MOSI_PIN                    GPIO_PIN_12
#define SPI3_MOSI_GPIO_PORT              GPIOC
#define SPI3_MOSI_AF                     GPIO_AF6_SPI3

#define USE_HAL_TIM_REGISTER_CALLBACKS          0  //use Micrium interrupt handler

#define  SERIAL_NUMBER_ADDRESS_INDEX            0
#define  SERIAL_NUMBER_SECTOR                   0
#define  SERIAL_NUMBER_ADDRESS                  0
    
#define RESTORE_BUFFER_SIZE    512
    
// USB definitions
#define APP_CFG_USBD_DEV_BULK_MAX_BUF_SIZE     0x0040
#define MAX_SEND_DATA                           60
    
//extern OS_SEM StimProbeOn;
//extern OS_SEM StimProbeOff;

enum
{
	WRITE_FLASH_CMD			= 0x10,
        WRITE_FLASH_CMD_RESPONSE        = 0x20,
        
	WRITE_FLASH_DATA		= 0x11,
        WRITE_FLASH_DATA_RESPONSE       = 0x21,
	
	UNRECOGNIZED_CMD		= 0x2A,
	
	ERASE_FLASH_CMD			= 0x12,
	ERASE_FLASH_RESPONSE	        = 0x22,
	
	READ_FLASH_CMD			= 0x13,
	READ_FLASH_DATA			= 0x23,
	
	QUERY_STATUS_CMD		= 0x14,
	QUERY_STATUS_RESPONSE	        = 0x24,
          
        RETURN_TO_WAIT_CMD	        = 0x15,
	RETURN_TO_WAIT_RESPONSE	        = 0x25,
                 
        READ_RF_DATA_CMD                = 0x17,
        READ_RF_DATA_RESPONSE           = 0x27,
        
        BLANK_CHECK_CMD                 = 0x18,
        BLANK_CHECK_RESPONSE            = 0x28,
        
        WRITE_COMMANDBYTE_CMD           = 0x19,
        WRITE_COMMANDBYTE_RESPONSE      = 0x29  
          
};

// -------- DEFINITIONS ----------
typedef signed char 		INT8;
typedef short 			INT16;
typedef int			INT32;

typedef unsigned char 		UINT8;
typedef unsigned short 		UINT16;
typedef unsigned long 		UINT32;


uint8_t HAL_OK = 0;
uint8_t HAL_ERROR = 0;

typedef unsigned char byte;

typedef union
{	UINT8  b[2];
	UINT16 s;
	INT16  i;
}BW16;

typedef union
{	UINT8  b[4];
	UINT16 s[2];
	UINT32 w;
}BW32;



#define TRUE    1
#define FALSE   0
 
#define ON      1
#define OFF     0

#define CLR_BITS(a,b)     ((a)&=~(b))
#define SET_BITS(a,b)     ((a)|=(b))
#define BITS_TRUE(a,b)    ((a)&(b))

#define B(n)			(1<<(n))

#define BIT0			B(0)
#define BIT1			B(1)
#define BIT2			B(2)
#define BIT3			B(3)
#define BIT4			B(4)
#define BIT5			B(5)
#define BIT6			B(6)
#define BIT7			B(7)

#define BIT8			B(8)
#define BIT9			B(9)
#define BIT10			B(10)
#define BIT11			B(11)
#define BIT12			B(12)
#define BIT13			B(13)
#define BIT14			B(14)
#define BIT15			B(15)

#define BIT16			B(16)
#define BIT17			B(17)
#define BIT18			B(18)
#define BIT19			B(19)
#define BIT20			B(20)
#define BIT21			B(21)
#define BIT22			B(22)
#define BIT23			B(23)

#define BIT24			B(24)
#define BIT25			B(25)
#define BIT26			B(26)
#define BIT27			B(27)
#define BIT28			B(28)
#define BIT29			B(29)
#define BIT30			B(30)
#define BIT31			B(31)


#endif /* __DEFINITIONS_H */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
