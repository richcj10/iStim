/**
*********************************************************************************************************
* 
* @brief	controls stim probe
* @file		stim_probe.c
* @author	JDCC
*
*********************************************************************************************************
* @note         
*
*
*********************************************************************************************************
*/



/********************************************    User   ************************************************/
//#include "Include/Definitions.h"
#include "stdbool.h"
#include "stdint.h"
#include "stim_probe.h"


//DAC_HandleTypeDef hdac1;
//TIM_HandleTypeDef TimHandle2;

const uint8_t  AHBPrescTable[16] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 1U, 2U, 3U, 4U, 6U, 7U, 8U, 9U};
const uint8_t  APBPrescTable[8] =  {0U, 0U, 0U, 0U, 1U, 2U, 3U, 4U};
const uint32_t MSIRangeTable[12] = {100000U,   200000U,   400000U,   800000U,  1000000U,  2000000U, \
                                      4000000U, 8000000U, 16000000U, 24000000U, 32000000U, 48000000U};

bool stimONState = false;

uint8_t RT_LocalProbeOverride = 0;
uint32_t Channel_Config_Period = 50; // default = 20Hz
uint16_t Channel_Config_AmpDefault_A = 1800;
uint16_t Channel_Config_AmpDefault_B = 1800;
uint16_t Channel_Config_PWDefault_A = 800;
uint16_t Channel_Config_PWDefault_B = 800;
uint16_t Channel_IPI = 100;
uint16_t Channel_Amp_A = 0;
uint16_t Channel_Amp_B = 0;     
uint16_t Channel_PW_A = 0;
uint16_t Channel_PW_B = 0;
uint8_t Channel_Config_PWorAmpKnob = 0;
uint8_t Channel_Probe_Polarity = 0;                       
uint8_t Channel_PassiveDischarge = 0;
uint8_t Channel_Stim_ON;

typedef enum
{
	Pulse_Positive,
	Pulse_Negative,
	Pulse_PhaseAEnd,
	Pulse_PhaseBEnd,
}Stimgen_Pulse_t;

/*
*********************************************************************************************************
*                                               EXTERNAL
*********************************************************************************************************
*/
/********************************************** Functions **********************************************/
extern void Error_Handler(void);
/*********************************************  Variables **********************************************/


/*
*********************************************************************************************************
*                                               DEFINES
*********************************************************************************************************
*/
/****************************************** Symbolic Constants ******************************************/
/********************************************IO DEFINES are in Definitions.h*****************************/

/* Stim timer settings ----------------------------------*/
/* need at least a 1uS resolution on stim timing */
#define STIMGEN_PRESCALAR (uint32_t)(((SystemCoreClock) / (1000000)) - 1) //1000000
#define STIMGEN_PERIOD 0xFFFF * 0x10//(3000 - 1); used in timer
#define STIMGEN_STIMPERIOD              46000 // in microseconds
#define STIMGEN_INTOVERHEAD	        3
/* DAC buffer sizes */
#define STIMGEN_DACRXBUFFSIZE		32
#define STIMGEN_DACTXBUFFSIZE		32

/* DAC scaling for uA/bit */
#define STIMGEN_DACSCALE		(float)0.12287


/******************************************      Macros        ******************************************/



/*
*********************************************************************************************************
*                                                VARIABLES
*********************************************************************************************************
*/
/************************************************* Global **********************************************/

const Stimgen_stim_t Stimgen_stim_defaults = 
{
  40,												/* pwA  20*/
  20000*STIMGEN_DACSCALE,		/* ampA */
  40,												/* pwB 20*/
  20000*STIMGEN_DACSCALE,		/* ampB */
  100,											/* interphase */
  100,											/* pwImpA */
  1000*STIMGEN_DACSCALE,		/* ampImpA */
  100,											/* pwImpB */
  1000*STIMGEN_DACSCALE,		/* ampImpB */
  100,											/* interphase Imp */
  2500,											/* artifact time */
  16000,										/* emg data time */
  7000,											/* impedance start */
  10,												/* impedance adc */
  10000,										/* noisedata */
  200,											/* noisestart */
  10000,	                                                                        /* next pulse */
  40,												/* pwA next cycle */
  40,												/* pwB next cycle */

};

/************************************************* Local ***********************************************/

/* stim timing variables for current stim pulse */
Stimgen_stim_t Stimgen_stim;

/* stim state machine variable */
Stimgen_State_t Stimgen_State;


/* Stim generation receive/transmit dac buffers */
uint8_t Stimgen_RxDacBuffer[STIMGEN_DACRXBUFFSIZE];
uint8_t Stimgen_TxDacBuffer[STIMGEN_DACTXBUFFSIZE];
/*
*********************************************************************************************************
*                                                 CONSTANTS
*********************************************************************************************************
*/


/*
*********************************************************************************************************
*                                       LOCAL FUNCTIONS DECLARATIONS
*********************************************************************************************************
*/
static void MX_DAC1_Init(void);
void Config_TIM2_StimPulse(void);
void TIM2_InterruptHandler( void );
void Stimgen_StateMachine(void);
void Stimgen_WriteDacAmplitude(uint16_t);
void Stimgen_StartPulse(Stimgen_Pulse_t);
void Stimgen_EndPulse(Stimgen_Pulse_t);
void Stimgen_StimStart(void);
void Stimgen_StimStop(void);
/*
*********************************************************************************************************
*                                       LOCAL FUNCTIONS DEFINITIONS
*********************************************************************************************************
*/

/*
*********************************************************************************************************
*                                         PUBLIC FUNCTIONS DEFINITIONS
*********************************************************************************************************
*/
void InitStimProbe(void)
{
  //SystemCoreClock = HAL_RCC_GetSysClockFreq() >> (AHBPrescTable[READ_BIT(RCC->CFGR, RCC_CFGR_HPRE) >> RCC_CFGR_HPRE_Pos] & 0x1FU);
  /* init the state to idle */
  Stimgen_State = State_Idle;

  /* set up timer for stim generation */
  Config_TIM2_StimPulse();

  /* initialize default stim values */
  Stimgen_stim = Stimgen_stim_defaults;

  /* enable stim power */
  //HAL_GPIO_WritePin(STIM_EN_GPIO_PORT, STIM_EN_Pin, GPIO_PIN_SET);
        
  MX_DAC1_Init();
  
  //set defaults from OD
  if (Channel_Config_PWorAmpKnob == 0) // pw default
  {
    Stimgen_stim.ampA = Channel_Config_AmpDefault_A;
    Stimgen_stim.ampB = Channel_Config_AmpDefault_B;
    Stimgen_stim.pwA = 0;
    Stimgen_stim.pwB = 0;
  }
  else  // amp default
  {
    Stimgen_stim.ampA = 0;
    Stimgen_stim.ampB = 0;
    Stimgen_stim.pwA = Channel_Config_PWDefault_A;
    Stimgen_stim.pwB = Channel_Config_PWDefault_A;
  }
  
  Stimgen_stim.interphase = Channel_IPI;
}
/**
  * @brief DAC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_DAC1_Init(void)
{
  //GPIO_InitTypeDef GPIO_InitStruct = {0};
  //DAC_ChannelConfTypeDef sConfig = {0};

  //hdac1.Instance = DAC1;
  
   //__HAL_RCC_GPIOA_CLK_ENABLE();
   //__HAL_RCC_DAC1_CLK_ENABLE();
  
  
  //GPIO_InitStruct.Pin = DACWAV_Pin;
  //GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
  //GPIO_InitStruct.Pull = GPIO_NOPULL;
  //HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*sConfig.DAC_SampleAndHold = DAC_SAMPLEANDHOLD_DISABLE;
  sConfig.DAC_Trigger = DAC_TRIGGER_NONE;
  sConfig.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE; // Alex - disable
  sConfig.DAC_ConnectOnChipPeripheral = DAC_CHIPCONNECT_DISABLE;// Alex - enable
  sConfig.DAC_UserTrimming = DAC_TRIMMING_FACTORY;*/
  
  /*if (HAL_DAC_ConfigChannel(&hdac1, &sConfig, DAC_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);*/
}

void Config_TIM2_StimPulse(void)
{
  //TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  //TIM_MasterConfigTypeDef sMasterConfig = {0};
  
  //BSP_IntVectSet(BSP_INT_ID_TIM2, CPU_CFG_KA_IPL_BOUNDARY, CPU_INT_KA, TIM2_InterruptHandler);
  
  /* Set TIMx instance */
 //TimHandle2.Instance = TIM2;

  /* Initialize TIMx peripheral as follows:
       + Period = 10000 - 1
       + Prescaler = (SystemCoreClock/10000) - 1
       + ClockDivision = 0
       + Counter direction = Up
  */
  /*TimHandle2.Init.Period            = STIMGEN_PERIOD;
  TimHandle2.Init.Prescaler         = STIMGEN_PRESCALAR;
  TimHandle2.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
  TimHandle2.Init.CounterMode       = TIM_COUNTERMODE_UP;
  TimHandle2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

  if (HAL_TIM_Base_Init(&TimHandle2) != HAL_OK)
  {
    /* Initialization Error */
    Error_Handler();
  }
  
  //sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  /*f (HAL_TIM_ConfigClockSource(&TimHandle2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&TimHandle2,&sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  
  // micrium interrupt enable
  BSP_IntEnable(BSP_INT_ID_TIM2);*/
  

  
/*********************************************************************
 * @brief   Get a handle to the timer for stim generation
 *
 * @param   None
 *
 * @return  None
 */
/*TIM_HandleTypeDef * Stimgen_GetTimerHandle(void)
{
	return &TimHandle2;
}*/

/*********************************************************************
 * @brief   Callback from timer interrupt for stim generation
 *
 * @param   None
 *
 * @return  None
 */
void TIM2_InterruptHandler( void )
{
  //TIM2->SR &= ~TIM_SR_UIF; // clear UIF flag
  Stimgen_StateMachine();
}
/*********************************************************************
 * @brief   Stim Generation Output Task
 *
 * @param   argument - placeholder for anything that might need to be
 * 										 sent to the stimgen task start.
 *
 * @return  None
 */
void RunStimProbeTask(void)
{
  //int8_t          err;
  //int8_t           ts;
  
  /* setup everything needed for the task */
  InitStimProbe();

  while(1)
  {

    /* wait on a stim start event 
     OSSemPend(&StimProbeOn, 
               0, 
               OS_OPT_PEND_BLOCKING, 
               &ts, 
               &err);  */
    
    
    Stimgen_StimStart();

   
    /* wait on a stim stop event 
      
    OSSemPend(&StimProbeOff, 
               0, 
               OS_OPT_PEND_BLOCKING, 
               &ts, 
               &err);  */

     Stimgen_StimStop();
  } 
  
}

/****************************************************************************
 *  Functions
 ****************************************************************************/


/*********************************************************************
 * @brief   Manually set the pulse widths for A and B
 *
 * @param   pwA - pulse width A in uS
 *
 * @param   pwB - pulse width B in uS
 *
 * @return  None
 */
void Stimgen_SetPulseWidth(uint16_t pwA,uint16_t pwB)
{
    /* these variables are to be used on the next stim cycle */
    Stimgen_stim.pwA = pwA;
    Stimgen_stim.pwB = pwB;
}

/*********************************************************************
 * @brief   Manually set the pulse amplitude for A and B
 *
 * @param   paA - pulse amplitude A in uA
 *
 * @param   paB - pulse amplitude B in uA
 *
 * @return  None
 */
void Stimgen_SetPulseAmplitude(uint16_t paA,uint16_t paB)
{
    /* scale the amplitudes and set */
    Stimgen_stim.ampA = paA * STIMGEN_DACSCALE;
    Stimgen_stim.ampB = paB * STIMGEN_DACSCALE;
}

/*********************************************************************
 * @brief   write an amplitude to the DAC
 *
 * @param   amplitude - will have to be converted
 *
 * @return  None
 */
void Stimgen_WriteDacAmplitude(uint16_t amplitude)
{

    /* convert amplitude to dac buffer */
    Stimgen_TxDacBuffer[0] = 0x30;
    Stimgen_TxDacBuffer[1] = amplitude >> 4;
    Stimgen_TxDacBuffer[2] = (amplitude << 4) & 0xFF;

    /*##-3- Set DAC Channel1 DHR register ######################################
    if (HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, amplitude) != HAL_OK)   //(uint8_t)amplitude 0xFF0
    {
       Setting value Error */
      Error_Handler();
    //}

}


/*********************************************************************
 * @brief   Do everything needed to verify stim starts correctly
 *
 * @param   None
 *
 * @return  None
 */
void Stimgen_StimStart(void)
{
  /* clear all the I/O 
  HAL_GPIO_WritePin(STIMGEN_PGSTARTPORT, STIMGEN_PGSTARTPIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(STIMGEN_PGCLRPORT, STIMGEN_PGCLRPIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(STIMGEN_SRCEN1PORT, STIMGEN_SRCEN1PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(STIMGEN_SNKEN1PORT, STIMGEN_SNKEN1PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(STIMGEN_SRCEN2PORT, STIMGEN_SRCEN2PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(STIMGEN_SNKEN2PORT, STIMGEN_SNKEN2PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(STIMGEN_PDPORT, STIMGEN_PDPIN, GPIO_PIN_SET);*/

  /* start the stim state machine from the beginning */
  Stimgen_State = State_PhaseAStart;

  /* stop timer interrupts 
  if (HAL_TIM_Base_Start_IT(&TimHandle2) != HAL_OK)
  {
          /* Starting Error */
          //Error_Handler();
  
  /*##-4- Enable DAC Channel1 ################################################*/
  /*if (HAL_DAC_Start(&hdac1, DAC_CHANNEL_1) != HAL_OK)
  {
    /* Start Error 
    Error_Handler();
  }*/
  Channel_Stim_ON = 1;
}

/*********************************************************************
 * @brief   Do everything needed to verify stim stops correctly
 *
 * @param   None
 *
 * @return  None
 */
void Stimgen_StimStop(void)
{
  /* stop timer interrupts 
  if (HAL_TIM_Base_Stop_IT((0)) != HAL_OK)
  {
          /* Starting Error 
          Error_Handler();
  }*/

  /* clear all the I/O 
  HAL_GPIO_WritePin(STIMGEN_PDPORT, STIMGEN_PDPIN, GPIO_PIN_SET);
  HAL_GPIO_WritePin(STIMGEN_PGSTARTPORT, STIMGEN_PGSTARTPIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(STIMGEN_PGCLRPORT, STIMGEN_PGCLRPIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(STIMGEN_SRCEN1PORT, STIMGEN_SRCEN1PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(STIMGEN_SNKEN1PORT, STIMGEN_SNKEN1PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(STIMGEN_SRCEN2PORT, STIMGEN_SRCEN2PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(STIMGEN_SNKEN2PORT, STIMGEN_SNKEN2PIN, GPIO_PIN_RESET); */

  /* idle state */
  Stimgen_State = State_Idle;
  Channel_Stim_ON = 0;

}


/*********************************************************************
 * @brief   Begin a positive or negative pulse, sets up all I/O
 *
 * @param   pulse - either Pulse_Positive or Pulse_Negative
 *
 * @return  None
 */
void Stimgen_StartPulse(Stimgen_Pulse_t pulse)
{
    if(pulse == Pulse_Positive)
    {
      /* Clear Passive Discharge */
      //HAL_GPIO_WritePin(STIMGEN_PDPORT, STIMGEN_PDPIN, GPIO_PIN_RESET);

          /* Enable the Pulse Guard */
      //HAL_GPIO_WritePin(STIMGEN_PGCLRPORT, STIMGEN_PGCLRPIN, GPIO_PIN_SET);
      /* Trigger the Pulse Guard */
      //HAL_GPIO_WritePin(STIMGEN_PGSTARTPORT, STIMGEN_PGSTARTPIN, GPIO_PIN_SET);

      /* Enable source */
      //HAL_GPIO_WritePin(STIMGEN_SRCEN2PORT, STIMGEN_SRCEN2PIN, GPIO_PIN_RESET);
      //HAL_GPIO_WritePin(STIMGEN_SRCEN1PORT, STIMGEN_SRCEN1PIN, GPIO_PIN_SET);

      /* Enable sink */
      //HAL_GPIO_WritePin(STIMGEN_SNKEN1PORT, STIMGEN_SNKEN1PIN, GPIO_PIN_RESET);
      //    HAL_GPIO_WritePin(STIMGEN_SNKEN2PORT, STIMGEN_SNKEN2PIN, GPIO_PIN_SET);
    }
    else if(pulse == Pulse_Negative)
    {
      /* Clear Passive Discharge */
      //HAL_GPIO_WritePin(STIMGEN_PDPORT, STIMGEN_PDPIN, GPIO_PIN_RESET);
      /* Enable the Pulse Guard */
      //HAL_GPIO_WritePin(STIMGEN_PGCLRPORT, STIMGEN_PGCLRPIN, GPIO_PIN_SET);
      /* Trigger the Pulse Guard */
      //HAL_GPIO_WritePin(STIMGEN_PGSTARTPORT, STIMGEN_PGSTARTPIN, GPIO_PIN_SET);
      /* Enable source */
      //HAL_GPIO_WritePin(STIMGEN_SRCEN1PORT, STIMGEN_SRCEN1PIN, GPIO_PIN_RESET);
      //HAL_GPIO_WritePin(STIMGEN_SRCEN2PORT, STIMGEN_SRCEN2PIN, GPIO_PIN_SET);

      /* Enable sink */
      //HAL_GPIO_WritePin(STIMGEN_SNKEN2PORT, STIMGEN_SNKEN2PIN, GPIO_PIN_RESET);
      //HAL_GPIO_WritePin(STIMGEN_SNKEN1PORT, STIMGEN_SNKEN1PIN, GPIO_PIN_SET);
    }
    else
    {
            /* incorrect input */
    }
}

/*********************************************************************
 * @brief   End a positive or negative pulse, sets up all I/O
 *
 * @param   pulse - either Pulse_PhaseAEnd or Pulse_PhaseBEnd
 *
 * @return  None
 */
void Stimgen_EndPulse(Stimgen_Pulse_t endPhase)
{
    if(endPhase == Pulse_PhaseAEnd)
    {
            Stimgen_WriteDacAmplitude(0);
            /*  Disable Pulse Guard */
            //HAL_GPIO_WritePin(STIMGEN_PGSTARTPORT, STIMGEN_PGSTARTPIN, GPIO_PIN_RESET);
            //HAL_GPIO_WritePin(STIMGEN_PGCLRPORT, STIMGEN_PGCLRPIN, GPIO_PIN_RESET);
            /*  Disable Sources */
            //HAL_GPIO_WritePin(STIMGEN_SRCEN1PORT, STIMGEN_SRCEN1PIN, GPIO_PIN_RESET);
            //HAL_GPIO_WritePin(STIMGEN_SRCEN2PORT, STIMGEN_SRCEN2PIN, GPIO_PIN_RESET);
            /*  Disable Sinks */
            //HAL_GPIO_WritePin(STIMGEN_SNKEN1PORT, STIMGEN_SNKEN1PIN, GPIO_PIN_RESET);
            //HAL_GPIO_WritePin(STIMGEN_SNKEN2PORT, STIMGEN_SNKEN2PIN, GPIO_PIN_RESET);
    }
    else if(endPhase == Pulse_PhaseBEnd)
    {
            Stimgen_WriteDacAmplitude(0);
            /*  Disable Pulse Guard */
            //HAL_GPIO_WritePin(STIMGEN_PGSTARTPORT, STIMGEN_PGSTARTPIN, GPIO_PIN_RESET);
            //HAL_GPIO_WritePin(STIMGEN_PGCLRPORT, STIMGEN_PGCLRPIN, GPIO_PIN_RESET); //GPIO_PIN_RESET
            /*  Disable Sources */
            //HAL_GPIO_WritePin(STIMGEN_SRCEN1PORT, STIMGEN_SRCEN1PIN, GPIO_PIN_RESET);
            //HAL_GPIO_WritePin(STIMGEN_SRCEN2PORT, STIMGEN_SRCEN2PIN, GPIO_PIN_RESET);
            /*  Disable Sinks */
            //HAL_GPIO_WritePin(STIMGEN_SNKEN1PORT, STIMGEN_SNKEN1PIN, GPIO_PIN_RESET);
            // HAL_GPIO_WritePin(STIMGEN_SNKEN2PORT, STIMGEN_SNKEN2PIN, GPIO_PIN_RESET);
    }
    else
    {
            /* incorrect input */
    }
}

/*********************************************************************
 * @brief   Stim Generation State Machine
 *
 * @param   None
 *
 * @return  None
 */
void Stimgen_StateMachine(void)
{
   
  /*switch(Stimgen_State)
  {
      case State_Idle:
              /* nothing to do in idle, wait for start stim 
              //Stimgen_htim2.Instance->ARR  = 25000;
              //TimHandle2.Instance->CNT = STIMGEN_PERIOD - (50000/ 16);
              break;
      case State_PhaseAStart:
              /* sync task with the ads1294 */
              /* load the timer for phase end (pulse width)
              //TimHandle2.Instance->CNT = STIMGEN_PERIOD - Stimgen_stim.pwA + STIMGEN_INTOVERHEAD;
              Stimgen_StartPulse(Pulse_Positive);
              Stimgen_WriteDacAmplitude(Stimgen_stim.ampA);
              /* move the phase a End 
              Stimgen_State = State_PhaseAEnd;
              break;
      case State_PhaseAEnd:
              /* load the timer for the next phase 
              //TimHandle2.Instance->CNT = STIMGEN_PERIOD - Stimgen_stim.interphase + STIMGEN_INTOVERHEAD;
              Stimgen_EndPulse(Pulse_PhaseAEnd);
              Stimgen_State = State_PhaseBStart;
              break;
      case State_PhaseBStart:
              /* load the timer for Phase B End 
              //TimHandle2.Instance->CNT = STIMGEN_PERIOD - Stimgen_stim.pwB + STIMGEN_INTOVERHEAD;
              /* Set amplitude for next phase 
              Stimgen_StartPulse(Pulse_Negative);
              Stimgen_WriteDacAmplitude(Stimgen_stim.ampB);
              Stimgen_State = State_PhaseBEnd;
              break;
      case State_PhaseBEnd:
              /* load timer for artifact 
              //TimHandle2.Instance->CNT = STIMGEN_PERIOD - Stimgen_stim.artifact+ STIMGEN_INTOVERHEAD;;
              Stimgen_EndPulse(Pulse_PhaseBEnd);
              
               /* set Passive Discharge 
              //HAL_GPIO_WritePin(STIMGEN_PDPORT, STIMGEN_PDPIN, GPIO_PIN_SET);
              Stimgen_State = State_ReadyToEndCycle;
              break;
      case State_ReadyToEndCycle:
              /* set timer to begin state machine over again */
              /* calculate the time left based off pulse widths 

              Stimgen_stim.nextPulse = STIMGEN_STIMPERIOD - Stimgen_stim.pwA - Stimgen_stim.pwB ;
              /* subtract out the rest of the times 
              Stimgen_stim.nextPulse = Stimgen_stim.nextPulse - Stimgen_stim.interphase ;
              
              //TimHandle2.Instance->CNT = STIMGEN_PERIOD - Stimgen_stim.nextPulse + STIMGEN_INTOVERHEAD;

              /* notifiy Stim control that noise data is ready 
              Stimgen_State = State_PhaseAStart;
              break;*/
              
     //////////////////////////////////////end of RT state machine////////////////////////////////
            
	
  
      /*Channel_Amp_A = Stimgen_stim.ampA;
      Channel_Amp_B = Stimgen_stim.ampB;     
      Channel_PW_A =  Stimgen_stim.pwA;
      Channel_PW_B =  Stimgen_stim.pwB;*/
}


/*
*********************************************************************************************************
*                                           CONFIGURATION ERRORS
*********************************************************************************************************
*/


/******************************************      End of file        ************************************/
