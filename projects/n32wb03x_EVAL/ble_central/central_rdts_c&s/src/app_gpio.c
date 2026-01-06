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
 * @file app_gpio.c
 * @author NSING Firmware Team
 * @version v1.0.0
 *
 * @copyright Copyright (c) 2025, NSING Technologies Inc. All rights reserved.
 */
#include "app_gpio.h"
#include "ns_timer.h"
#include "global_func.h"
#include "ns_delay.h"
#include "ke_timer.h"
#include "app_ble.h"
#include "KINGJIM_peripheral_manager.h"
/** @addtogroup 
 * @{
 */
/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
#define KEY_PRESS_DELAY 100
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
uint8_t key1_irq_actived = 0;
uint8_t key2_irq_actived = 0;

/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/


/**
 * @brief  Configures LED GPIO.
 * @param Led Specifies the Led to be configured.
 *   This parameter can be GPIO_PIN_0~GPIO_PIN_13.
 */
void LedInit(GPIO_Module* GPIOx, uint16_t Pin)
{
    GPIO_InitType GPIO_InitStructure;

    /* Check the parameters */
    assert_param(IS_GPIO_ALL_PERIPH(GPIOx));

    /* Enable the GPIO Clock */
    if (GPIOx == GPIOA)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA, ENABLE);
    }
    else if (GPIOx == GPIOB)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
    }
    else
    {
        return;
    }

    /* Configure the GPIO pin as output push-pull */
    if (Pin <= GPIO_PIN_ALL)
    {
        GPIO_InitStruct(&GPIO_InitStructure);
        GPIO_InitStructure.Pin = Pin;
        GPIO_InitStructure.GPIO_Mode = GPIO_MODE_OUTPUT_PP;
        GPIO_InitPeripheral(GPIOx, &GPIO_InitStructure);
    }
}
/**
 * @brief  Turns selected Led on.
 * @param GPIOx x can be A to B to select the GPIO port.
 * @param Pin This parameter can be GPIO_PIN_0~GPIO_PIN_13.
 */
void LedOn(GPIO_Module* GPIOx, uint16_t Pin)
{    
    GPIO_SetBits(GPIOx, Pin);
}

/**
 * @brief  Turns selected Led Off.
 * @param GPIOx x can be A to B to select the GPIO port.
 * @param Pin This parameter can be GPIO_PIN_0~GPIO_PIN_13.
 */
void LedOff(GPIO_Module* GPIOx, uint16_t Pin)
{
    GPIO_ResetBits(GPIOx, Pin);
}

/**
 * @brief  Toggles the selected Led.
 * @param GPIOx x can be A to B to select the GPIO port.
 * @param Pin This parameter can be GPIO_PIN_0~GPIO_PIN_13.
 */
void LedBlink(GPIO_Module* GPIOx, uint16_t Pin)
{
    GPIO_TogglePin(GPIOx, Pin);
}


/**
 * @brief  Configures key port.
 */
void app_key_configuration(void)
{
    GPIO_InitType GPIO_InitStructure;
    EXTI_InitType EXTI_InitStructure;
    NVIC_InitType NVIC_InitStructure;

    /* Enable the GPIO Clock */
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB | RCC_APB2_PERIPH_AFIO, ENABLE);

    /*Configure the GPIO pin as input floating*/
    GPIO_InitStruct(&GPIO_InitStructure);
    GPIO_InitStructure.Pin          = KEY2_INPUT_PIN;
    GPIO_InitStructure.GPIO_Pull    = GPIO_PULL_UP;
    GPIO_InitPeripheral(KEY2_INPUT_PORT, &GPIO_InitStructure);

    GPIO_ConfigEXTILine(KEY2_INPUT_PORT_SOURCE, KEY2_INPUT_PIN_SOURCE);
        
    /*Configure key EXTI line*/
    EXTI_InitStructure.EXTI_Line    = KEY2_INPUT_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising; 
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_InitPeripheral(&EXTI_InitStructure);

    /*Set key input interrupt priority*/
    NVIC_InitStructure.NVIC_IRQChannel                   = KEY2_INPUT_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPriority           = 3;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);        
    
}

/**
 * @brief  re-configures key port aafter sleep.
 */
void app_key_reinit_after_sleep(void)
{
    /* Enable the GPIO Clock */
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB | RCC_APB2_PERIPH_AFIO, ENABLE);

}

/**
 * @brief key press timer handler.
 */
void app_key_press_timeout_handler(void)
{
    
    if(key2_irq_actived == 1)
    {
        LedOff(LED1_PORT, LED1_PIN);
        ke_timer_set(APP_SWITCH_CMD, TASK_APP, 500);
        key2_irq_actived = 0;
    }
    else if(key2_irq_actived == 2) 
    {
        //re-start timer if got irq after first created timer
        ns_timer_create(KEY_PRESS_DELAY,app_key_press_timeout_handler);
        key2_irq_actived = 1;
    }

}

/**
 * @brief  External lines 1 and 2 interrupt.
 */
void EXTI2_3_IRQHandler(void)
{
    unsigned char  read_key2;
	
    if ( EXTI_GetITStatus(KEY2_INPUT_EXTI_LINE)!= RESET)
    {
        read_key2=GPIO_ReadInputDataBit(GPIOB,GPIO_PIN_2);
        NS_LOG_INFO("%s:%d %d\r\n",__FILE__, __LINE__,read_key2);
                
        if(read_key2 == 0x00)
        {
            HIBAKARI_peripheral_Pairing_SW_Interrupt_L_detect();
        }
        else
        {
            HIBAKARI_peripheral_Pairing_SW_Interrupt_H_detect();
        }

        EXTI_ClrITPendBit(KEY2_INPUT_EXTI_LINE);
    }
    /*
    if ( EXTI_GetITStatus(KEY2_INPUT_EXTI_LINE)!= RESET)
    {
        
        if(key2_irq_actived == 0)
        {
            delay_n_10us(5);
            ns_timer_create(KEY_PRESS_DELAY,app_key_press_timeout_handler);
            key2_irq_actived = 1;
        }
        else if(key2_irq_actived == 1)
        {
            //if timer started, update flag
            key2_irq_actived = 2;
        }
        EXTI_ClrITPendBit(KEY2_INPUT_EXTI_LINE);
    }*/
}

void GPIOx_Init_input(GPIO_Module* GPIOx, uint16_t Pin, uint32_t Mode)
{
    GPIO_InitType GPIO_InitStructure;

    /* Check the parameters */
    assert_param(IS_GPIO_ALL_PERIPH(GPIOx));

    /* Enable the GPIO Clock */
    if (GPIOx == GPIOA)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA, ENABLE);
    }
    else if (GPIOx == GPIOB)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
    }
    else
    {
        return;
    }

				GPIO_InitStruct(&GPIO_InitStructure);
				GPIO_InitStructure.Pin = Pin;
				GPIO_InitStructure.GPIO_Mode = GPIO_MODE_INPUT;
				GPIO_InitStructure.GPIO_Pull    = Mode;
				GPIO_InitPeripheral(GPIOx, &GPIO_InitStructure);				
}

void app_key_configuration_TAL50(void)
{
    GPIO_InitType GPIO_InitStructure;
    EXTI_InitType EXTI_InitStructure;
    NVIC_InitType NVIC_InitStructure;

    /* Enable the GPIO Clock */
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB | RCC_APB2_PERIPH_AFIO, ENABLE);

    /*Configure the GPIO pin as input floating*/
    GPIO_InitStruct(&GPIO_InitStructure);
    GPIO_InitStructure.Pin          = KEY7_INPUT_PIN | KEY4_INPUT_PIN | KEY2_INPUT_PIN | KEY1_INPUT_PIN;
    GPIO_InitStructure.GPIO_Pull    = GPIO_PULL_UP;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);

    GPIO_ConfigEXTILine(KEY2_INPUT_PORT_SOURCE, KEY2_INPUT_PIN_SOURCE);
        
    /*Configure key EXTI line*/
    EXTI_InitStructure.EXTI_Line    = KEY2_INPUT_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling; 
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_InitPeripheral(&EXTI_InitStructure);

    /*Set key input interrupt priority*/
    NVIC_InitStructure.NVIC_IRQChannel                   = KEY2_INPUT_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPriority           = 3;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);  

		GPIO_ConfigEXTILine(KEY1_INPUT_PORT_SOURCE, KEY1_INPUT_PIN_SOURCE);
    /*Configure key EXTI line*/
    EXTI_InitStructure.EXTI_Line    = KEY1_INPUT_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling; 
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_InitPeripheral(&EXTI_InitStructure);

    /*Set key input interrupt priority*/
    NVIC_InitStructure.NVIC_IRQChannel                   = KEY1_INPUT_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPriority           = 4;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
 
		GPIO_ConfigEXTILine(KEY4_INPUT_PORT_SOURCE, KEY4_INPUT_PIN_SOURCE);
    /*Configure key EXTI line*/
    EXTI_InitStructure.EXTI_Line    = KEY4_INPUT_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling; 
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_InitPeripheral(&EXTI_InitStructure);

    /*Set key input interrupt priority*/
    NVIC_InitStructure.NVIC_IRQChannel                   = KEY4_INPUT_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPriority           = 5;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure); 
		
	// 	GPIO_ConfigEXTILine(KEY7_INPUT_PORT_SOURCE, KEY7_INPUT_PIN_SOURCE);
    // /*Configure key EXTI line*/
    // EXTI_InitStructure.EXTI_Line    = KEY7_INPUT_EXTI_LINE;
    // EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    // EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling; 
    // EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    // EXTI_InitPeripheral(&EXTI_InitStructure);

    // /*Set key input interrupt priority*/
    // NVIC_InitStructure.NVIC_IRQChannel                   = KEY7_INPUT_IRQn;
    // NVIC_InitStructure.NVIC_IRQChannelPriority           = 6;
    // NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    // NVIC_Init(&NVIC_InitStructure);		
}

void PwmInit (void)
{
		uint16_t PrescalerValue = 0;
	  GPIO_InitType GPIO_InitStructure;
		TIM_TimeBaseInitType TIM_TimeBaseStructure;
		OCInitType TIM_OCInitStructure;
		
    /* TIM3 clock enable */
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_TIM3, ENABLE);

    /* GPIOB clock enable */
    RCC_EnableAPB2PeriphClk( RCC_APB2_PERIPH_GPIOB| RCC_APB2_PERIPH_AFIO, ENABLE);

    GPIO_InitStruct(&GPIO_InitStructure);

    /* GPIOB Configuration:TIM3 Channel 1,2,3 and 4 as alternate function push-pull */
    GPIO_InitStructure.Pin        = GPIO_PIN_5;//GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7;
    GPIO_InitStructure.GPIO_Mode  = GPIO_MODE_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_SPEED_HIGH;
    GPIO_InitStructure.GPIO_Current = GPIO_DC_LOW;
    GPIO_InitStructure.GPIO_Alternate = GPIO_AF2_TIM3;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);

    /* -----------------------------------------------------------------------
    TIM3 Configuration: generate 4 PWM signals with 4 different duty cycles:
    The TIM3CLK frequency is set to SystemCoreClock (Hz), to get TIM3 counter
    clock at 16 MHz the Prescaler is computed as following:
     - Prescaler = (TIM3CLK / TIM3 counter clock) - 1
    SystemCoreClock is set to 32 MHz for CMT453X device

    The TIM3 is running at 40 KHz: TIM3 Frequency = TIM3 counter clock/(AR + 1)
                                                  = 16 MHz / 8000 = 2 KHz
    TIM3 Channel1 duty cycle = (TIM3_CCR1/ TIM3_ARR)* 100 = 75%
    TIM3 Channel2 duty cycle = (TIM3_CCR2/ TIM3_ARR)* 100 = 50%
    TIM3 Channel3 duty cycle = (TIM3_CCR3/ TIM3_ARR)* 100 = 25%
    TIM3 Channel4 duty cycle = (TIM3_CCR4/ TIM3_ARR)* 100 = 12.5%
    ----------------------------------------------------------------------- */
    /* Compute the prescaler value */
    PrescalerValue = (uint16_t)(SystemCoreClock / 16000000) - 1; 
    /* Time base configuration */
    TIM_TimeBaseStructure.Period    = (8000-1);
    TIM_TimeBaseStructure.Prescaler = PrescalerValue;
    TIM_TimeBaseStructure.ClkDiv    = 0;
    TIM_TimeBaseStructure.CntMode   = TIM_CNT_MODE_UP;

    TIM_InitTimeBase(TIM3, &TIM_TimeBaseStructure);

    /* PWM1 Mode configuration: Channel2 */
    TIM_OCInitStructure.OcMode      = TIM_OCMODE_PWM1;
    TIM_OCInitStructure.OcPolarity  = TIM_OC_POLARITY_HIGH;
    TIM_OCInitStructure.OutputState = TIM_OUTPUT_STATE_ENABLE;
    TIM_OCInitStructure.Pulse       = 1600;
    TIM_InitOc2(TIM3, &TIM_OCInitStructure);
    TIM_ConfigOc2Preload(TIM3, TIM_OC_PRE_LOAD_ENABLE);

    TIM_ConfigArPreload(TIM3, ENABLE);

    /* TIM3 enable counter */
    TIM_Enable(TIM3, ENABLE);	
}

void GPIOx_Init(GPIO_Module* GPIOx, uint16_t Pin, uint8_t Mode)
{
    GPIO_InitType GPIO_InitStructure;

    /* Check the parameters */
    assert_param(IS_GPIO_ALL_PERIPH(GPIOx));

    /* Enable the GPIO Clock */
    if (GPIOx == GPIOA)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA, ENABLE);
    }
    else if (GPIOx == GPIOB)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
    }
    else
    {
        return;
    }

    /* Configure the GPIO pin as output push-pull */
    if (Pin <= GPIO_PIN_ALL)
    {
			if(Mode==0)  //OUTPUT
			{
        GPIO_InitStruct(&GPIO_InitStructure);
        GPIO_InitStructure.Pin = Pin;
        GPIO_InitStructure.GPIO_Mode = GPIO_MODE_OUTPUT_PP;
        GPIO_InitPeripheral(GPIOx, &GPIO_InitStructure);
			}
			else  //INPUT
			{
				GPIO_InitStruct(&GPIO_InitStructure);
				GPIO_InitStructure.Pin = Pin;
				GPIO_InitStructure.GPIO_Mode = GPIO_MODE_INPUT;
				GPIO_InitStructure.GPIO_Pull    = GPIO_PULL_UP;
				GPIO_InitPeripheral(GPIOx, &GPIO_InitStructure);				
			}
    }
}

void PwmOff (void)
{
		TIM_Enable(TIM3, DISABLE);
    GPIOx_Init(GPIOB,GPIO_PIN_5,OUTPUT);	
    GPIOx_Write(GPIOB,GPIO_PIN_5,0);	
}

void GPIOx_Write(GPIO_Module* GPIOx, uint16_t Pin, uint8_t Level)
{
	if(Level)
		GPIO_SetBits(GPIOx, Pin);
	else 
		GPIO_ResetBits(GPIOx, Pin);
}

uint32_t ADCInit (void)
{
	uint32_t voltage=0;
	uint16_t ADCConvertedValue;

    /* Enable ADC clocks */
    RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_ADC, ENABLE);
        
    RCC_ConfigAdcClk(RCC_ADCCLK_SRC_AUDIOPLL);

    /* enable ADC 4M clock */
    RCC_Enable_ADC_CLK_SRC_AUDIOPLL(ENABLE);
	
		ADC_EnableBypassFilter(ADC, ENABLE);
		ADC_ConfigChannel(ADC, ADC_CTRL_CH_6);
		ADC_Enable(ADC, ENABLE);
		while(ADC_GetFlagStatus(ADC,ADC_FLAG_DONE) == RESET);
		ADC_ClearFlag(ADC,ADC_FLAG_DONE);  
		ADCConvertedValue = ADC_GetDat(ADC);
    
		voltage = ADC_ConverValueToVoltage(ADCConvertedValue, ADC_CTRL_CH_6);	
	
	return voltage;
}

void EXTI0_1_IRQHandler(void)
{
		unsigned char  read_key1;

    if ( EXTI_GetITStatus(KEY1_INPUT_EXTI_LINE)!= RESET)
    {
				read_key1=GPIO_ReadInputDataBit(GPIOB,GPIO_PIN_1);
				NS_LOG_INFO("%s:%d %d\r\n",__FILE__, __LINE__,read_key1);

				 if(read_key1 == 0x00)
				 {
					 HIBAKARI_peripheral_Pairing_ClearSW_Interrupt_L_detect();
         }
				 else
				 {
					 HIBAKARI_peripheral_Pairing_ClearSW_Interrupt_H_detect();
         }			
			
        EXTI_ClrITPendBit(KEY1_INPUT_EXTI_LINE);
    }
}

void EXTI4_12_IRQHandler(void)
{
			unsigned char  read_key4;//read_key7;

    if ( EXTI_GetITStatus(KEY4_INPUT_EXTI_LINE)!= RESET)
    {
				read_key4=GPIO_ReadInputDataBit(GPIOB,GPIO_PIN_4);
				NS_LOG_INFO("%s:%d %d\r\n",__FILE__, __LINE__,read_key4);
				HIBAKARI_peripheral_HumanSensor_Interrupt();

        EXTI_ClrITPendBit(KEY4_INPUT_EXTI_LINE);
    }
//    if ( EXTI_GetITStatus(KEY7_INPUT_EXTI_LINE)!= RESET)
//    {
//				read_key7=GPIO_ReadInputDataBit(GPIOB,GPIO_PIN_7);
//				HP_LOG_INFO("%s:%d %d\r\n",__FILE__, __LINE__,read_key7);

//				HIBAKARI_peripheral_Single_or_Multi_MODE();			
//			
//        EXTI_ClrITPendBit(KEY7_INPUT_EXTI_LINE);
//    }		
}

/**
 * @}
 */
