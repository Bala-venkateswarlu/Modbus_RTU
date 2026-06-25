/*
 * mb_bsp.h
 *
 *  Created on: 28 Feb 2026
 *      Author: bala.v
 */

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
* Filename : mb_bsp.h
* Version  : V2.14.00
*
* Notes    : - port_nbr = 0  ->  USART3  (PD8=TX,  PD9=RX)  USB Type-B Virtual COM Port
*            - port_nbr = 1  ->  USART6  (PG14=TX, PG9=RX)  External RS-485/RS-232 header
*            - RTU timer     ->  TIM2 (32-bit general-purpose timer)
*
*********************************************************************************************************
*/

#ifndef  MB_BSP_H
#define  MB_BSP_H


/*
*********************************************************************************************************
*                                            INCLUDE FILES
*********************************************************************************************************
*/

#include  "mb.h"
#include  "stm32f4xx_hal.h"


/*
*********************************************************************************************************
*                                        PORT NUMBER DEFINES
*
*  Pass one of these as port_nbr argument to MB_CfgCh() in your application.
*
*  MB_BSP_UART_00  ->  USART3  PD8(TX)  PD9(RX)   ->  ST-Link USB Type-B VCP
*  MB_BSP_UART_01  ->  USART6  PG14(TX) PG9(RX)   ->  Arduino/Morpho header (RS-485/232)
*********************************************************************************************************
*/

#define  MB_BSP_UART_00             0u      /* USART3 -- USB Virtual COM Port    */
#define  MB_BSP_UART_01             1u      /* USART6 -- External header         */


/*
*********************************************************************************************************
*                                  RS-485 DIRECTION CONTROL  (Optional)
*
*  If you add a MAX485 / SN75176 transceiver on port 1 (USART6),
*  define DE/RE GPIO here and wire them to the transceiver direction pin.
*  Then add GPIO Set/Reset calls inside MB_CommTxIntEn() / MB_CommTxIntDis()
*  in mb_bsp.c.
*
*  Example:
*      #define  MB_BSP_RS485_DE_PORT       GPIOG
*      #define  MB_BSP_RS485_DE_PIN        GPIO_PIN_10
*
*  Leave commented out if using only the USB VCP (port 0).
*********************************************************************************************************
*/

/* #define  MB_BSP_RS485_DE_PORT       GPIOG        */
/* #define  MB_BSP_RS485_DE_PIN        GPIO_PIN_10  */


/*
*********************************************************************************************************
*                                        FUNCTION PROTOTYPES
*
*  These are called BY the uC/Modbus stack -- do NOT call them from your application.
*
*  Your application only needs to call:
*      MB_Init()   -- initialise stack + RTU timer
*      MB_CfgCh()  -- open a channel (configures UART via MB_CommPortCfg)
*      MB_Task()   -- bare-metal polling loop only (not needed with RTOS)
*********************************************************************************************************
*/

/*----- Serial port BSP functions ---------------------------------------------------*/
void  MB_CommExit    (void);

void  MB_CommPortCfg (MODBUS_CH  *pch,
                      CPU_INT08U  port_nbr,
                      CPU_INT32U  baud,
                      CPU_INT08U  bits,
                      CPU_INT08U  parity,
                      CPU_INT08U  stops);

void  MB_CommRxIntDis (MODBUS_CH  *pch);
void  MB_CommRxIntEn  (MODBUS_CH  *pch);

void  MB_CommTx1      (MODBUS_CH  *pch,
                       CPU_INT08U  c);

void  MB_CommTxIntDis (MODBUS_CH  *pch);
void  MB_CommTxIntEn  (MODBUS_CH  *pch);


/*----- RTU timer BSP functions -----------------------------------------------------*/
#if (MODBUS_CFG_RTU_EN == DEF_ENABLED)
void  MB_RTU_TmrInit        (void);
void  MB_RTU_TmrExit        (void);
void  MB_RTU_TmrISR_Handler (void);
#endif


/*----- Common ISR body (shared by both USART IRQ stubs) ----------------------------*/
void  MB_CommRxTxISR_Handler (CPU_INT08U  port_nbr);


/*----- NVIC IRQ handlers (override weak symbols in startup_stm32f429xx.s) ----------*/
void  USART3_IRQHandler (void);
void  USART6_IRQHandler (void);

#if (MODBUS_CFG_RTU_EN == DEF_ENABLED)
void  TIM2_IRQHandler   (void);
#endif


#endif  /* MB_BSP_H */
