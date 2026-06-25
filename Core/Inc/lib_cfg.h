/*
*********************************************************************************************************
*                                            uC/LIB
*                                    LIBRARY CONFIGURATION FILE
*
*  TARGET      : STM32 Nucleo-F429ZI (Cortex-M4, 168MHz, 256KB RAM)
*  PROJECT     : Modbus RTU Slave
*  COMPILER    : GCC (STM32CubeIDE / arm-none-eabi)
*  VERSION     : V1.39.01
*********************************************************************************************************
*/

#ifndef  LIB_CFG_MODULE_PRESENT
#define  LIB_CFG_MODULE_PRESENT


/*
*********************************************************************************************************
*                             MEMORY LIBRARY ARGUMENT CHECK
*
*  DEF_ENABLED  = Runtime checks on all memory function arguments (use during development/debug)
*  DEF_DISABLED = No checks, smaller/faster code (use for release/production)
*
*  RECOMMENDATION for STM32F429ZI:
*    During development  → DEF_ENABLED   (catch bugs early)
*    Final production    → DEF_DISABLED  (save ~200 bytes flash, faster)
*********************************************************************************************************
*/
#define  LIB_MEM_CFG_ARG_CHK_EXT_EN         DEF_DISABLED


/*
*********************************************************************************************************
*                         MEMORY LIBRARY ASSEMBLY OPTIMIZATION
*
*  DEF_ENABLED  = Use hand-written ASM for Mem_Copy/Mem_Set (faster on Cortex-M4)
*  DEF_DISABLED = Use C implementation
*
*  RECOMMENDATION for STM32F429ZI (Cortex-M4 with hardware multiply/DSP):
*    DEF_DISABLED — the GCC compiler already auto-vectorizes mem operations well.
*    Only enable if you measure a real performance bottleneck.
*********************************************************************************************************
*/
#define  LIB_MEM_CFG_OPTIMIZE_ASM_EN        DEF_DISABLED


/*
*********************************************************************************************************
*                                   MEMORY ALLOCATION / HEAP
*
*  LIB_MEM_CFG_DBG_INFO_EN:
*    DEF_ENABLED  = Track allocation names (useful for debugging heap usage)
*    DEF_DISABLED = No tracking (saves RAM)
*
*  LIB_MEM_CFG_HEAP_SIZE:
*    STM32F429ZI has 256KB RAM total.
*    Modbus stack uses very little dynamic memory.
*    1024 bytes is more than enough for uC/Modbus.
*    Increase if your application allocates more objects from the heap.
*
*  LIB_MEM_CFG_HEAP_PADDING_ALIGN:
*    Cortex-M4 requires 4-byte alignment for word access.
*    LIB_MEM_PADDING_ALIGN_NONE is fine since lib_mem.c handles natural alignment.
*
*  LIB_MEM_CFG_HEAP_BASE_ADDR:
*    Left undefined — heap is statically declared inside lib_mem.c as Mem_Heap[].
*    This is the simplest and safest option for bare-metal STM32.
*********************************************************************************************************
*/
#define  LIB_MEM_CFG_DBG_INFO_EN            DEF_DISABLED

#define  LIB_MEM_CFG_HEAP_SIZE              1024u               /* 1KB heap — sufficient for Modbus  */

#define  LIB_MEM_CFG_HEAP_PADDING_ALIGN     LIB_MEM_PADDING_ALIGN_NONE

/* LIB_MEM_CFG_HEAP_BASE_ADDR is NOT defined here              */
/* → heap goes into lib_mem.c Mem_Heap[] in STM32 SRAM         */


/*
*********************************************************************************************************
*                                 STRING FLOATING POINT
*
*  LIB_STR_CFG_FP_EN:
*    DEF_ENABLED  = Enable float-to-string / string-to-float functions
*    DEF_DISABLED = Disable (saves ~2KB flash, avoids pulling in soft-float libs)
*
*  RECOMMENDATION for STM32F429ZI + Modbus:
*    DEF_DISABLED — Modbus register values are integers (CPU_INT16U).
*    The Modbus float support (MODBUS_CFG_FP_EN) works at the register level
*    using raw IEEE-754 bit patterns — it does NOT need float-to-string conversion.
*    Only enable this if your debug/logging code needs to print float values as strings.
*
*  LIB_STR_CFG_FP_MAX_NBR_DIG_SIG:
*    Only relevant if FP_EN = DEF_ENABLED. Left at default.
*********************************************************************************************************
*/
#define  LIB_STR_CFG_FP_EN                  DEF_DISABLED

#define  LIB_STR_CFG_FP_MAX_NBR_DIG_SIG     LIB_STR_FP_MAX_NBR_DIG_SIG_DFLT


#endif  /* LIB_CFG_MODULE_PRESENT */