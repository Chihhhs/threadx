/***************************************************************************
 * Copyright (c) 2026-present Eclipse ThreadX contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * SPDX-License-Identifier: MIT
 **************************************************************************/

// Portions of this file were generated with AI assistance.

/* Trap frame and TX_THREAD offsets that the assembly files share. The C side
   checks every one of them in txm_module_manager_thread_stack_build.c.

   Slots 0 to 63 are those of ports/risc-v64/gnu; the rest is only used by a
   frame that comes from user mode.  */
#ifndef TXM_TRAP_FRAME_H
#define TXM_TRAP_FRAME_H

#define TXM_FRAME_TYPE          (0*8)
#define TXM_FRAME_S0            (12*8)
#define TXM_FRAME_T1            (18*8)
#define TXM_FRAME_T0            (19*8)
#define TXM_FRAME_A1            (26*8)
#define TXM_FRAME_A0            (27*8)
#define TXM_FRAME_RA            (28*8)
#define TXM_FRAME_SSTATUS       (29*8)
#define TXM_FRAME_SEPC          (30*8)
#define TXM_FRAME_FCSR          (63*8)
#define TXM_FRAME_USER_SP       (64*8)
#define TXM_FRAME_GP            (65*8)
#define TXM_FRAME_TP            (66*8)
#define TXM_FRAME_SIZE          (68*8)

/* TX_THREAD */
#define TXM_THREAD_RUN_COUNT    4
#define TXM_THREAD_STACK_PTR    8
#define TXM_THREAD_TIME_SLICE   36
#define TXM_THREAD_EXTENSION_OFFSET 248      /* TX_THREAD_EXTENSION_2 */
#define TXM_THREAD_SATP         TXM_THREAD_EXTENSION_OFFSET
#define TXM_THREAD_USER_PC      (TXM_THREAD_EXTENSION_OFFSET + 8)
#define TXM_THREAD_USER_SP      (TXM_THREAD_EXTENSION_OFFSET + 16)
#define TXM_THREAD_USER_SSTATUS (TXM_THREAD_EXTENSION_OFFSET + 24)

#define TXM_SSTATUS_SIE         0x2
#define TXM_SSTATUS_SPIE        0x20
#define TXM_SSTATUS_SPP         0x100
#define TXM_SSTATUS_FS_INITIAL  0x2000
#define TXM_SSTATUS_SUM         0x40000

/* a7 of the ecall that enters the module manager.  */
#define TXM_ECALL_ENTER         0x54584D

#endif
