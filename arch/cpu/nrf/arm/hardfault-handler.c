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

#include "cmsis_compiler.h"
#include "nrf.h"
/* The normal world's RAM, for the extended handlers. */
#if TRUSTZONE_SECURE && NRF_HARDFAULT_HANDLER_EXTENDED
#include "region_defs.h"
#endif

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
 * Crash info saved to .noinit RAM — survives NVIC_SystemReset().
 * The startup code does not zero .noinit, so the magic value persists.
 * At boot, the platform (platform.c) checks this and prints the crash dump.
 */
#define CRASH_MAGIC 0xDEADF007UL
#define HF_CANARY_VALUE 0xFA17FA17UL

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
/*---------------------------------------------------------------------------*/
/* Fault reports use dbg_putchar: it works on every nRF board, and
   nothing else may be assumed to work here. */
extern int dbg_putchar(int c);

static void
fault_put_str(const char *s)
{
  while(*s) {
    dbg_putchar(*s++);
  }
}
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
/* Canary to detect if HardFault_c_handler ever runs */
__attribute__((section(".noinit"))) volatile uint32_t hf_canary;
/*---------------------------------------------------------------------------*/
/**
 * @brief Check and print any saved crash info from a previous fault.
 *        Call this early in boot (after UART is initialized).
 */
void
hardfault_print_saved_crash(void)
{
  /* Stay quiet on normal boots: .noinit contains arbitrary stale RAM. */
  if(hf_canary != HF_CANARY_VALUE && crash_info.magic != CRASH_MAGIC) {
    return;
  }

  /* A BusFault does not set the canary. */
  if(hf_canary == HF_CANARY_VALUE) {
    fault_put_field("C=", hf_canary);
    dbg_putchar(' ');
  }
  fault_put_field("M=", crash_info.magic);
  dbg_putchar('\n');
  if(hf_canary == HF_CANARY_VALUE) {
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

  (void)exc_return;
#if TRUSTZONE_SECURE
  if(!(exc_return & EXC_RETURN_S)) {
    /* The MemManage and UsageFault status is banked: a normal-world
       fault sets the normal world's, which goes with its MMFAR. */
    cfsr = (cfsr & SCB_CFSR_BUSFAULTSR_Msk) |
      (SCB_NS->CFSR & (SCB_CFSR_MEMFAULTSR_Msk | SCB_CFSR_USGFAULTSR_Msk));
    mmfar = SCB_NS->MMFAR;
  } else if(p_stack_address != NULL && !(exc_return & EXC_RETURN_DCRS)) {
    /* A secure frame lies above an additional state context, the
       integrity signature and r4-r11, when DCRS is clear. */
    p_stack_address += 10;
  }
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
/* Save the fault, then print it: the console may not work at the fault. */
static void
fault_report(const char *tag, uint32_t *p_stack_address, uint32_t exc_return)
{
  fault_save(p_stack_address, exc_return);

  fault_put_field(tag, crash_info.pc);
  fault_put_field(" LR=", crash_info.lr);
  fault_put_field(" CF=", crash_info.cfsr);
  fault_put_field(" HF=", crash_info.hfsr);
}
/*---------------------------------------------------------------------------*/
/**
 * @brief Hard fault final handling
 *
 */
__WEAK void
HardFault_process()
{
  NVIC_SystemReset();
}
/*---------------------------------------------------------------------------*/
/**
 * @brief Hard fault c handler — saves crash info to .noinit RAM and resets.
 *
 * @param p_stack_address Pointer to hard fault stack
 * @param exc_return The EXC_RETURN value of the fault
 */
void
HardFault_c_handler(uint32_t *p_stack_address, uint32_t exc_return)
{
  /* Write canary FIRST */
  hf_canary = HF_CANARY_VALUE;

  fault_report("\nHF! PC=", p_stack_address, exc_return);
  dbg_putchar('\n');

  HardFault_process();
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
 * main stack outside its area is reset to the top, and a frame on it is
 * given up (r0 = 0).
 */
#define FAULT_STACK_CHECK(name)                      \
    "   ldr   r1, =__StackTop                  \n" \
    "   ldr   r2, =__StackLimit                \n" \
    "   mrs   r3, MSP                          \n" \
    "   cmp   r3, r1                           \n" \
    "   bhi   " name "_MoveSP                  \n" \
    "   cmp   r3, r2                           \n" \
    "   bhi   " name "_Handler_Continue        \n" \
    name "_MoveSP:                             \n" \
    "   cmp   r0, r3                           \n" \
    "   it    eq                               \n" \
    "   moveq r0, #0                           \n" \
    "   mov   SP, r1                           \n"
/* The frame at r0 is given up unless it starts between r1 and r2. */
#define FAULT_FRAME_CHECK(name)                      \
    name "_InRam:                              \n" \
    "   cmp   r0, r1                           \n" \
    "   blo   " name "_NoFrame                 \n" \
    "   cmp   r0, r2                           \n" \
    "   bls   " name "_CheckStack              \n" \
    name "_NoFrame:                            \n" \
    "   movs  r0, #0                           \n" \
    name "_CheckStack:                         \n" \
    FAULT_STACK_CHECK(name)
/* MSP or PSP by bit 2; the bounds of a frame on PSP in r1 and r2. */
#define FAULT_PSP_BOUNDS(name, room)                 \
    "   tst   lr, #4                           \n" \
    "   ite   eq                               \n" \
    "   mrseq r0, MSP                          \n" \
    "   mrsne r0, PSP                          \n" \
    "   beq   " name "_CheckStack              \n" \
    "   ldr   r1, =__data_start__              \n" \
    "   ldr   r2, =__StackLimit - " room "     \n"
#if TRUSTZONE_SECURE
/* Operands: the C handler, the lowest and highest start of a frame in
   the normal world's RAM, and the room a secure frame takes with an
   additional state context. */
#define FAULT_ENTRY_OPERANDS(handler)                       \
  "X" (handler), "i" (NS_DATA_START),                       \
  "i" (NS_DATA_LIMIT + 1u - sizeof(HardFault_stack_t)),     \
  "i" (10 * 4 + sizeof(HardFault_stack_t))
#define FAULT_FRAME_SELECT(name)                     \
    "   tst   lr, #0x40                        \n" \
    "   beq   " name "_NsFrame                 \n" \
    FAULT_PSP_BOUNDS(name, "%c3")                    \
    "   b     " name "_InRam                   \n" \
    name "_NsFrame:                            \n" \
    "   mrs   r0, MSP_NS                       \n" \
    "   tst   lr, #8                           \n" \
    "   beq   " name "_NsCheck                 \n" \
    "   mrs   r1, CONTROL_NS                   \n" \
    "   tst   r1, #2                           \n" \
    "   it    ne                               \n" \
    "   mrsne r0, PSP_NS                       \n" \
    name "_NsCheck:                            \n" \
    /* The normal world chooses its stack pointer, and a read of other \
       memory could fault in the handler or show secure data. */      \
    "   ldr   r1, =%c1                         \n" \
    "   ldr   r2, =%c2                         \n" \
    FAULT_FRAME_CHECK(name)
#else
/* Operands: the C handler, and the room a frame takes. */
#define FAULT_ENTRY_OPERANDS(handler)                       \
  "X" (handler), "i" (sizeof(HardFault_stack_t))
#define FAULT_FRAME_SELECT(name)                     \
    FAULT_PSP_BOUNDS(name, "%c1")                    \
    FAULT_FRAME_CHECK(name)
#endif
/* The entry code of a fault handler: it calls the C handler with the
   frame and EXC_RETURN. */
#define FAULT_ENTRY(name)                            \
    "   .syntax unified                        \n" \
    FAULT_FRAME_SELECT(name)                         \
    name "_Handler_Continue:                   \n" \
    "   mov   r1, lr                           \n" \
    "   ldr   r3, =%0                          \n" \
    "   bx    r3                               \n" \
    "   .ltorg                                 \n"
/*---------------------------------------------------------------------------*/
/**
 * @brief Hardfault handler
 * 
 */
void HardFault_Handler(void) __attribute__((naked));
/*---------------------------------------------------------------------------*/
/**
 * @brief Hardfault handler
 * 
 */
void
HardFault_Handler(void)
{
  __ASM volatile (
    FAULT_ENTRY("HardFault")
    : : FAULT_ENTRY_OPERANDS(HardFault_c_handler)
    );
}
/*---------------------------------------------------------------------------*/
#else /* NRF_HARDFAULT_HANDLER_EXTENDED */
/*---------------------------------------------------------------------------*/
/**
 * @brief Hardfault handler
 * 
 */
void HardFault_Handler(void);
/*---------------------------------------------------------------------------*/
/**
 * @brief Hardfault handler
 * 
 */
void
HardFault_Handler(void)
{
  NVIC_SystemReset();
}
#endif /* NRF_HARDFAULT_HANDLER_EXTENDED */
/*---------------------------------------------------------------------------*/
/*
 * Override default fault handlers that loop forever (b .) in the startup
 * assembly.  Without these overrides, a BusFault/UsageFault/MemManage/
 * SecureFault silently freezes the CPU.
 *
 * On Cortex-M33 these faults escalate to HardFault by default (unless
 * individually enabled in SCB->SHCSR).  However, if any code enables them
 * (or if TrustZone routing sends SecureFault directly), these handlers
 * ensure the system resets with a diagnostic message instead of hanging.
 */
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
static void
fault_print_and_reset(char f1, char f2)
{
  extern int dbg_putchar(int c);
  dbg_putchar('\n');
  dbg_putchar(f1);
  dbg_putchar(f2);
  dbg_putchar('!');
  dbg_putchar('\n');
  fault_reset();
}
/*---------------------------------------------------------------------------*/
#if NRF_HARDFAULT_HANDLER_EXTENDED
static void
BusFault_c_handler(uint32_t *p_stack_address, uint32_t exc_return)
{
  fault_report("\nBF! PC=", p_stack_address, exc_return);
  if(crash_info.cfsr & SCB_CFSR_BFARVALID_Msk) {
    fault_put_field(" BFAR=", crash_info.bfar);
  }
  if(crash_info.cfsr & SCB_CFSR_MMARVALID_Msk) {
    fault_put_field(" MMFAR=", crash_info.mmfar);
  }
  dbg_putchar('\n');

  fault_reset();
}
/*---------------------------------------------------------------------------*/
void BusFault_Handler(void) __attribute__((naked));
void
BusFault_Handler(void)
{
  __ASM volatile (
    FAULT_ENTRY("BusFault")
    : : FAULT_ENTRY_OPERANDS(BusFault_c_handler)
    );
}
#else /* NRF_HARDFAULT_HANDLER_EXTENDED */
void BusFault_Handler(void)       { fault_print_and_reset('B', 'F'); }
#endif /* NRF_HARDFAULT_HANDLER_EXTENDED */
/*---------------------------------------------------------------------------*/
void UsageFault_Handler(void)     { fault_print_and_reset('U', 'F'); }
void MemoryManagement_Handler(void) { fault_print_and_reset('M', 'M'); }
#ifndef TRUSTZONE_SECURE
/* In a TrustZone secure build, tz-fault.c owns SecureFault_Handler. */
void SecureFault_Handler(void)    { fault_print_and_reset('S', 'F'); }
#endif
/*---------------------------------------------------------------------------*/
/**
 * @}
 * @}
 * @}
 */
