/*
*********************************************************************************************************
*                                              uC/Modbus
*                                       The Embedded Modbus Stack
*
*                    Copyright 2003-2020 Silicon Laboratories Inc. www.silabs.com
*
*                                 SPDX-License-Identifier: APACHE-2.0
*
*********************************************************************************************************
*/

/*
*********************************************************************************************************
*
*                                            uC/Modbus
*
*                                    MODBUS BOARD SUPPORT PACKAGE
*                                    STM32 Nucleo-F429ZI (Cortex-M4)
*
* Filename : mb_bsp.c
* Version  : V2.14.00
*
* Notes    : - USART3 (PD8=TX, PD9=RX) --> USB Type-B via ST-LINK (Virtual COM Port, port_nbr = 0)
*            - USART6 (PG14=TX, PG9=RX) --> External RS-485/RS-232 header   (port_nbr = 1)
*            - RTU timer uses TIM2 (32-bit general-purpose timer)
*            - Compiled with STM32 HAL / LL drivers (stm32f4xx_hal.h)
*
*********************************************************************************************************
*/

/*
*********************************************************************************************************
*                                            INCLUDE FILES
*********************************************************************************************************
*/

#include <includes.h>
#include "stm32f4xx_hal.h"
#include "mb_bsp.h"
extern UART_HandleTypeDef huart6;

/*
*********************************************************************************************************
*                                            LOCAL DEFINES
*********************************************************************************************************
*/

/* Bit helpers (kept for readability, same as original) */
#define  BIT0   0x01u
#define  BIT1   0x02u
#define  BIT2   0x04u
#define  BIT3   0x08u
#define  BIT4   0x10u
#define  BIT5   0x20u
#define  BIT6   0x40u
#define  BIT7   0x80u

// void Debug_Print(const char *str)
//{
//    while (*str) {
//        while (!(USART6->SR & USART_SR_TXE));
//        USART6->DR = *str++;
//    }
//}

 void ISR_LogChar(char c)
{
    while (!(USART6->SR & USART_SR_TXE));  // wait only for DR empty
    USART6->DR = c;
}

extern void Debug_Print(const char *str);
 void ISR_LogStr(const char *str)
{
    while (*str) {
        while (!(USART6->SR & USART_SR_TXE));
        USART6->DR = *str++;
    }
}
 void ISR_LogHex(uint8_t val)
{
	const char hex[] = "0123456789ABCDEF";
	    ISR_LogStr("0x");
	    ISR_LogChar(hex[(val >> 4) & 0x0F]);   // high nibble
	    ISR_LogChar(hex[val & 0x0F]);           // low nibble
	    ISR_LogStr("\r\n");
}

/*
*********************************************************************************************************
*                                             LOCAL VARIABLES
*********************************************************************************************************
*/

/* Global flags — set in ISR, printed in main loop */
volatile uint8_t dbg_rx_flag = 0;
volatile uint8_t dbg_tx_flag = 0;
volatile uint8_t dbg_tim_flag = 0;

static  CPU_INT32U  MB_Tmr_ReloadCnts;

/* HAL UART handles – one per port */
static  UART_HandleTypeDef  MB_UART0_Handle;   /* USART3 – USB virtual COM (port 0) */
static  UART_HandleTypeDef  MB_UART1_Handle;   /* USART6 – external header  (port 1) */

/* TIM handle for RTU timer */
#if (MODBUS_CFG_RTU_EN == DEF_ENABLED)
static  TIM_HandleTypeDef   MB_RTU_TimHandle;  /* TIM2 */
#endif

/*
*********************************************************************************************************
*                                       LOCAL HELPER: GetHandle()
*********************************************************************************************************
*/

static  UART_HandleTypeDef *MB_GetHandle (CPU_INT08U port_nbr)
{
    switch (port_nbr) {
        case 0:  return &MB_UART0_Handle;
        case 1:  return &MB_UART1_Handle;
        default: return (UART_HandleTypeDef *)0;
    }
}

/*
*********************************************************************************************************
*                                             MB_CommExit()
*
* Description : Terminates Modbus communications; disables all channel interrupts.
*
* Argument(s) : none
* Return(s)   : none
* Caller(s)   : MB_Exit()
*********************************************************************************************************
*/

void  MB_CommExit (void)
{
    CPU_INT08U   ch;
    MODBUS_CH   *pch;

    pch = &MB_ChTbl[0];
    for (ch = 0; ch < MODBUS_CFG_MAX_CH; ch++) {
        MB_CommTxIntDis(pch);
        MB_CommRxIntDis(pch);
        pch++;
    }
}

/*
*********************************************************************************************************
*                                           MB_CommPortCfg()
*
* Description : Initializes USART hardware for the requested port/baud/parity/bits/stops.
*
* Argument(s) : pch       – pointer to the Modbus channel
*               port_nbr  – 0 = USART3 (USB-CDC), 1 = USART6 (header)
*               baud      – baud rate (e.g. 9600, 19200, 115200)
*               bits      – 7 or 8
*               parity    – MODBUS_PARITY_NONE / ODD / EVEN
*               stops     – 1 or 2
*
* Return(s)   : none
* Caller(s)   : MB_CfgCh()
*
* Notes       : STM32F4 word-length field includes the parity bit when parity is enabled,
*               so 8-data + parity  →  UART_WORDLENGTH_9B
*               8-data, no parity  →  UART_WORDLENGTH_8B
*               7-data + parity    →  UART_WORDLENGTH_8B  (7+1)
*               7-data, no parity  →  not a standard Modbus config; treated as 8-bit
*********************************************************************************************************
*/

void  MB_CommPortCfg (MODBUS_CH  *pch,
                      CPU_INT08U  port_nbr,
                      CPU_INT32U  baud,
                      CPU_INT08U  bits,
                      CPU_INT08U  parity,
                      CPU_INT08U  stops)
{
    UART_HandleTypeDef *huart;
    GPIO_InitTypeDef    gpio_init;
    CPU_INT32U          hal_parity;
    CPU_INT32U          hal_stopbits;
    CPU_INT32U          hal_wordlen;

    if (pch == (MODBUS_CH *)0) {
        return;
    }

    /* ---- Store config in channel ---- */
    pch->PortNbr  = port_nbr;
    pch->BaudRate = baud;
    pch->Parity   = parity;
    pch->Bits     = bits;
    pch->Stops    = stops;

    /* ---- Translate parity ---- */
    switch (parity) {
        case MODBUS_PARITY_ODD:   hal_parity = UART_PARITY_ODD;   break;
        case MODBUS_PARITY_EVEN:  hal_parity = UART_PARITY_EVEN;  break;
        default:                  hal_parity = UART_PARITY_NONE;  break;
    }

    /* ---- Translate stop bits ---- */
    hal_stopbits = (stops == 2) ? UART_STOPBITS_2 : UART_STOPBITS_1;

    /*
     * Word length (STM32 includes parity bit in the count):
     *   8 data + parity  → 9-bit frame
     *   8 data, no par   → 8-bit frame
     *   7 data + parity  → 8-bit frame
     */
    if (bits == 7) {
        hal_wordlen = UART_WORDLENGTH_8B;          /* 7 data + 1 parity = 8-bit frame */
    } else {
        hal_wordlen = (hal_parity != UART_PARITY_NONE) ? UART_WORDLENGTH_9B
                                                        : UART_WORDLENGTH_8B;
    }

    /* ---- Per-port GPIO + clock init ---- */
    switch (port_nbr) {

        /* ------------------------------------------------------------------
         * PORT 0 : USART3   PD8 (TX)  PD9 (RX)
         *          Connected to ST-LINK USB → appears as Virtual COM Port
         * ------------------------------------------------------------------ */
        case 0:
            __HAL_RCC_USART3_CLK_ENABLE();
            __HAL_RCC_GPIOD_CLK_ENABLE();

            /* TX = PD8 */
            gpio_init.Pin       = GPIO_PIN_8;
            gpio_init.Mode      = GPIO_MODE_AF_PP;
            gpio_init.Pull      = GPIO_NOPULL;
            gpio_init.Speed     = GPIO_SPEED_FREQ_HIGH;
            gpio_init.Alternate = GPIO_AF7_USART3;
            HAL_GPIO_Init(GPIOD, &gpio_init);

            /* RX = PD9 */
            gpio_init.Pin       = GPIO_PIN_9;
            gpio_init.Mode      = GPIO_MODE_AF_PP;
            HAL_GPIO_Init(GPIOD, &gpio_init);

            huart                    = &MB_UART0_Handle;
            huart->Instance          = USART3;
            huart->Init.BaudRate     = baud;
            huart->Init.WordLength   = hal_wordlen;
            huart->Init.StopBits     = hal_stopbits;
            huart->Init.Parity       = hal_parity;
            huart->Init.Mode         = UART_MODE_TX_RX;
            huart->Init.HwFlowCtl    = UART_HWCONTROL_NONE;
            huart->Init.OverSampling = UART_OVERSAMPLING_16;
            HAL_UART_Init(huart);

            /* Enable USART3 global interrupt in NVIC */
            HAL_NVIC_SetPriority(USART3_IRQn, 5, 0);
            HAL_NVIC_EnableIRQ(USART3_IRQn);

            /* Enable RXNE interrupt in peripheral */
            __HAL_UART_ENABLE_IT(huart, UART_IT_RXNE);
            break;

        /* ------------------------------------------------------------------
         * PORT 1 : USART6   Pc6 (TX)  Pc9 (RX)
         *          Brought out to Arduino / Morpho headers on Nucleo-144
         * ------------------------------------------------------------------ */
        case 1:
            __HAL_RCC_USART6_CLK_ENABLE();
            __HAL_RCC_GPIOC_CLK_ENABLE();

            /* TX = PC6 */
            gpio_init.Pin       = GPIO_PIN_6;
            gpio_init.Mode      = GPIO_MODE_AF_PP;
            gpio_init.Pull      = GPIO_NOPULL;
            gpio_init.Speed     = GPIO_SPEED_FREQ_HIGH;
            gpio_init.Alternate = GPIO_AF8_USART6;
            HAL_GPIO_Init(GPIOG, &gpio_init);

            /* RX = PC9 */
            gpio_init.Pin       = GPIO_PIN_7;
            gpio_init.Mode      = GPIO_MODE_AF_PP;
            HAL_GPIO_Init(GPIOG, &gpio_init);

            huart                    = &MB_UART1_Handle;
            huart->Instance          = USART6;
            huart->Init.BaudRate     = baud;
            huart->Init.WordLength   = hal_wordlen;
            huart->Init.StopBits     = hal_stopbits;
            huart->Init.Parity       = hal_parity;
            huart->Init.Mode         = UART_MODE_TX_RX;
            huart->Init.HwFlowCtl    = UART_HWCONTROL_NONE;
            huart->Init.OverSampling = UART_OVERSAMPLING_16;
            HAL_UART_Init(huart);

            /* Enable USART6 global interrupt in NVIC */
            HAL_NVIC_SetPriority(USART6_IRQn, 5, 0);
            HAL_NVIC_EnableIRQ(USART6_IRQn);

            /* Enable RXNE interrupt in peripheral */
            __HAL_UART_ENABLE_IT(huart, UART_IT_RXNE);
            break;

        default:
            break;
    }
}

/*
*********************************************************************************************************
*                                         MB_CommRxIntDis()
*
* Description : Disables the RXNE (receive) interrupt for the given channel.
*
* Argument(s) : pch  – pointer to the Modbus channel
* Return(s)   : none
* Caller(s)   : MB_CommExit()
*********************************************************************************************************
*/

void  MB_CommRxIntDis (MODBUS_CH  *pch)
{
    UART_HandleTypeDef *huart = MB_GetHandle(pch->PortNbr);

    if (huart != (UART_HandleTypeDef *)0) {
        __HAL_UART_DISABLE_IT(huart, UART_IT_RXNE);
    }
}

/*
*********************************************************************************************************
*                                          MB_CommRxIntEn()
*
* Description : Enables the RXNE (receive) interrupt for the given channel.
*
* Argument(s) : pch  – pointer to the Modbus channel
* Return(s)   : none
* Caller(s)   : MB_TxByte()
*********************************************************************************************************
*/

void  MB_CommRxIntEn (MODBUS_CH  *pch)
{
    UART_HandleTypeDef *huart = MB_GetHandle(pch->PortNbr);

    if (huart != (UART_HandleTypeDef *)0) {
        __HAL_UART_ENABLE_IT(huart, UART_IT_RXNE);
    }
}

/*
*********************************************************************************************************
*                                       MB_CommRxTxISR_Handler()
*
* Description : Common Rx/Tx ISR body – called by both port-specific ISR stubs.
*
* Argument(s) : port_nbr  – 0 or 1
* Return(s)   : none
* Caller(s)   : USART3_IRQHandler(), USART6_IRQHandler()
*
* Notes       : On STM32F4 the SR/DR approach is used (LL-style) because HAL's
*               interrupt model is callback-based and too heavy for Modbus timing.
*               Reading SR then DR clears RXNE and ORE flags atomically.
*********************************************************************************************************
*/

void  MB_CommRxTxISR_Handler (CPU_INT08U  port_nbr)
{
              CPU_INT08U   ch;
              MODBUS_CH   *pch;
    volatile  CPU_INT08U   rx_data;
              USART_TypeDef *USARTx;
              CPU_INT32U   sr;

    /* Find the Modbus channel assigned to this port */
    pch = &MB_ChTbl[0];
    for (ch = 0; ch < MODBUS_CFG_MAX_CH; ch++) {
        if (pch->PortNbr == port_nbr) {

            break;
        } else {
            pch++;
        }
    }

    /* Select hardware instance */
    USARTx = (port_nbr == 0) ? USART3 : USART6;

    /* Read Status Register (clears flags when DR is subsequently read) */
    sr = USARTx->SR;

    /* ---- Byte received? ---- */
    if (sr & USART_SR_RXNE) {
        rx_data = (CPU_INT08U)(USARTx->DR & 0xFFu);   /* Reading DR clears RXNE */

//        Debug_Print("byte_received\r\n");
//        HAL_UART_Transmit(&huart6, "received\r\n", 11, 10);

        dbg_rx_flag ++;
        pch->RxCtr++;
        MB_RxByte(pch, rx_data);
    }

    /* ---- Overrun? Clear it silently (read DR to flush) ---- */
    if (sr & USART_SR_ORE) {
        (void)(USARTx->DR);
    }

    /* ---- Transmit register empty? ---- */
    if ((sr & USART_SR_TXE) && (USARTx->CR1 & USART_CR1_TXEIE)) {
//    	Debug_Print("byte_transfered\r\n");
//    	HAL_UART_Transmit(&huart6, "transfer\r\n", 10, 10);

        pch->TxCtr++;
        dbg_tx_flag ++;
        MB_TxByte(pch);   /* Will call MB_CommTx1() or MB_CommTxIntDis() */
    }
}

/*
*********************************************************************************************************
*                          USART3 IRQ Handler  (port 0 – USB Virtual COM)
*********************************************************************************************************
*/

void  USART3_IRQHandler (void)
{
    MB_CommRxTxISR_Handler(0);
}

/*
*********************************************************************************************************
*                          USART6 IRQ Handler  (port 1 – external header)
*********************************************************************************************************
*/

//void  USART6_IRQHandler (void)
//{
//    MB_CommRxTxISR_Handler(1);
//}

/*
*********************************************************************************************************
*                                             MB_CommTx1()
*
* Description : Writes one byte to the UART transmit data register.
*
* Argument(s) : pch  – pointer to the Modbus channel
*               c    – byte to transmit
* Return(s)   : none
* Caller(s)   : MB_TxByte()
*********************************************************************************************************
*/

void  MB_CommTx1 (MODBUS_CH  *pch,
                  CPU_INT08U  c)
{
    USART_TypeDef *USARTx = (pch->PortNbr == 0) ? USART3 : USART6;
    USARTx->DR = (c & 0xFFu);
}

/*
*********************************************************************************************************
*                                         MB_CommTxIntDis()
*
* Description : Disables the TXE interrupt (end of transmission); re-enables RXNE.
*
* Argument(s) : pch  – pointer to the Modbus channel
* Return(s)   : none
* Caller(s)   : MB_CommExit(), MB_TxByte()
*********************************************************************************************************
*/

void  MB_CommTxIntDis (MODBUS_CH  *pch)
{
    UART_HandleTypeDef *huart = MB_GetHandle(pch->PortNbr);

    if (huart != (UART_HandleTypeDef *)0) {
        __HAL_UART_DISABLE_IT(huart, UART_IT_TXE);
        __HAL_UART_ENABLE_IT (huart, UART_IT_RXNE);  /* Stay ready to receive */
    }
}

/*
*********************************************************************************************************
*                                         MB_CommTxIntEn()
*
* Description : Enables the TXE interrupt to start a transmission.
*
* Argument(s) : pch  – pointer to the Modbus channel
* Return(s)   : none
* Caller(s)   : MB_Tx()
*********************************************************************************************************
*/

void  MB_CommTxIntEn (MODBUS_CH  *pch)
{
    UART_HandleTypeDef *huart = MB_GetHandle(pch->PortNbr);

    if (huart != (UART_HandleTypeDef *)0) {
        __HAL_UART_ENABLE_IT(huart, UART_IT_TXE);
        __HAL_UART_ENABLE_IT(huart, UART_IT_RXNE);
    }
}

/*
*********************************************************************************************************
*                                           MB_RTU_TmrInit()
*
* Description : Initialises TIM2 as the RTU inter-character timeout timer.
*               TIM2 is a 32-bit timer clocked from APB1 (max 90 MHz on F429ZI).
*               The prescaler is set so the counter ticks at 1 MHz (1 µs resolution),
*               then the auto-reload value produces the correct RTU period.
*
* Argument(s) : none  (uses global MB_RTU_Freq)
* Return(s)   : none
* Caller(s)   : MB_Init()
*********************************************************************************************************
*/

#if (MODBUS_CFG_RTU_EN == DEF_ENABLED)
void  MB_RTU_TmrInit (void)
{
    CPU_INT32U          apb1_clk;
    CPU_INT32U          tim_clk;
    CPU_INT32U          prescaler;
    TIM_HandleTypeDef  *htim = &MB_RTU_TimHandle;

    __HAL_RCC_TIM2_CLK_ENABLE();

    /*
     * On STM32F4, if APB1 prescaler != 1, the timer input clock = 2 × APB1.
     * SystemCoreClock = 180 MHz (typical for F429ZI at full speed).
     * APB1 max = 45 MHz  →  TIM2 input = 90 MHz.
     * We set prescaler so TIM2 ticks at 1 MHz.
     */
    apb1_clk = HAL_RCC_GetPCLK1Freq();
    tim_clk  = (RCC->CFGR & RCC_CFGR_PPRE1) ? (apb1_clk * 2u) : apb1_clk;

    prescaler           = (tim_clk / 1000000u) - 1u;   /* 1 µs tick              */
    MB_Tmr_ReloadCnts   = (1000000u / MB_RTU_Freq) - 1u;

    htim->Instance               = TIM2;
    htim->Init.Prescaler         = prescaler;
    htim->Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim->Init.Period            = MB_Tmr_ReloadCnts;
    htim->Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    HAL_TIM_Base_Init(htim);

    HAL_NVIC_SetPriority(TIM2_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);

//    char buf1[40];
//    sprintf(buf1, "TIM2 Period=%lu\r\n",
//            (unsigned long)MB_RTU_TimHandle.Init.Period);
//    Debug_Print(buf1);
//    char buf[60];
//    uint32_t apb1 = HAL_RCC_GetPCLK1Freq();
//    sprintf(buf, "APB1=%lu  TIM_CLK=%lu\r\n", apb1, apb1*2);
//    Debug_Print(buf);

    HAL_TIM_Base_Start_IT(htim);

    MB_RTU_TmrResetAll();
}
#endif

/*
*********************************************************************************************************
*                                           MB_RTU_TmrExit()
*
* Description : Stops and de-initialises TIM2.
*
* Argument(s) : none
* Return(s)   : none
* Caller(s)   : MB_Exit()
*********************************************************************************************************
*/

#if (MODBUS_CFG_RTU_EN == DEF_ENABLED)
void  MB_RTU_TmrExit (void)
{
    HAL_TIM_Base_Stop_IT(&MB_RTU_TimHandle);
    HAL_TIM_Base_DeInit(&MB_RTU_TimHandle);
    __HAL_RCC_TIM2_CLK_DISABLE();
}
#endif

/*
*********************************************************************************************************
*                                       MB_RTU_TmrISR_Handler()
*
* Description : TIM2 update-event ISR – called at MB_RTU_Freq Hz.
*
* Argument(s) : none
* Return(s)   : none
* Caller(s)   : TIM2_IRQHandler()
*********************************************************************************************************
*/

#if (MODBUS_CFG_RTU_EN == DEF_ENABLED)
//void  MB_RTU_TmrISR_Handler (void)
//{
//    __HAL_TIM_CLEAR_IT(&MB_RTU_TimHandle, TIM_IT_UPDATE);
//
//    MB_RTU_TmrCtr++;
//    MB_RTU_TmrUpdate();
//}


void MB_RTU_TmrISR_Handler(void)
{
    __HAL_TIM_CLEAR_IT(&MB_RTU_TimHandle, TIM_IT_UPDATE);
    static CPU_INT32U tmr_count = 0;
    tmr_count++;
    if (tmr_count >= 1000u) {
        tmr_count = 0;
        dbg_tim_flag ++;   /* ← flag only, print in main loop */
    }
    MB_RTU_TmrCtr++;
    MB_RTU_TmrUpdate();
}

/* TIM2 global IRQ – must be present once in the project */
void  TIM2_IRQHandler (void)
{
    MB_RTU_TmrISR_Handler();
}
#endif
