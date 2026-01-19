/**
*********************************************************************************************************
* 
* @brief	
* @file		stim_Probe.h
* @author	
* @ingroup	<Replace this text with module group ID>
* @ingroup	<Replace this text with subsystem group ID>
*
*********************************************************************************************************
* @note         
*
*
*********************************************************************************************************
*/


/*
*********************************************************************************************************
*                                                   MODULE
*********************************************************************************************************
*/
#ifndef STIM_PROBE_H_
#define STIM_PROBE_H_

/*
*********************************************************************************************************
*                                             INCLUDE FILES
*********************************************************************************************************
*/
/*********************************************** System ************************************************/

/**********************************************   User   ***********************************************/


/*
*********************************************************************************************************
*                                                DATA TYPES
*********************************************************************************************************
*/


typedef struct
{

	uint16_t pwA;								/* pulse width for phase A*/
	uint16_t ampA;							/* amplitude for phase A */
	uint16_t pwB;								/* pulse width for phase B */
	uint16_t ampB;							/* amplitude for phase B */
	uint16_t interphase;				/* interphase time for stim phases */
	uint16_t pwImpA;						/* pulse width for impedance phase A */
	uint16_t ampImpA;						/* amplitude for impedance phase A */
	uint16_t pwImpB;						/* pulse width for impedance phase B */
	uint16_t ampImpB;						/* amplitude for impedance phase B */
	uint16_t interphaseImp;			/* interphase time for impedance phases */
	uint16_t artifact;					/* stim artifact time */
	uint16_t emgData;						/* length of emg data collection time */
	uint16_t impedanceStart;		/* time between emg data and impedane pulse */
	uint16_t impedanceAdc;			/* time after impedance pulse to trigger adc */
	uint16_t noiseData;					/* time length for noise data */
	uint16_t noiseStart;				/* time after impedance pulse to start measuring noise data */
	uint16_t nextPulse;					/* time calculated left before next pulse needs to start */
	uint16_t pwA_nextCycle;			/* pulse width to set for A on the next cycle */
	uint16_t pwB_nextCycle;			/* pulse width to set for B on the next cycle */
      

}Stimgen_stim_t;

typedef enum
{
	State_Idle,
	State_PhaseAStart,
	State_PhaseAEnd,
	State_PhaseBStart,
	State_PhaseBEnd,
        State_ReadyToEndCycle,
	State_StimArtifact,
	State_EMGDataStart,
	State_EmgDataReady,
	State_ImpedancePhaseAStart,
	State_ImpedanceTriggerADC,
	State_ImpedancePhaseAEnd,
	State_ImpedancePhaseBStart,
	State_ImpedancePhaseBEnd,
	State_NoiseDataStart,
	State_NoiseDataReady,
}Stimgen_State_t;

/*
*********************************************************************************************************
*                                                 EXTERNAL
*********************************************************************************************************
*/


/*
*********************************************************************************************************
*                                                 DEFINES
*********************************************************************************************************
*/
#define STIMOUT_CLOCK   1000000         // Stim Clock
//
//  Wait for Impedance check us
//


/*
*********************************************************************************************************
*                                                CONSTANTS
*********************************************************************************************************
*/


/*
*********************************************************************************************************
*                                                  TABLES
*********************************************************************************************************
*/


/*
*********************************************************************************************************
*                                                 VARIABLES
*********************************************************************************************************
*/


/*
*********************************************************************************************************
*                                             FUNCTION PROTOTYPES
*********************************************************************************************************
*/
void InitStimProbe(void);
void RunStimProbeTask();
void Stimgen_SetPulseAmplitude(uint16_t paA,uint16_t paB);

/*
*********************************************************************************************************
*                                                 MODULE END
*********************************************************************************************************
*/
#endif    //#ifndef BLANK_H_

/******************************************      End of file        ************************************/
