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
/**
 * @brief Check and print any saved crash info from a previous fault.
 *        Call this early in boot (after UART is initialized).
 */
void
hardfault_print_saved_crash(void)
{
  extern int dbg_putchar(int c);
  static const char hx[] = "0123456789abcdef";
  extern volatile uint32_t hf_canary;

  /* Stay quiet on normal boots: .noinit contains arbitrary stale RAM. */
  if(hf_canary == HF_CANARY_VALUE) {
    dbg_putchar('C');
    dbg_putchar('=');
    { uint32_t c = hf_canary;
      for(int s = 28; s >= 0; s -= 4) dbg_putchar(hx[(c >> s) & 0xf]);
    }
    dbg_putchar(' ');
    dbg_putchar('M');
    dbg_putchar('=');
    { uint32_t m = crash_info.magic;
      for(int s = 28; s >= 0; s -= 4) dbg_putchar(hx[(m >> s) & 0xf]);
    }
    dbg_putchar('\n');
    dbg_putchar('!'); dbg_putchar('H'); dbg_putchar('F'); dbg_putchar('\n');
    hf_canary = 0; /* Clear canary */
  } else if(crash_info.magic != CRASH_MAGIC) {
    return;
  } else {
    dbg_putchar('C');
    dbg_putchar('=');
    { uint32_t c = hf_canary;
      for(int s = 28; s >= 0; s -= 4) dbg_putchar(hx[(c >> s) & 0xf]);
    }
    dbg_putchar(' ');
    dbg_putchar('M');
    dbg_putchar('=');
    { uint32_t m = crash_info.magic;
      for(int s = 28; s >= 0; s -= 4) dbg_putchar(hx[(m >> s) & 0xf]);
    }
    dbg_putchar('\n');
  }

  /* Clear magic so we don't print again on next boot */
  crash_info.magic = 0;

  static const char hex[] = "0123456789abcdef";

  /* Helper: print a 32-bit hex value using dbg_putchar */
#define FAULT_PUTHEX(val) do { \
    uint32_t _v = (val); \
    for(int _s = 28; _s >= 0; _s -= 4) \
      dbg_putchar(hex[(_v >> _s) & 0xf]); \
  } while(0)
#define FAULT_PUTS(s) do { \
    const char *_p = (s); \
    while(*_p) dbg_putchar(*_p++); \
  } while(0)

  FAULT_PUTS("\n*** PREVIOUS CRASH ***\n");
  FAULT_PUTS("PC=");   FAULT_PUTHEX(crash_info.pc);
  FAULT_PUTS(" LR=");  FAULT_PUTHEX(crash_info.lr);
  FAULT_PUTS(" PSR="); FAULT_PUTHEX(crash_info.psr);
  dbg_putchar('\n');
  FAULT_PUTS("R0=");   FAULT_PUTHEX(crash_info.r0);
  FAULT_PUTS(" R1=");  FAULT_PUTHEX(crash_info.r1);
  FAULT_PUTS(" R2=");  FAULT_PUTHEX(crash_info.r2);
  FAULT_PUTS(" R3=");  FAULT_PUTHEX(crash_info.r3);
  dbg_putchar('\n');
  FAULT_PUTS("R12=");  FAULT_PUTHEX(crash_info.r12);
  FAULT_PUTS(" CFSR="); FAULT_PUTHEX(crash_info.cfsr);
  FAULT_PUTS(" HFSR="); FAULT_PUTHEX(crash_info.hfsr);
  dbg_putchar('\n');

  if(crash_info.cfsr & (1 << 7)) {
    FAULT_PUTS("MMFAR="); FAULT_PUTHEX(crash_info.mmfar); dbg_putchar('\n');
  }
  if(crash_info.cfsr & (1 << 15)) {
    FAULT_PUTS("BFAR="); FAULT_PUTHEX(crash_info.bfar); dbg_putchar('\n');
  }
  FAULT_PUTS("*** END CRASH ***\n");

#undef FAULT_PUTHEX
#undef FAULT_PUTS
}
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
static void
fault_put_field(const char *label, uint32_t v)
{
  static const char hex[] = "0123456789abcdef";

  fault_put_str(label);
  for(int s = 28; s >= 0; s -= 4) {
    dbg_putchar(hex[(v >> s) & 0xf]);
  }
}
/*---------------------------------------------------------------------------*/
/* The exception frame of the faulting context. */
static HardFault_stack_t *
fault_frame(uint32_t *p_stack_address, uint32_t exc_return)
{
  (void)exc_return;
#if TRUSTZONE_SECURE
  /* A secure frame (EXC_RETURN.S) lies above an additional state
     context, the integrity signature and r4-r11, when DCRS is clear. */
  if(p_stack_address != NULL && (exc_return & EXC_RETURN_S) &&
     !(exc_return & EXC_RETURN_DCRS)) {
    p_stack_address += 10;
  }
#endif
  return (HardFault_stack_t *)p_stack_address;
}
/*---------------------------------------------------------------------------*/
static uint32_t
fault_cfsr(uint32_t exc_return)
{
  uint32_t cfsr = SCB->CFSR;

  (void)exc_return;
#if TRUSTZONE_SECURE
  if(!(exc_return & EXC_RETURN_S)) {
    /* The MemManage and UsageFault status is banked: a normal-world
       fault sets the normal world's, which goes with its MMFAR. */
    cfsr = (cfsr & SCB_CFSR_BUSFAULTSR_Msk) |
      (SCB_NS->CFSR & (SCB_CFSR_MEMFAULTSR_Msk | SCB_CFSR_USGFAULTSR_Msk));
  }
#endif
  return cfsr;
}
/*---------------------------------------------------------------------------*/
static uint32_t
fault_mmfar(uint32_t exc_return)
{
  (void)exc_return;
#if TRUSTZONE_SECURE
  if(!(exc_return & EXC_RETURN_S)) {
    return SCB_NS->MMFAR;
  }
#endif
  return SCB->MMFAR;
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
/* Canary to detect if HardFault_c_handler ever runs */
__attribute__((section(".noinit"))) volatile uint32_t hf_canary;

void
HardFault_c_handler(uint32_t *p_stack_address, uint32_t exc_return)
{
  /* Write canary FIRST */
  hf_canary = HF_CANARY_VALUE;

  fault_put_str("\nHF! ");

  HardFault_stack_t *p_stack = fault_frame(p_stack_address, exc_return);

  crash_info.cfsr = fault_cfsr(exc_return);
  crash_info.hfsr = SCB->HFSR;
  crash_info.mmfar = fault_mmfar(exc_return);
  crash_info.bfar = SCB->BFAR;

  if(p_stack != NULL) {
    crash_info.pc  = p_stack->pc;
    crash_info.lr  = p_stack->lr;
    crash_info.psr = p_stack->psr;
    crash_info.r0  = p_stack->r0;
    crash_info.r1  = p_stack->r1;
    crash_info.r2  = p_stack->r2;
    crash_info.r3  = p_stack->r3;
    crash_info.r12 = p_stack->r12;
  } else {
    /* No frame to read: do not report the previous crash's registers. */
    crash_info.pc = crash_info.lr = crash_info.psr = 0;
    crash_info.r0 = crash_info.r1 = crash_info.r2 = crash_info.r3 = 0;
    crash_info.r12 = 0;
  }

  /* Write magic last — signals that crash_info is valid */
  crash_info.magic = CRASH_MAGIC;

  fault_put_field("PC=", crash_info.pc);
  fault_put_field(" LR=", crash_info.lr);
  fault_put_field(" CF=", crash_info.cfsr);
  fault_put_field(" HF=", crash_info.hfsr);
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
 * CONTROL_NS.SPSEL is set, MSP_NS otherwise. A main stack outside its
 * area is reset to the top, and a frame on it is given up (r0 = 0).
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
#if TRUSTZONE_SECURE
/* The lowest and highest start of a frame in the normal world's RAM. */
__attribute__((used)) const uint32_t fault_ns_frame_first = NS_DATA_START;
__attribute__((used)) const uint32_t fault_ns_frame_last =
  NS_DATA_LIMIT + 1u - sizeof(HardFault_stack_t);
#define FAULT_FRAME_SELECT(name)                     \
    "   tst   lr, #0x40                        \n" \
    "   beq   " name "_NsFrame                 \n" \
    "   tst   lr, #4                           \n" \
    "   ite   eq                               \n" \
    "   mrseq r0, MSP                          \n" \
    "   mrsne r0, PSP                          \n" \
    "   b     " name "_CheckStack              \n" \
    name "_NsFrame:                            \n" \
    "   mrs   r0, MSP_NS                       \n" \
    "   tst   lr, #8                           \n" \
    "   beq   " name "_NsCheck                 \n" \
    "   mrs   r1, CONTROL_NS                   \n" \
    "   tst   r1, #2                           \n" \
    "   it    ne                               \n" \
    "   mrsne r0, PSP_NS                       \n" \
    name "_NsCheck:                            \n" \
    /* A normal-world frame is read only if all of it lies in the   \
       normal world's RAM: the normal world chooses its stack pointer, \
       and a read of other memory could fault in the handler or show \
       secure data. */                                                 \
    "   ldr   r1, =fault_ns_frame_first        \n" \
    "   ldr   r1, [r1]                         \n" \
    "   cmp   r0, r1                           \n" \
    "   blo   " name "_NoFrame                 \n" \
    "   ldr   r1, =fault_ns_frame_last         \n" \
    "   ldr   r1, [r1]                         \n" \
    "   cmp   r0, r1                           \n" \
    "   bls   " name "_CheckStack              \n" \
    name "_NoFrame:                            \n" \
    "   movs  r0, #0                           \n" \
    name "_CheckStack:                         \n" \
    FAULT_STACK_CHECK(name)
#else
#define FAULT_FRAME_SELECT(name)                     \
    "   tst   lr, #4                           \n" \
    "   ite   eq                               \n" \
    "   mrseq r0, MSP                          \n" \
    "   mrsne r0, PSP                          \n" \
    FAULT_STACK_CHECK(name)
#endif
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
    "   .syntax unified                        \n"
    FAULT_FRAME_SELECT("HardFault")
    "HardFault_Handler_Continue:               \n"
    "   mov r1, lr                             \n"
    "   ldr r3, =%0                            \n"
    "   bx r3                                  \n"

    "   .ltorg                                 \n"
    : : "X" (HardFault_c_handler)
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
fault_print_and_reset(char f1, char f2)
{
  extern int dbg_putchar(int c);
  dbg_putchar('\n');
  dbg_putchar(f1);
  dbg_putchar(f2);
  dbg_putchar('!');
  dbg_putchar('\n');
  /* Brief delay for the debug output to flush */
  for(volatile int i = 0; i < 50000; i++) {
  }
  NVIC_SystemReset();
}
/*---------------------------------------------------------------------------*/
#if NRF_HARDFAULT_HANDLER_EXTENDED
static void
BusFault_c_handler(uint32_t *p_stack_address, uint32_t exc_return)
{
  HardFault_stack_t *p_stack = fault_frame(p_stack_address, exc_return);
  uint32_t cfsr = fault_cfsr(exc_return);

  fault_put_field("\nBF! PC=", p_stack != NULL ? p_stack->pc : 0);
  fault_put_field(" LR=", p_stack != NULL ? p_stack->lr : 0);
  fault_put_field(" CF=", cfsr);
  fault_put_field(" HF=", SCB->HFSR);
  if(cfsr & SCB_CFSR_BFARVALID_Msk) {
    fault_put_field(" BFAR=", SCB->BFAR);
  }
  if(cfsr & SCB_CFSR_MMARVALID_Msk) {
    fault_put_field(" MMFAR=", fault_mmfar(exc_return));
  }
  dbg_putchar('\n');

  for(volatile int i = 0; i < 50000; i++) {
  }
  NVIC_SystemReset();
}
/*---------------------------------------------------------------------------*/
void BusFault_Handler(void) __attribute__((naked));
void
BusFault_Handler(void)
{
  __ASM volatile (
    "   .syntax unified                        \n"
    FAULT_FRAME_SELECT("BusFault")
    "BusFault_Handler_Continue:                \n"
    "   mov   r1, lr                           \n"
    "   ldr   r3, =%0                          \n"
    "   bx    r3                               \n"
    "   .ltorg                                 \n"
    : : "X" (BusFault_c_handler)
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
