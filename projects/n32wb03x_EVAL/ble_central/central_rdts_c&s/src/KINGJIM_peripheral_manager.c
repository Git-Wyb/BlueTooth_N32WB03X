/**
 * @file KINGJIM_peripheral_manager.c
 * @brief a source file for KINGJIM_HIBAKARI system_manager
 * @note
 */
/*
 * COPYRIGHT (C) 2019
 * TOSHIBA CORPORATION SEMICONDUCTOR & STORAGE PRODUCTS COMPANY
 * ALL RIGHTS RESERVED
 *
 * THE SOURCE CODE AND ITS RELATED DOCUMENTATION IS PROVIDED "AS IS". TOSHIBA
 * CORPORATION MAKES NO OTHER WARRANTY OF ANY KIND, WHETHER EXPRESS, IMPLIED OR,
 * STATUTORY AND DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF MERCHANTABILITY,
 * SATISFACTORY QUALITY, NON INFRINGEMENT AND FITNESS FOR A PARTICULAR PURPOSE.
 *
 * THE SOURCE CODE AND DOCUMENTATION MAY INCLUDE ERRORS. TOSHIBA CORPORATION
 * RESERVES THE RIGHT TO INCORPORATE MODIFICATIONS TO THE SOURCE CODE IN LATER
 * REVISIONS OF IT, AND TO MAKE IMPROVEMENTS OR CHANGES IN THE DOCUMENTATION OR
 * THE PRODUCTS OR TECHNOLOGIES DESCRIBED THEREIN AT ANY TIME.
 *
 * TOSHIBA CORPORATION SHALL NOT BE LIABLE FOR ANY DIRECT, INDIRECT OR
 * CONSEQUENTIAL DAMAGE OR LIABILITY ARISING FROM YOUR USE OF THE SOURCE CODE OR
 * ANY DOCUMENTATION, INCLUDING BUT NOT LIMITED TO, LOST REVENUES, DATA OR
 * PROFITS, DAMAGES OF ANY SPECIAL, INCIDENTAL OR CONSEQUENTIAL NATURE, PUNITIVE
 * DAMAGES, LOSS OF PROPERTY OR LOSS OF PROFITS ARISING OUT OF OR IN CONNECTION
 * WITH THIS AGREEMENT, OR BEING UNUSABLE, EVEN IF ADVISED OF THE POSSIBILITY OR
 * PROBABILITY OF SUCH DAMAGES AND WHETHER A CLAIM FOR SUCH DAMAGE IS BASED UPON
 * WARRANTY, CONTRACT, TORT, NEGLIGENCE OR OTHERWISE.
 */

/*********************************************************/
#include "n32wb03x.h"
#include "rwip.h"
#include "ns_ble.h"
#include "ns_sleep.h"
#include "ns_delay.h"
#include "ns_log.h"
#include "app_usart.h"
#include "app_gpio.h"
#include "app_ble.h"
#include "KINGJIM_peripheral_manager.h"

#include <string.h>
#include <stdio.h>
#include "global_func.h"
#include "app_rdtsc.h"
#include "ns_timer.h"
#include "ke_timer.h"  
#include "rdts_client_task.h" 
#include "app_rdtss.h"  
#include "rdtss_task.h"

#define KEY_ReloadKey ((uint16_t)0xAAAA)
#define KEY_EnableKey ((uint16_t)0xCCCC)

void HIBAKARI_peripheral_Gpio_Init(void);
void HIBAKARI_peripheral_HumanSensor_Init(void);
void HIBAKARI_peripheral_LED_Init(void);
void HIBAKARI_peripheral_LED_Start(void);
void HIBAKARI_peripheral_BUZZER_Init(void);
void HIBAKARI_peripheral_VBATT_ADC_Control_Init( void );
void HIBAKARI_peripheral_VBATT_MONITOR_Init(void);
void HIBAKARI_peripheral_BLE_DisconnectedLED_Start(void);
void HIBAKARI_peripheral_BLE_No_pairingLED_Start(void);
void HIBAKARI_peripheral_Single_or_Multi_MODE_Init(void);
void HIBAKARI_peripheral_led_sensor_Start(void);
void HIBAKARI_peripheral_led_sensor_end(void);


extern uint16_t reset;
extern unsigned char   PAIRING_CREAR_SW_flg ;

static unsigned char Pairing_SW_Detect = 0x00;
static unsigned char Flag_output=FALSE;
static unsigned char Flag_led_sensor=FALSE;
unsigned char Flag_BLE_Disconnected=FALSE;
unsigned char Flag_BLE_No_pairing=FALSE;
static unsigned char Flag_VBAT_Undervoltage=FALSE;
static unsigned char Flag_VBAT_NotWork=FALSE;
unsigned char Single_or_Multi_MODE=0;
static unsigned char Flag_LED_POWER_ON=FALSE;
uint8_t Flage_SLEEP=0;
unsigned char Flag_connected_check=0;
unsigned char Flag_POWER_ON=FALSE;

void HIBAKARI_peripheral_Mng_Init(void)
{   
	HIBAKARI_peripheral_Gpio_Init();
	HIBAKARI_peripheral_HumanSensor_Init();
	HIBAKARI_peripheral_LED_Init();
	HIBAKARI_peripheral_BUZZER_Init();	
    HIBAKARI_peripheral_Single_or_Multi_MODE_Init(); 
	
	if(Flag_POWER_ON)  //Reset by power on reset
  {
        //HIBAKARI_peripheral_LED_Start();
        Flag_POWER_ON=FALSE;
        Flag_LED_POWER_ON=TRUE;
  }	
}

void HIBAKARI_peripheral_Gpio_Init(void)
{
    app_key_configuration_TAL50();
    GPIOx_Init(GPIO_LED_BLEpair_PORT,GPIO_LED_BLEpair_PIN,OUTPUT);
    GPIOx_Init(GPIO_LED_out_PORT,GPIO_LED_out_PIN,OUTPUT);
    GPIOx_Init(GPIO_LED_POWER_PORT,GPIO_LED_POWER_PIN,OUTPUT);
    GPIOx_Init(GPIO_LED_LowBatt_PORT,GPIO_LED_LowBatt_PIN,OUTPUT);	
    GPIOx_Write(GPIO_LED_BLEpair_PORT,GPIO_LED_BLEpair_PIN,0);
    GPIOx_Write(GPIO_LED_out_PORT,GPIO_LED_out_PIN,0);
    GPIOx_Write(GPIO_LED_POWER_PORT,GPIO_LED_POWER_PIN,0);
    GPIOx_Write(GPIO_LED_LowBatt_PORT,GPIO_LED_LowBatt_PIN,0);	
	
	GPIOx_Init_input(GPIO_Volume_PORT,GPIO_Volume_PIN,GPIO_PULL_DOWN);
}

void HIBAKARI_peripheral_Single_or_Multi_MODE_Init(void)
{
    GPIOx_Init_input(GPIO_Single_or_Multi_MODE_PORT,GPIO_Single_or_Multi_MODE_PIN,GPIO_PULL_UP);
    delay_n_10us(300);	
    Single_or_Multi_MODE=GPIO_ReadInputDataBit(GPIO_Single_or_Multi_MODE_PORT,GPIO_Single_or_Multi_MODE_PIN);
    NS_LOG_INFO("%s:%d Single_or_Multi:%d\r\n",__FILE__, __LINE__,Single_or_Multi_MODE);
    GPIOx_Init_input(GPIO_Single_or_Multi_MODE_PORT,GPIO_Single_or_Multi_MODE_PIN,GPIO_PULL_DOWN);
}
int8_t HIBAKARI_peripheral_Single_or_Multi_MODE(void)     // "1" = Multi_MODE    "0" = Single_MODE
{
    unsigned char  readKey_mode;
	
    GPIOx_Init_input(GPIO_Single_or_Multi_MODE_PORT,GPIO_Single_or_Multi_MODE_PIN,GPIO_PULL_UP);
    delay_n_10us(300);
    readKey_mode=GPIO_ReadInputDataBit(GPIO_Single_or_Multi_MODE_PORT,GPIO_Single_or_Multi_MODE_PIN);
    GPIOx_Init_input(GPIO_Single_or_Multi_MODE_PORT,GPIO_Single_or_Multi_MODE_PIN,GPIO_PULL_DOWN);	
 
    if(readKey_mode!=Single_or_Multi_MODE)
    { 
        Single_or_Multi_MODE=readKey_mode;
        NS_LOG_INFO("%s:%d Single_or_Multi:%d\r\n",__FILE__, __LINE__,Single_or_Multi_MODE);
        NVIC_SystemReset();;   //Soft Reset         
    }
    return readKey_mode;
}





/****************************************************************************
function for HumanSensor
*****************************************************************************/
void HIBAKARI_peripheral_HumanSensor_Init(void)
{

}

void HIBAKARI_peripheral_HumanSensor_proc(void)
{
	unsigned char  read_switch;
   
//    printf("HumanSensor proc.\r\n");
		read_switch=GPIO_ReadInputDataBit(GPIOB,GPIO_PIN_4);
		NS_LOG_INFO("%s:%d %d\r\n",__FILE__, __LINE__,read_switch);
    if(read_switch==0)
    {
		if(HIBAKARI_peripheral_Read_VBATT_NotWork()==TRUE) return;     
        if(HIBAKARI_peripheral_Single_or_Multi_MODE() == 1)   //Multi mode,With BLE
        {
					  if((Flag_BLE_Disconnected==TRUE)||(Flag_BLE_No_pairing==TRUE))
							NS_LOG_INFO("%s:%d not connected\r\n",__FILE__, __LINE__);
						else 
						{
							if(fw_mode)
							{
									NS_LOG_INFO("slave send\r\n");
									rdtss_send_notify("OK", 2);
							}
							else{
									NS_LOG_INFO("master send\r\n");
									user_send_ble_data("OK", 2);
							}
                            HIBAKARI_peripheral_led_sensor_Start();
						}						
					
        }
        else //Single mode,Without BLE 
        {
            HIBAKARI_peripheral_Mng_Event_Machine(EVT_HIBA_PERI_LED_START);
            HIBAKARI_peripheral_led_sensor_Start();
        }

		ke_timer_set(KINGJIM_TIMER_ID_HUMAN_SENSOR_DETECT, TASK_APP, 400);				
    }
}

void HIBAKARI_peripheral_HumanSensor_Interrupt(void)
{
	//HIBAKARI_SYS_Mng_SMachine(EVT_HIBA_SYS_HUMAN_SENSOR_DETECT);
	HIBAKARI_peripheral_Mng_Event_Machine(EVT_HIBA_PERI_HUMAN_PROC);
}


/**
 * @brief key press timer handler.
 */
void HIBAKARI_peripheral_Clear_reset(void)
{
	NVIC_SystemReset();
}
void Pairing_Clear_key_press_timeout_handler(void)
{
	NS_LOG_INFO("%s:%d flash Clear OK\r\n",__FILE__, __LINE__);
    //Initialize Qflash.
    Qflash_Init();
    //Erase one Flash Sector
    Qflash_Erase_Sector(FLASH_HP_ADDRESS);
		HIBAKARI_peripheral_LED_Start();
		ke_timer_set(KINGJIM_TIMER_ID_CLEAR_RESET, TASK_APP, 2500);
}

timer_hnd_t timer_id_Pairing_ClearSW;
void HIBAKARI_peripheral_Pairing_ClearSW_Interrupt_L_detect(void)
{
	if(Pairing_SW_Detect == 0x00){
		timer_id_Pairing_ClearSW =ns_timer_create(2000,Pairing_Clear_key_press_timeout_handler);
		Pairing_SW_Detect = 0x01;
	}
}

void HIBAKARI_peripheral_Pairing_ClearSW_Interrupt_H_detect(void)
{
	if(Pairing_SW_Detect == 0x01){
		ns_timer_cancel(timer_id_Pairing_ClearSW);
		Pairing_SW_Detect = 0x00;
	}

}




/**
 * @brief key press timer handler.
 */
void Pairing_key_press_timeout_handler(void)
{
  if(fw_mode)
		ke_timer_set(APP_SWITCH_CMD, TASK_APP, 20);
}

timer_hnd_t timer_id_Pairing;
void HIBAKARI_peripheral_Pairing_SW_Interrupt_L_detect(void)
{
	if(Pairing_SW_Detect == 0x00){
		timer_id_Pairing =ns_timer_create(2000,Pairing_key_press_timeout_handler);
		Pairing_SW_Detect = 0x01;
	}
}

void HIBAKARI_peripheral_Pairing_SW_Interrupt_H_detect(void)
{
	if(Pairing_SW_Detect == 0x01){
		ns_timer_cancel(timer_id_Pairing);
		Pairing_SW_Detect = 0x00;
	}

}





/****************************************************************************
function for alarm display and beep
*****************************************************************************/
static unsigned long int time_output=0;
static unsigned long int time_output_Delay=0;
static unsigned long int Grand_total=0;
static unsigned long int time_output_def=0;
static unsigned long int CHECK_LED_OUTPUT=0;
void HIBAKARI_peripheral_PowerON_App(void)
{
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA, ENABLE);
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
	GPIOx_Write(GPIO_LED_POWER_PORT,GPIO_LED_POWER_PIN,1);
	Flage_SLEEP=1;
}
void HIBAKARI_peripheral_PowerOFF_App(void)
{
    if((Flag_output==FALSE)&&(Flag_BLE_Disconnected==FALSE)&&(Flag_BLE_No_pairing==FALSE)&&(Flag_VBAT_Undervoltage==FALSE)&&(Flag_led_sensor==FALSE))
    {
         GPIOx_Write(GPIO_LED_POWER_PORT,GPIO_LED_POWER_PIN,0);
         Flage_SLEEP=0;
    }  
}
void HIBAKARI_peripheral_LED_Init(void)
{

}
void HIBAKARI_peripheral_LED_Start(void)
{
    CHECK_LED_OUTPUT++;
    NS_LOG_INFO("%s:%d %d\r\n",__FILE__, __LINE__,CHECK_LED_OUTPUT);
    if(CHECK_LED_OUTPUT>=6)
    {
        CHECK_LED_OUTPUT=0;
        NS_LOG_INFO("%s:%d CHECK_LED reset.\r\n",__FILE__, __LINE__);
        NVIC_SystemReset();   //Soft Reset
    }
    Grand_total++;
    if(Flag_output==FALSE)
    {
        Flag_output=TRUE;
        time_output=0;
        time_output_Delay=0;
        Grand_total=0;
        time_output_def=1;
				HIBAKARI_peripheral_PowerON_App();

        HIBAKARI_peripheral_Mng_Event_Machine(EVT_HIBA_PERI_LED_PROC);
    }
    else
    {
        time_output_def=5;
        if(Grand_total>4)time_output_Delay=0;
    }
}
void HIBAKARI_peripheral_LED_proc(void)
{   
	  uint8_t  volume_num[3];
	
		GPIOx_Init_input(GPIO_Volume_PORT,GPIO_Volume_PIN,GPIO_PULL_UP);
		delay_n_10us(300);
		volume_num[0]=GPIO_ReadInputDataBit(GPIO_Volume_PORT,GPIO_Volume_PIN);
		GPIOx_Init_input(GPIO_Volume_PORT,GPIO_Volume_PIN,GPIO_PULL_DOWN);
	
    time_output++;
    time_output_Delay++;
    if(((time_output>=5)&&(time_output_def<5))||((time_output_def>=5)&&(time_output_Delay>=time_output_def)))
    {
        Flag_output=FALSE;
        HIBAKARI_peripheral_PowerOFF_App();
			  GPIOx_Write(GPIO_LED_out_PORT,GPIO_LED_out_PIN,0);
				PwmOff();
    }
    else 
    {
        if(time_output % 2==1)
        {
					 GPIOx_Write(GPIO_LED_out_PORT,GPIO_LED_out_PIN,1);
					 PwmOff();
        }
        else 
        {
					 GPIOx_Write(GPIO_LED_out_PORT,GPIO_LED_out_PIN,0);
					 if(volume_num[0])
					 {
						 PwmInit();
						 NS_LOG_INFO("%s:%d BEEP\r\n",__FILE__, __LINE__);
					 }
        }
        
				NS_LOG_INFO("%s:%d %d %d\r\n",__FILE__, __LINE__,time_output,volume_num[0]);
				ke_timer_set(KINGJIM_TIMER_ID_LED, TASK_APP, 500);
                ke_timer_set(KINGJIM_TIMER_ID_TURN, TASK_APP, 450);
        CHECK_LED_OUTPUT=0;        
    }
}

void HIBAKARI_peripheral_LED_turn(void)
{
    GPIOx_Write(GPIO_LED_out_PORT,GPIO_LED_out_PIN,0);
    PwmOff();
    NS_LOG_INFO("%s:%d LED turn\r\n",__FILE__, __LINE__);
}
void HIBAKARI_peripheral_BUZZER_Init(void)
{

}
void HIBAKARI_peripheral_BUZZER_proc(void)
{

}





/****************************************************************************
function for VBATT and low batt LED
*****************************************************************************/
static unsigned char Flag_LED_VBAT_upturn=FALSE;
void HIBAKARI_peripheral_VBATT_MONITOR_Init(void)
{
    ke_timer_set(KINGJIM_TIMER_ID_ADC, TASK_APP, 500);

}
void HIBAKARI_peripheral_VBATT_MONITOR_Start(void)
{
    if(Flag_VBAT_Undervoltage==FALSE)
    {
        Flag_VBAT_Undervoltage=TRUE;
        HIBAKARI_peripheral_PowerON_App();
        GPIOx_Write(GPIO_LED_LowBatt_PORT,GPIO_LED_LowBatt_PIN,1);
        Flag_LED_VBAT_upturn=TRUE;
        ke_timer_set(KINGJIM_TIMER_ID_VBATT_LED, TASK_APP, 500);
    } 
}
void HIBAKARI_peripheral_VBATT_MONITOR_proc(void)
{
    if(Flag_VBAT_Undervoltage==TRUE)
    {
        if(Flag_LED_VBAT_upturn==TRUE)
        {
            Flag_LED_VBAT_upturn=FALSE;
            GPIOx_Write(GPIO_LED_LowBatt_PORT,GPIO_LED_LowBatt_PIN,1);
            ke_timer_set(KINGJIM_TIMER_ID_VBATT_LED, TASK_APP, 2000);             
        }
        else 
        {
            Flag_LED_VBAT_upturn=TRUE;
            GPIOx_Write(GPIO_LED_LowBatt_PORT,GPIO_LED_LowBatt_PIN,1);
            ke_timer_set(KINGJIM_TIMER_ID_VBATT_LED, TASK_APP, 500);          
        } 
    } 
}
void HIBAKARI_peripheral_VBATT_MONITOR_End(void)
{
    Flag_VBAT_Undervoltage=FALSE;
    HIBAKARI_peripheral_PowerOFF_App();
    GPIOx_Write(GPIO_LED_LowBatt_PORT,GPIO_LED_LowBatt_PIN,0);
}
static unsigned char FLAG_ADC_POWER_ON=FALSE;
static unsigned char Time_ADC_Long_sleep_count=0;
static unsigned char TIME_ADC_POWER_ON=0;
#define TIMER_ID_ADC  1200  //One hour/3
#define VBAT_ADC_Undervoltage 2400  //2.4VDC
#define VBAT_ADC_NotWork 2000  //2.0VDC

void HIBAKARI_peripheral_ADC_Control( void )
{
		unsigned char  i;
    uint32_t tmp,adcValVDDCORE2 = 0;
    unsigned short repeatCount = 3;
    unsigned short ADCCount = 3;
    uint32_t voltageVBAT;

	
    if((Flag_output==0)&&(FLAG_ADC_POWER_ON==FALSE)) //Sampling battery when alarm is no output
    {
        TIME_ADC_POWER_ON++;
        if(TIME_ADC_POWER_ON>ADCCount)
        {
            TIME_ADC_POWER_ON=0;
            FLAG_ADC_POWER_ON=TRUE;
        }

        for(i = 0; i < repeatCount; i++)
        {
            tmp=ADCInit();
            adcValVDDCORE2 += tmp;
        }
        
        adcValVDDCORE2 = adcValVDDCORE2 / repeatCount;
        
        voltageVBAT   = adcValVDDCORE2; 
				NS_LOG_INFO("%s:%d VBAT:%d mV\r\n",__FILE__, __LINE__,voltageVBAT);
        if(voltageVBAT < VBAT_ADC_Undervoltage) HIBAKARI_peripheral_Mng_Event_Machine(EVT_HIBA_PERI_VBATT_MONITOR_START);
        else HIBAKARI_peripheral_Mng_Event_Machine(EVT_HIBA_PERI_VBATT_MONITOR_END);  

        if(voltageVBAT < VBAT_ADC_NotWork)Flag_VBAT_NotWork=TRUE;
        else  Flag_VBAT_NotWork=FALSE;     
    }

    if(FLAG_ADC_POWER_ON==FALSE)
    {
        ke_timer_set(KINGJIM_TIMER_ID_ADC, TASK_APP, 50);       
    }
    else 
    {
        if(Flag_LED_POWER_ON==TRUE)  //First check the battery voltage when Power ON
        {
            if(Flag_VBAT_NotWork==FALSE)HIBAKARI_peripheral_LED_Start();
            Flag_LED_POWER_ON=FALSE;
        }

        Time_ADC_Long_sleep_count++;
        NS_LOG_INFO("%s:%d ADC_Long_sleep:%d \r\n",__FILE__, __LINE__,Time_ADC_Long_sleep_count);
        if(Time_ADC_Long_sleep_count>=4)
        {
            Time_ADC_Long_sleep_count=0;
            ke_timer_set(KINGJIM_TIMER_ID_ADC, TASK_APP, 200);
            FLAG_ADC_POWER_ON=FALSE;
        }
        else ke_timer_set(KINGJIM_TIMER_ID_ADC, TASK_APP, TIMER_ID_ADC*1000);
    }

}

int8_t HIBAKARI_peripheral_Read_VBATT_NotWork(void)
{
    return Flag_VBAT_NotWork;
}



/****************************************************************************
function for BLE Disconnected and No_pairing LED
*****************************************************************************/
static unsigned char Flag_LED_Disconnected_upturn=FALSE;
void HIBAKARI_peripheral_BLE_ConnectionLED_proc(void)
{
    Flag_BLE_Disconnected=FALSE;
    Flag_BLE_No_pairing=FALSE;
    HIBAKARI_peripheral_PowerOFF_App();   
		GPIOx_Write(GPIO_LED_BLEpair_PORT,GPIO_LED_BLEpair_PIN,0);
 
}
void HIBAKARI_peripheral_BLE_DisconnectedLED_Start(void)
{
    if(HIBAKARI_peripheral_Single_or_Multi_MODE() == 1)   //Multi mode,With BLE
    {
				HIBAKARI_peripheral_PowerON_App();  
        GPIOx_Write(GPIO_LED_BLEpair_PORT,GPIO_LED_BLEpair_PIN,1);

        Flag_LED_Disconnected_upturn=TRUE;
        Flag_BLE_Disconnected=TRUE;
				ke_timer_set(KINGJIM_TIMER_ID_BLE_DISCONNECTED_LED, TASK_APP, 100);
    }
}
void HIBAKARI_peripheral_BLE_DisconnectedLED_proc(void)
{
    if(HIBAKARI_peripheral_Single_or_Multi_MODE() == 1)   //Multi mode,With BLE
    {
        if(Flag_BLE_Disconnected==TRUE)
        {
            if(Flag_LED_Disconnected_upturn==TRUE)
            {
                Flag_LED_Disconnected_upturn=FALSE;
								GPIOx_Write(GPIO_LED_BLEpair_PORT,GPIO_LED_BLEpair_PIN,0);
            }
            else 
            {
                Flag_LED_Disconnected_upturn=TRUE;
								GPIOx_Write(GPIO_LED_BLEpair_PORT,GPIO_LED_BLEpair_PIN,1);
            }
            
						ke_timer_set(KINGJIM_TIMER_ID_BLE_DISCONNECTED_LED, TASK_APP, 100);						
        }
    }
}

void HIBAKARI_peripheral_led_sensor_Start(void)
{
	HIBAKARI_peripheral_PowerON_App();
   
    GPIOx_Write(GPIO_LED_BLEpair_PORT,GPIO_LED_BLEpair_PIN,1);
    Flag_led_sensor=TRUE;
    ke_timer_set(KINGJIM_TIMER_ID_LED_SENSOR, TASK_APP, 500);
}
void HIBAKARI_peripheral_led_sensor_end(void)
{ 
    Flag_led_sensor=FALSE;
    HIBAKARI_peripheral_PowerOFF_App();   
    GPIOx_Write(GPIO_LED_BLEpair_PORT,GPIO_LED_BLEpair_PIN,0);
}

static unsigned char COUNT_No_pairingLED_upturn=0;
void HIBAKARI_peripheral_BLE_No_pairingLED_Start(void)
{
	HIBAKARI_peripheral_PowerON_App();
    if(HIBAKARI_peripheral_Single_or_Multi_MODE() == 1)   //Multi mode,With BLE
    {
				HIBAKARI_peripheral_PowerON_App();   
        GPIOx_Write(GPIO_LED_BLEpair_PORT,GPIO_LED_BLEpair_PIN,1);

        Flag_BLE_No_pairing=TRUE;
        COUNT_No_pairingLED_upturn=1;
        Flag_BLE_Disconnected=FALSE;
        ke_timer_set(KINGJIM_TIMER_ID_BLE_NO_PAIRING_LED, TASK_APP, 300);
    }
}
void HIBAKARI_peripheral_BLE_No_pairingLED_proc(void)
{
    if(HIBAKARI_peripheral_Single_or_Multi_MODE() == 1)   //Multi mode,With BLE
    {    
        if(Flag_BLE_No_pairing==TRUE)
        {
            COUNT_No_pairingLED_upturn++;
            if (COUNT_No_pairingLED_upturn>=4)
            {
                COUNT_No_pairingLED_upturn=0;
                GPIOx_Write(GPIO_LED_BLEpair_PORT,GPIO_LED_BLEpair_PIN,0);
                ke_timer_set(KINGJIM_TIMER_ID_BLE_NO_PAIRING_LED, TASK_APP, 2000);
            }         
            else
            {
                if(COUNT_No_pairingLED_upturn %2 ==1)
                    GPIOx_Write(GPIO_LED_BLEpair_PORT,GPIO_LED_BLEpair_PIN,1); 
                else 
                    GPIOx_Write(GPIO_LED_BLEpair_PORT,GPIO_LED_BLEpair_PIN,0);
                ke_timer_set(KINGJIM_TIMER_ID_BLE_NO_PAIRING_LED, TASK_APP, 300);  
            }                   
        }
    }
}

static unsigned char Flag_connected_check_step=0;
void HIBAKARI_peripheral_connected_check_init(void)
{
	NS_LOG_INFO("%s:%d master connected check\r\n",__FILE__, __LINE__);
	Flag_connected_check_step=1;
	Flag_connected_check=0;
	ke_timer_set(KINGJIM_TIMER_ID_CON_CHECK, TASK_APP, 6000);
}
void HIBAKARI_peripheral_connected_check_proc(void)
{
	if(Flag_connected_check_step==1)
	{
		NS_LOG_INFO("master send 'M_check'\r\n");
		user_send_ble_data("M_check", 7);
		ke_timer_set(KINGJIM_TIMER_ID_CON_CHECK, TASK_APP, 1000);
		Flag_connected_check_step=2;
	}
	else if(Flag_connected_check_step==2)
	{
		if(Flag_connected_check==0)
			NVIC_SystemReset();;   //Soft Reset
	}
}


void HIBAKARI_peripheral_Mng_Event_Machine(unsigned char event)
{
	switch (event) {
		case EVT_HIBA_PERI_INIT:
			HIBAKARI_peripheral_Mng_Init();
			break;

		case EVT_HIBA_PERI_HUMAN_PROC:
			HIBAKARI_peripheral_HumanSensor_proc();
			break;

		case EVT_HIBA_PERI_LED_START:
		    HIBAKARI_peripheral_LED_Start();
			break;
		case EVT_HIBA_PERI_LED_PROC:
			HIBAKARI_peripheral_LED_proc();
			break;
		case EVT_HIBA_PERI_LED_TURN:
			HIBAKARI_peripheral_LED_turn();
			break;
		case EVT_HIBA_PERI_BUZZER_PROC:   //not use
			HIBAKARI_peripheral_BUZZER_proc();
			break;

		case HIBAKARI_PERI_VBATT_MONITOR_INIT:
            HIBAKARI_peripheral_VBATT_MONITOR_Init();
		    break;
		case EVT_HIBA_PERI_VBATT_MONITOR_START:
            HIBAKARI_peripheral_VBATT_MONITOR_Start();
		    break;
		case EVT_HIBA_PERI_VBATT_MONITOR_PROC:
			HIBAKARI_peripheral_VBATT_MONITOR_proc();
			break;
		case EVT_HIBA_PERI_VBATT_MONITOR_END:
			HIBAKARI_peripheral_VBATT_MONITOR_End();
			break;
		case EVT_HIBA_PERI_ADC_CONTROL:
			HIBAKARI_peripheral_ADC_Control();
			break;						

		case EVT_HIBA_PERI_BLE_CONNECTION_LED_PROC:
		    HIBAKARI_peripheral_BLE_ConnectionLED_proc();
			break;
		case EVT_HIBA_PERI_BLE_DISCONNECTED_LED_START:
		    HIBAKARI_peripheral_BLE_DisconnectedLED_Start();
			break;
		case EVT_HIBA_PERI_BLE_DISCONNECTED_LED_PROC:		
			HIBAKARI_peripheral_BLE_DisconnectedLED_proc();
			break;		
		case EVT_HIBA_PERI_BLE_NO_PAIRING_LED_START:
		    HIBAKARI_peripheral_BLE_No_pairingLED_Start();
			break;
		case EVT_HIBA_PERI_BLE_NO_PAIRING_LED_PROC:		
			HIBAKARI_peripheral_BLE_No_pairingLED_proc();
			break;

		case EVT_HIBA_PERI_CON_CHECK_INIT:		
			HIBAKARI_peripheral_connected_check_init();
			break;		
		case EVT_HIBA_PERI_CON_CHECK_PROC:		
			HIBAKARI_peripheral_connected_check_proc();
			break;
		case EVT_HIBA_PERI_CLEAR_RESET:		
			HIBAKARI_peripheral_Clear_reset();
			break;		
		case EVT_HIBA_PERI_LED_SENSOR:		
			HIBAKARI_peripheral_led_sensor_end();
			break;		
		default:
			break;
    }
}

/**
 * @brief  Enables or disables write access to IWDG_PR and IWDG_RLR registers.
 * @param IWDG_WriteAccess new state of write access to IWDG_PR and IWDG_RLR registers.
 *   This parameter can be one of the following values:
 *     @arg IWDG_WRITE_ENABLE Enable write access to IWDG_PR and IWDG_RLR registers
 *     @arg IWDG_WRITE_DISABLE Disable write access to IWDG_PR and IWDG_RLR registers
 */
void IWDG_WriteConfig(uint16_t IWDG_WriteAccess)
{
    /* Check the parameters */
    assert_param(IS_IWDG_WRITE(IWDG_WriteAccess));
    IWDG->KEY = IWDG_WriteAccess;
}

/**
 * @brief  Sets IWDG Prescaler value.
 * @param IWDG_Prescaler specifies the IWDG Prescaler value.
 *   This parameter can be one of the following values:
 *     @arg IWDG_PRESCALER_DIV4 IWDG prescaler set to 4
 *     @arg IWDG_PRESCALER_DIV8 IWDG prescaler set to 8
 *     @arg IWDG_PRESCALER_DIV16 IWDG prescaler set to 16
 *     @arg IWDG_PRESCALER_DIV32 IWDG prescaler set to 32
 *     @arg IWDG_PRESCALER_DIV64 IWDG prescaler set to 64
 *     @arg IWDG_PRESCALER_DIV128 IWDG prescaler set to 128
 *     @arg IWDG_PRESCALER_DIV256 IWDG prescaler set to 256
 */
void IWDG_SetPrescalerDiv(uint8_t IWDG_Prescaler)
{
    /* Check the parameters */
    assert_param(IS_IWDG_PRESCALER_DIV(IWDG_Prescaler));
    IWDG->PREDIV = IWDG_Prescaler;
}

/**
 * @brief  Sets IWDG Reload value.
 * @param Reload specifies the IWDG Reload value.
 *   This parameter must be a number between 0 and 0x0FFF.
 */
void IWDG_CntReload(uint16_t Reload)
{
    /* Check the parameters */
    assert_param(IS_IWDG_RELOAD(Reload));
    IWDG->RELV = Reload;
}

/**
 * @brief  Reloads IWDG counter with value defined in the reload register
 *   (write access to IWDG_PR and IWDG_RLR registers disabled).
 */
void IWDG_ReloadKey(void)
{
    IWDG->KEY = KEY_ReloadKey;
}

/**
 * @brief  Enables IWDG (write access to IWDG_PR and IWDG_RLR registers disabled).
 */
void IWDG_Enable(void)
{
    IWDG->KEY = KEY_EnableKey;
}
