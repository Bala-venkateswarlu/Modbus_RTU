///*
//*********************************************************************************************************
//*                                              uC/Modbus
//*                                       The Embedded Modbus Stack
//*
//*                    Copyright 2003-2020 Silicon Laboratories Inc. www.silabs.com
//*
//*                                 SPDX-License-Identifier: APACHE-2.0
//*
//*               This software is subject to an open source license and is distributed by
//*                Silicon Laboratories Inc. pursuant to the terms of the Apache License,
//*                    Version 2.0 available at www.apache.org/licenses/LICENSE-2.0.
//*
//*********************************************************************************************************
//*/
//
///*
//*********************************************************************************************************
//*                         uC/MODBUS TARGET SPECIFIC DATA ACCESS FUNCTIONS (Template)
//*
//* Filename : mb_data.c
//* Version  : V2.14.00
//*********************************************************************************************************
//* Note(s)  :
//*********************************************************************************************************
//*/
//
////#include<main.h>
//#include <mb.h>
////#include <stdint.h>
////#include <stdio.h>
////#include <string.h>
////uint16_t HoldingReg[10]={0,1111,2222,3333,4444,5555,6666,7777,8888,9999};
////uint16_t InputReg[10];
////uint16_t rx[10];
//
//CPU_INT16U HoldingReg[10]={0,1111,2222,3333,4444,5555,6666,7777,8888,9999};
//CPU_INT16U InputReg[10];
//CPU_INT16U rx[10];
//
///* USER DEFINED HoldingRegRd function */
//
// CPU_INT16U MB_HoldingRegRd( CPU_INT16U reg_addr ,CPU_INT16U *err )
//{
//	CPU_SR_ALLOC();
//	if (reg_addr>= 10) {
//	        *err = 1;          // error
//	        return 0;
//	    }
//CPU_CRITICAL_ENTER();       // disable interrupt
//	    *err = 0;              // ok
//
//	    return HoldingReg[reg_addr];
//CPU_CRITICAL_EXIT(); //enable interrupt
//}
//
//
//
////CPU_BOOLEAN MB_HoldingRegRd( MODBUS_CH  *pch,
////                             CPU_INT16U  reg_addr,
////                             CPU_INT16U *p_reg_val )
////{
////    CPU_SR_ALLOC();
////
////    if (reg_addr >= 10) {
////        return DEF_FAIL;
////    }
////
////    CPU_CRITICAL_ENTER();
////    *p_reg_val = HoldingReg[reg_addr];
////    CPU_CRITICAL_EXIT();
////
////    return DEF_OK;
////}


/*
*********************************************************************************************************
*                         uC/MODBUS TARGET SPECIFIC DATA ACCESS FUNCTIONS
* Filename : mb_data.c
*********************************************************************************************************
*/

#include <mb.h>

/* ---- Register Storage ---- */
CPU_INT16U HoldingReg[10] = {0, 1111, 2222, 3333, 4444, 5555, 6666, 7777, 8888, 9999};
CPU_INT16U InputReg[10]   = {100, 200, 300, 400, 500, 600, 700, 800, 900, 1000};
CPU_BOOLEAN Coils[16]     = {0};
CPU_BOOLEAN DiscreteIn[8] = {1, 0, 1, 0, 1, 0, 1, 0};

/*
*********************************************************************************************************
*  MB_HoldingRegRd()  —  FC03  Read Holding Register
*  Signature MUST match: CPU_INT16U  MB_HoldingRegRd(CPU_INT16U reg, CPU_INT16U *err)
*********************************************************************************************************
*/
CPU_INT16U  MB_HoldingRegRd (CPU_INT16U  reg_addr,
                              CPU_INT16U *err)
{
    CPU_SR_ALLOC();

    if (reg_addr >= 10) {
        *err = MODBUS_ERR_RANGE;
        return (0u);
    }

    CPU_CRITICAL_ENTER();
    *err = MODBUS_ERR_NONE;
    CPU_INT16U val = HoldingReg[reg_addr];
    CPU_CRITICAL_EXIT();

    return (val);
}

/*
*********************************************************************************************************
*  MB_HoldingRegWr()  —  FC06 / FC16  Write Holding Register
*  Signature MUST match: void  MB_HoldingRegWr(CPU_INT16U reg, CPU_INT16U val, CPU_INT16U *err)
*********************************************************************************************************
*/
void  MB_HoldingRegWr (CPU_INT16U  reg_addr,
                       CPU_INT16U  reg_val,
                       CPU_INT16U *err)
{
    CPU_SR_ALLOC();

    if (reg_addr >= 10) {
        *err = MODBUS_ERR_RANGE;
        return;
    }

    CPU_CRITICAL_ENTER();
    HoldingReg[reg_addr] = reg_val;
    *err = MODBUS_ERR_NONE;
    CPU_CRITICAL_EXIT();
}

/*
*********************************************************************************************************
*  MB_InRegRd()  —  FC04  Read Input Register
*  Signature MUST match: CPU_INT16U  MB_InRegRd(CPU_INT16U reg, CPU_INT16U *err)
*********************************************************************************************************
*/
CPU_INT16U  MB_InRegRd (CPU_INT16U  reg_addr,
                        CPU_INT16U *err)
{
    CPU_SR_ALLOC();

    if (reg_addr >= 10) {
        *err = MODBUS_ERR_RANGE;
        return (0u);
    }

    CPU_CRITICAL_ENTER();
    *err = MODBUS_ERR_NONE;
    CPU_INT16U val = InputReg[reg_addr];
    CPU_CRITICAL_EXIT();

    return (val);
}

/*
*********************************************************************************************************
*  MB_CoilRd()  —  FC01  Read Coil
*  Signature MUST match: CPU_BOOLEAN  MB_CoilRd(CPU_INT16U coil, CPU_INT16U *err)
*********************************************************************************************************
*/
CPU_BOOLEAN  MB_CoilRd (CPU_INT16U  coil,
                        CPU_INT16U *err)
{
    if (coil >= 16) {
        *err = MODBUS_ERR_RANGE;
        return (DEF_FALSE);
    }
    *err = MODBUS_ERR_NONE;
    return (Coils[coil]);
}

/*
*********************************************************************************************************
*  MB_CoilWr()  —  FC05 / FC15  Write Coil
*  Signature MUST match: void  MB_CoilWr(CPU_INT16U coil, CPU_BOOLEAN val, CPU_INT16U *err)
*********************************************************************************************************
*/
void  MB_CoilWr (CPU_INT16U   coil,
                 CPU_BOOLEAN  coil_val,
                 CPU_INT16U  *err)
{
    if (coil >= 16) {
        *err = MODBUS_ERR_RANGE;
        return;
    }
    Coils[coil] = coil_val;
    *err = MODBUS_ERR_NONE;
}

/*
*********************************************************************************************************
*  MB_DIRd()  —  FC02  Read Discrete Input
*  Signature MUST match: CPU_BOOLEAN  MB_DIRd(CPU_INT16U di, CPU_INT16U *err)
*********************************************************************************************************
*/
CPU_BOOLEAN  MB_DIRd (CPU_INT16U  di,
                      CPU_INT16U *err)
{
    if (di >= 8) {
        *err = MODBUS_ERR_RANGE;
        return (DEF_FALSE);
    }
    *err = MODBUS_ERR_NONE;
    return (DiscreteIn[di]);
}
