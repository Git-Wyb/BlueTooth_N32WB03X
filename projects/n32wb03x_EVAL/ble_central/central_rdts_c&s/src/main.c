/**
*     Copyright (c) 2025, NSING Technologies Inc.
* 
*     All rights reserved.
*
*     This software is the exclusive property of NSING Technologies Inc. (Hereinafter 
* referred to as NSING). This software, and the product of NSING described herein 
* (Hereinafter referred to as the Product) are owned by NSING under the laws and treaties
* of the People's Republic of China and other applicable jurisdictions worldwide.
*
*     NSING does not grant any license under its patents, copyrights, trademarks, or other 
* intellectual property rights. Names and brands of third party may be mentioned or referred 
* thereto (if any) for identification purposes only.
*
*     NSING reserves the right to make changes, corrections, enhancements, modifications, and 
* improvements to this software at any time without notice. Please contact NSING and obtain 
* the latest version of this software before placing orders.

*     Although NSING has attempted to provide accurate and reliable information, NSING assumes 
* no responsibility for the accuracy and reliability of this software.
* 
*     It is the responsibility of the user of this software to properly design, program, and test 
* the functionality and safety of any application made of this information and any resulting product. 
* In no event shall NSING be liable for any direct, indirect, incidental, special,exemplary, or 
* consequential damages arising in any way out of the use of this software or the Product.
*
*     NSING Products are neither intended nor warranted for usage in systems or equipment, any
* malfunction or failure of which may cause loss of human life, bodily injury or severe property 
* damage. Such applications are deemed, "Insecure Usage".
*
*     All Insecure Usage shall be made at user's risk. User shall indemnify NSING and hold NSING 
* harmless from and against all claims, costs, damages, and other liabilities, arising from or related 
* to any customer's Insecure Usage.

*     Any express or implied warranty with regard to this software or the Product, including,but not 
* limited to, the warranties of merchantability, fitness for a particular purpose and non-infringement
* are disclaimed to the fullest extent permitted by law.

*     Unless otherwise explicitly permitted by NSING, anyone may not duplicate, modify, transcribe
* or otherwise distribute this software for any purposes, in whole or in part.
*
*     NSING products and technologies shall not be used for or incorporated into any products or systems
* whose manufacture, use, or sale is prohibited under any applicable domestic or foreign laws or regulations. 
* User shall comply with any applicable export control laws and regulations promulgated and administered by 
* the governments of any countries asserting jurisdiction over the parties or transactions.
**/


/**
 * @file main.c
 * @author NSING Firmware Team
 * @version v1.0.0
 *
 * @copyright Copyright (c) 2025, NSING Technologies Inc. All rights reserved.
 */

/** @addtogroup 
 * @{
 */
 
/* Includes ------------------------------------------------------------------*/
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

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
#define DEMO_STRING  "\r\nRaw Data Transfer Server and Client(128bit UUID) demo\r\n"

/* Private constants ---------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/


/**
 * @brief  main function
 * @param   
 * @return 
 * @note   Note
 */

int main(void)
{
    //for hold the SWD before sleep
    delay_n_10us(200*1000); //2s
    
    NS_LOG_INIT();
    NS_LOG_INFO(DEMO_STRING);
    NS_LOG_INFO("\r\n***** AOYAGI Ver0.02.0 ******\r\n");
    NS_LOG_INFO("\r\n** Ble_library: N32WB03x_SDK_V2.0.0**\r\n");	
    if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_PORRSTF) != RESET)
    {
        NS_LOG_INFO("\r\n***** Reset by power on reset ******\r\n");
        Flag_POWER_ON=TRUE;
    } 
    else if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_SFTRSTF) != RESET) 
    {
        NS_LOG_INFO("\r\n***** Reset by soft reset **********\r\n");
    } 
    else if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_IWDGRSTF) != RESET) 
    {
        NS_LOG_INFO("\r\n***** Reset by WDT *****************\r\n");
    }
    	/* Clear reset flags */
    RCC_ClrFlag();

    /* Enable write access to IWDG_PR and IWDG_RLR registers */
    IWDG_WriteConfig(IWDG_WRITE_ENABLE);

    /* IWDG counter clock: LSI/128 */
    IWDG_SetPrescalerDiv(IWDG_PRESCALER_DIV128);

    /* Set counter reload value to obtain 4*1625ms==6.5s IWDG TimeOut.*/
    IWDG_CntReload(1625);
    
    /* Reload IWDG counter */
    IWDG_ReloadKey();

    /* Enable IWDG (the LSI oscillator will be enabled by hardware) */
    IWDG_Enable();
    
    app_ble_master_init();
    
    HIBAKARI_peripheral_Mng_Init();
	if(Single_or_Multi_MODE==0)
    {
        NS_LOG_INFO("%s:%d Single mode\r\n",__FILE__, __LINE__); 
    }
    else 
    {   
        if(fw_mode == 0)
        {
            // Restart scan
            ns_ble_start_scan();
            NS_LOG_INFO("%s:%d master mode\r\n",__FILE__, __LINE__);
        }
        else if(fw_mode == 1)
        {
            // Restart Advertising
            ns_ble_adv_start();
            NS_LOG_INFO("%s:%d slave mode\r\n",__FILE__, __LINE__);
        }
    }		
    
    ns_sleep_lock_release();
    // periph init 
    //app_key_configuration();
    //LedInit(LED1_PORT,LED1_PIN);  // power led
    //LedInit(LED2_PORT,LED2_PIN);  //connection state
    //LedOn(LED1_PORT,LED1_PIN);  
    
    //app_usart_dma_enable(ENABLE);
    //init text
    //usart_tx_dma_send((uint8_t*)DEMO_STRING, sizeof(DEMO_STRING)); 

    //delay_n_10us(500);
    //disable usart for enter sleep
    //app_usart_dma_enable(DISABLE);
    

    while (1)
    {
         /* Reload IWDG counter */
        IWDG_ReloadKey();
        /*schedule all pending events*/
        rwip_schedule();
        if(Flage_SLEEP==0)
        {
            //HP_LOG_INFO("%s:%d sleep\r\n",__FILE__, __LINE__);
            ns_sleep();
        }
    }
}

/**
 * @brief  user handle before enter sleep mode
 * @param  
 * @return 
 * @note   
 */
void app_sleep_prepare_proc(void)
{

}

/**
 * @brief  user handle after wake up from sleep mode
 * @param  
 * @return 
 * @note   
 */
void app_sleep_resume_proc(void)
{
    app_key_reinit_after_sleep();
    
}



/**
 * @}
 */

