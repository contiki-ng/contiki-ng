/*
 * Copyright (C) 2020 Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
 * OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/**
 * \addtogroup nrf
 * @{
 *
 * \addtogroup nrf-arm ARM Handler
 * @{
 *
 * \addtogroup nrf-hardfault Hardfault Handler
 * @{
 * 
 * \file
 *         Hardfault Handler implementation for the nRF.
 * \author
 *         Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
 *
 */
/*---------------------------------------------------------------------------*/
#include "contiki.h"
#include "lib/dbg-io/dbg.h"

#include "cmsis_compiler.h"
#include "nrf.h"
/* The normal world's RAM, for the extended handlers. */
#if TRUSTZONE_SECURE && NRF_HARDFAULT_HANDLER_EXTENDED
#include "region_defs.h"
#endif

/*---------------------------------------------------------------------------*/
/*
 * Fault reports use dbg_putchar, the only output that may be assumed to
 * work here. On a USB console, as on the nRF52840 Dongle, its output
 * never leaves the board, and only the report saved for the next boot
 * remains.
 */
static void __attribute__((noinline))
fault_put_str(const char *s)
{
  while(*s) {
    dbg_putchar(*s++);
  }
}
/*---------------------------------------------------------------------------*/
static void
fault_reset(void)
{
  /* Brief delay for the debug output to flush */
  for(volatile int i = 0; i < 50000; i++) {
  }
  NVIC_SystemReset();
}
/*---------------------------------------------------------------------------*/
/* The short report, for faults that the extended handlers or, in a
   secure world, tz-fault.c do not cover. */
static void __attribute__((unused))
fault_print_and_reset(const char *report)
{
  fault_put_str(report);
  fault_reset();
}
/*---------------------------------------------------------------------------*/
#if NRF_HARDFAULT_HANDLER_EXTENDED
/*---------------------------------------------------------------------------*/
typedef struct HardFault_stack { /**< HardFault Stack */
  uint32_t r0;    /**< R0 register. */
  uint32_t r1;    /**< R1 register. */
  uint32_t r2;    /**< R2 register. */
  uint32_t r3;    /**< R3 register. */
  uint32_t r12;   /**< R12 register. */
  uint32_t lr;    /**< Link register. */
  uint32_t pc;    /**< Program counter. */
  uint32_t psr;   /**< Program status register. */
} HardFault_stack_t;
/*---------------------------------------------------------------------------*/
/*
 * Crash info saved to .noinit RAM, which survives NVIC_SystemReset(): the
 * startup code does not zero it. hardfault_print_saved_crash(), called
 * by the platform at boot, prints it.
 */
#define CRASH_MAGIC 0xDEADF007UL
#define HF_CANARY_VALUE 0xFA17FA17UL
/* The main stack the fault handler needs: about 130 bytes are used. */
#define FAULT_STACK_MARGIN 256

typedef struct {
  uint32_t magic;
  uint32_t pc;
  uint32_t lr;
  uint32_t psr;
  uint32_t cfsr;
  uint32_t hfsr;
  uint32_t r0;
  uint32_t r1;
  uint32_t r2;
  uint32_t r3;
  uint32_t r12;
  uint32_t mmfar;
  uint32_t bfar;
} crash_info_t;

__attribute__((section(".noinit"))) crash_info_t crash_info;
/* Set when the HardFault handler runs */
__attribute__((section(".noinit"))) volatile uint32_t hf_canary;
/*---------------------------------------------------------------------------*/
/* Print the label followed by the value in hex. */
static void __attribute__((noinline))
fault_put_field(const char *label, uint32_t v)
{
  static const char hex[] = "0123456789abcdef";

  fault_put_str(label);
  for(int s = 28; s >= 0; s -= 4) {
    dbg_putchar(hex[(v >> s) & 0xf]);
  }
}
/*---------------------------------------------------------------------------*/
/**
 * @brief Check and print any saved crash info from a previous fault.
 *        Call this early in boot (after UART is initialized).
 */
void
hardfault_print_saved_crash(void)
{
  int hard_fault = hf_canary == HF_CANARY_VALUE;

  /* Stay quiet on normal boots: .noinit contains arbitrary stale RAM. */
  if(!hard_fault && crash_info.magic != CRASH_MAGIC) {
    return;
  }

  /* Only the HardFault handler sets the canary. */
  if(hard_fault) {
    fault_put_field("C=", HF_CANARY_VALUE);
    dbg_putchar(' ');
  }
  fault_put_field("M=", crash_info.magic);
  dbg_putchar('\n');
  if(hard_fault) {
    fault_put_str("!HF\n");
    hf_canary = 0;
  }

  /* The handler ran but did not finish saving: the rest is stale. */
  if(crash_info.magic != CRASH_MAGIC) {
    fault_put_str("*** PREVIOUS CRASH: no report saved ***\n");
    return;
  }

  /* Clear magic so we don't print again on next boot */
  crash_info.magic = 0;

  fault_put_field("\n*** PREVIOUS CRASH ***\nPC=", crash_info.pc);
  fault_put_field(" LR=", crash_info.lr);
  fault_put_field(" PSR=", crash_info.psr);
  fault_put_field("\nR0=", crash_info.r0);
  fault_put_field(" R1=", crash_info.r1);
  fault_put_field(" R2=", crash_info.r2);
  fault_put_field(" R3=", crash_info.r3);
  fault_put_field("\nR12=", crash_info.r12);
  fault_put_field(" CFSR=", crash_info.cfsr);
  fault_put_field(" HFSR=", crash_info.hfsr);
  dbg_putchar('\n');

  if(crash_info.cfsr & SCB_CFSR_MMARVALID_Msk) {
    fault_put_field("MMFAR=", crash_info.mmfar);
    dbg_putchar('\n');
  }
  if(crash_info.cfsr & SCB_CFSR_BFARVALID_Msk) {
    fault_put_field("BFAR=", crash_info.bfar);
    dbg_putchar('\n');
  }
  fault_put_str("*** END CRASH ***\n");
}
/*---------------------------------------------------------------------------*/
/*
 * Save a fault for the report at the next boot. p_stack_address is the
 * frame the entry code found, or NULL if it had none to give.
 */
static void
fault_save(uint32_t *p_stack_address, uint32_t exc_return)
{
  /* Set by the first save after a reset (.bss): a fault inside a fault
     handler, such as in its printing, keeps the first report. */
  static volatile uint8_t saved;
  HardFault_stack_t frame;
  uint32_t cfsr = SCB->CFSR;
  uint32_t mmfar = SCB->MMFAR;

  if(saved) {
    return;
  }
  saved = 1;

#if TRUSTZONE_SECURE
  if(!(exc_return & EXC_RETURN_S)) {
    /* The MemManage and UsageFault status is banked: a normal-world
       fault sets the normal world's, which goes with its MMFAR. */
    cfsr = (cfsr & SCB_CFSR_BUSFAULTSR_Msk) |
      (SCB_NS->CFSR & (SCB_CFSR_MEMFAULTSR_Msk | SCB_CFSR_USGFAULTSR_Msk));
    mmfar = SCB_NS->MMFAR;
  } else if(p_stack_address != NULL && !(exc_return & EXC_RETURN_DCRS)) {
    /* A secure frame lies above an additional state context, the
       integrity signature and r4-r11, when DCRS is clear; the entry
       code's bounds allow for it. */
    p_stack_address += 10;
  }
#else
  (void)exc_return;
#endif

  /* An earlier report is invalid until this one's status is saved. */
  crash_info.magic = 0;
  __DSB();

  crash_info.cfsr = cfsr;
  crash_info.hfsr = SCB->HFSR;
  crash_info.mmfar = mmfar;
  crash_info.bfar = SCB->BFAR;
  /* No frame yet: do not report the previous crash's registers. */
  crash_info.pc = crash_info.lr = crash_info.psr = 0;
  crash_info.r0 = crash_info.r1 = crash_info.r2 = crash_info.r3 = 0;
  crash_info.r12 = 0;

  /* The magic says that crash_info is valid, which the status is alone. */
  __DSB();
  crash_info.magic = CRASH_MAGIC;

  /* The frame is read last, and whole: if the read faults, the report
     above stands. */
  if(p_stack_address == NULL) {
    return;
  }
  frame = *(const HardFault_stack_t *)p_stack_address;
  __DSB();
  crash_info.pc  = frame.pc;
  crash_info.lr  = frame.lr;
  crash_info.psr = frame.psr;
  crash_info.r0  = frame.r0;
  crash_info.r1  = frame.r1;
  crash_info.r2  = frame.r2;
  crash_info.r3  = frame.r3;
  crash_info.r12 = frame.r12;
}
/*---------------------------------------------------------------------------*/
/**
 * @brief Hard fault final handling
 *
 * An override may halt or reset at once; if it returns, the handler
 * resets after a delay for the report to get out.
 */
__WEAK void
HardFault_process(void)
{
}
/*---------------------------------------------------------------------------*/
/*
 * The C handler of HardFault, MemManage, BusFault and UsageFault: it
 * saves the fault, then prints it, since the console may not work at the
 * fault, and resets. A TrustZone secure world enables the last three, so
 * they do not escalate to HardFault there.
 */
static void
fault_c_handler(uint32_t *p_stack_address, uint32_t exc_return)
{
  /* By exception number, 3 to 6. */
  static const char *const tags[] = {
    "\nHF! PC=", "\nMM! PC=", "\nBF! PC=", "\nUF! PC="
  };
  uint32_t exception = __get_IPSR() & IPSR_ISR_Msk;
  int hard_fault = exception == HardFault_IRQn + 16;

  if(hard_fault) {
    hf_canary = HF_CANARY_VALUE;
  }
  fault_save(p_stack_address, exc_return);

  fault_put_field(tags[(exception - 3) & 3], crash_info.pc);
  fault_put_field(" LR=", crash_info.lr);
  fault_put_field(" CF=", crash_info.cfsr);
  fault_put_field(" HF=", crash_info.hfsr);
  if(crash_info.cfsr & SCB_CFSR_BFARVALID_Msk) {
    fault_put_field(" BFAR=", crash_info.bfar);
  }
  if(crash_info.cfsr & SCB_CFSR_MMARVALID_Msk) {
    fault_put_field(" MMFAR=", crash_info.mmfar);
  }
  dbg_putchar('\n');

  if(hard_fault) {
    HardFault_process();
  }
  fault_reset();
}
/*---------------------------------------------------------------------------*/
/*
 * Fault handler entry: r0 points at the faulting context's exception
 * frame, r1 holds EXC_RETURN. Bit 2 of EXC_RETURN selects MSP or PSP,
 * so no single literal such as 0xFFFFFFFD identifies the stack. In a
 * secure world, bit 6 clear means the normal world faulted: bit 2 is then
 * the secure SPSEL, and a normal-world thread (bit 3) uses PSP_NS when
 * CONTROL_NS.SPSEL is set, MSP_NS otherwise. A frame on a process stack
 * or on the normal world's stacks is read only if all of it lies in RAM
 * that can hold it, below the main stack or in the normal world's RAM. A
 * main stack outside its area, or too close to its limit for the
 * handler, is moved to the top. A frame on it is kept if all of it lies
 * in RAM, so that a stack overflow is reported with its PC; otherwise
 * it is given up (r0 = 0).
 *
 * Operands: %0 the C handler, %1 the room a frame takes (with an
 * additional state context in a secure world), %2 the stack margin, and
 * in a secure world %3 and %4 the lowest and highest start of a frame in
 * the normal world's RAM.
 */
static void __attribute__((naked))
fault_entry(void)
{
  __ASM volatile (
    "   .syntax unified                        \n"
#if TRUSTZONE_SECURE
    "   tst   lr, #0x40                        \n"
    "   beq   fault_NsFrame                    \n"
#endif
    "   tst   lr, #4                           \n"
    "   ite   eq                               \n"
    "   mrseq r0, MSP                          \n"
    "   mrsne r0, PSP                          \n"
    "   beq   fault_CheckStack                 \n"
    "   ldr   r1, =__data_start__              \n"
    "   ldr   r2, =__StackLimit - %c1          \n"
#if TRUSTZONE_SECURE
    "   b     fault_InRam                      \n"
    "fault_NsFrame:                            \n"
    "   mrs   r0, MSP_NS                       \n"
    "   tst   lr, #8                           \n"
    "   beq   fault_NsCheck                    \n"
    "   mrs   r1, CONTROL_NS                   \n"
    "   tst   r1, #2                           \n"
    "   it    ne                               \n"
    "   mrsne r0, PSP_NS                       \n"
    "fault_NsCheck:                            \n"
    /* The normal world chooses its stack pointer, and a read of other
       memory could fault in the handler or show secure data. */
    "   ldr   r1, =%c3                         \n"
    "   ldr   r2, =%c4                         \n"
    "fault_InRam:                              \n"
#endif
    /* The frame at r0 is given up unless it starts between r1 and r2. */
    "   cmp   r0, r1                           \n"
    "   blo   fault_NoFrame                    \n"
    "   cmp   r0, r2                           \n"
    "   bls   fault_CheckStack                 \n"
    "fault_NoFrame:                            \n"
    "   movs  r0, #0                           \n"
    "fault_CheckStack:                         \n"
    "   ldr   r1, =__StackTop                  \n"
    "   ldr   r2, =__StackLimit + %c2          \n"
    "   mrs   r3, MSP                          \n"
    "   cmp   r3, r1                           \n"
    "   bhi   fault_MoveSP                     \n"
    "   cmp   r3, r2                           \n"
    "   bhs   fault_Continue                   \n"
    "fault_MoveSP:                             \n"
    "   cmp   r0, r3                           \n"
    "   bne   fault_SetSP                      \n"
    "   ldr   r2, =__data_start__              \n"
    "   cmp   r0, r2                           \n"
    "   blo   fault_NoMainFrame                \n"
    "   ldr   r2, =__StackTop - %c1            \n"
    "   cmp   r0, r2                           \n"
    "   bls   fault_SetSP                      \n"
    "fault_NoMainFrame:                        \n"
    "   movs  r0, #0                           \n"
    "fault_SetSP:                              \n"
    "   mov   SP, r1                           \n"
    "fault_Continue:                           \n"
    "   mov   r1, lr                           \n"
    "   b.w   %0                               \n"
    "   .ltorg                                 \n"
    : : "X" (fault_c_handler),
#if TRUSTZONE_SECURE
    "i" (10 * 4 + sizeof(HardFault_stack_t)),
    "i" (FAULT_STACK_MARGIN),
    "i" (NS_DATA_START),
    "i" (NS_DATA_LIMIT + 1u - sizeof(HardFault_stack_t))
#else
    "i" (sizeof(HardFault_stack_t)),
    "i" (FAULT_STACK_MARGIN)
#endif
    );
}
/*---------------------------------------------------------------------------*/
void HardFault_Handler(void) __attribute__((alias("fault_entry")));
void MemoryManagement_Handler(void) __attribute__((alias("fault_entry")));
void BusFault_Handler(void) __attribute__((alias("fault_entry")));
void UsageFault_Handler(void) __attribute__((alias("fault_entry")));
/*---------------------------------------------------------------------------*/
#else /* NRF_HARDFAULT_HANDLER_EXTENDED */
/*---------------------------------------------------------------------------*/
void HardFault_Handler(void)        { NVIC_SystemReset(); }
void MemoryManagement_Handler(void) { fault_print_and_reset("\nMM!\n"); }
void BusFault_Handler(void)         { fault_print_and_reset("\nBF!\n"); }
void UsageFault_Handler(void)       { fault_print_and_reset("\nUF!\n"); }
#endif /* NRF_HARDFAULT_HANDLER_EXTENDED */
/*---------------------------------------------------------------------------*/
#if !TRUSTZONE_SECURE
/* In a TrustZone secure build, tz-fault.c owns SecureFault_Handler. */
void SecureFault_Handler(void)      { fault_print_and_reset("\nSF!\n"); }
#endif
/*---------------------------------------------------------------------------*/
/**
 * @}
 * @}
 * @}
 */
