/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Common
 * FileName: Critical.h
 * Author: Ethan_z
 * CreateDate: 2026-07-28 20:49:34
 * Description: 
 *-----------------------------------------------------------------------------
 */

#ifndef CRITICAL_H_
#define CRITICAL_H_

#include "typedefs.h"

#define DISABLE_INTERRUPTS()                  __disable_irq()
#define ENABLE_INTERRUPTS()                   __enable_irq()

/**
  \brief   Enable IRQ Interrupts
  \details Enables IRQ interrupts by clearing the I-bit in the CPSR.
           Can only be executed in Privileged modes.
 */
static inline void __enable_irq(void)
{
  __asm volatile ("cpsie i" : : : "memory");
}


/**
  \brief   Disable IRQ Interrupts
  \details Disables IRQ interrupts by setting the I-bit in the CPSR.
           Can only be executed in Privileged modes.
 */
static inline void __disable_irq(void)
{
  __asm volatile ("cpsid i" : : : "memory");
}

#endif