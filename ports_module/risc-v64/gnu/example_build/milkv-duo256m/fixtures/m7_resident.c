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

/* Metric M7 on TXM, the resident's half: the timer interrupts that a thread of a
   U-mode module at the highest priority takes in 60 s, and the cycles of each. The
   records are those of the plain m7_spin.c: t1 - t0 the cycles from the trap entry
   to just before the context restore, t2 - t0 0, t3 - t0 the time tick since the
   start. The handler below and the records are resident memory, which every page
   table maps, so the interrupt needs nothing from the module.

   What the module manager adds to a trap from user mode, by the stamp at from_user
   in txm_module_manager_trap.S and the one below:
     before the interval   the swap of sp and sscratch, which puts the trap on the
                           thread's kernel stack, and its branch. Like TX it then
                           makes the frame and saves a register or two first.
     inside                two looks at scause, for a request; gp, tp and the
                           user's sp into the frame; sscratch back to 0. About a
                           dozen instructions; the change to the system stack
                           after them is that of TX.
     after the interval    gp, tp, sscratch and the user's sp back, in the restore,
                           which TX leaves out as well
   There is no satp work anywhere in it: a trap stays on the page table that it
   finds, and only the scheduler writes satp, when the next thread has another one.
   With one spinner no interrupt gets to the scheduler. The kernel's pages are
   global in every table, so the module does not cost them their TLB entries, but
   on TX there is no translation at all. The timer's SBI call is inside on both.

   The run fails when the records are full, when the module ends early, and when it
   does not end: the spinner leaves no other thread time to notice, so the timer
   interrupt does it, after the stamp.

   Arguments: --ticks=<length>, and to show that a bad run fails: --room=<n>
   records, --hang never ends, --short=<ticks> spins that much less.  */
#include "operation.h"
#include "record.h"
#include "resident.h"

#define MAX_RECORDS             200000u
#define GRACE                   (5 * TIMEBASE_HZ)

static uint64_t length;
static volatile uint64_t start, limit;
static unsigned long room;
static volatile unsigned count;
static int ended;

/* Before and after the spin: the module has to get on.  */
static void idle(unsigned long cause)
{
    (void)cause;
    if (rdtime() > limit)
        fail("module-hangs", count);
}

/* The plain fixture's, up to the stamp; the checks come after it.  */
static void done(unsigned long cause)
{
    unsigned n = count;

    if (cause != (1UL << 63 | 5) || n == MAX_RECORDS)
        return;
    records[n].seq = n;
    records[n].d2 = 0;
    records[n].d3 = rec_span(rdtime() - start);
    records[n].d1 = rec_span(rdcycle() - trap_entry_cycle);
    TM_OPERATION_END(TM_OPERATION_HANDLER);
    TM_OPERATION_BEGAN(TM_OPERATION_HANDLER, trap_entry_cycle);
    TM_OPERATION_ARM(TM_OPERATION_HANDLER);
    count = n + 1;
    if (n + 1 == room)
        fail("records", n + 1);
    idle(cause);
}

UINT fixture_request(ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c)
{
    TXM_MODULE_INSTANCE *module = tx_thread_identify()->tx_thread_module_instance_ptr;

    (void)b;
    (void)c;
    switch (request)
    {
    case REQUEST_M7_SETUP:
        if (!TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_WRITE(module, a, sizeof(struct m7_setup)))
            return TXM_MODULE_INVALID_MEMORY;
        *(struct m7_setup *)a = (struct m7_setup){ length - board_arg_value("--short", 0), board_arg("--hang") };
        return TX_SUCCESS;
    case REQUEST_M7_START:
        if (start || a == 0 || a > rdtime())
            return TX_NOT_AVAILABLE;
        start = a;
        limit = start + length + GRACE;
        TM_OPERATION_ARM(TM_OPERATION_HANDLER);
        trap_done = done;
        return TX_SUCCESS;
    case REQUEST_M7_END:
        if (!start || ended || rdtime() - start < length)
            return TX_NOT_AVAILABLE;
        limit = rdtime() + GRACE;
        trap_done = idle;
        ended = 1;
        return TX_SUCCESS;
    }
    return TX_NOT_AVAILABLE;
}

void fixture_run(void)
{
    const struct module_image *image = module_find(board_mode);

    length = board_arg_value("--ticks", 60 * TIMEBASE_HZ);
    room = board_arg_value("--room", MAX_RECORDS);
    if (room > MAX_RECORDS)
        fail("room", room);
    rec_init((void *)RECORDS_START, MAX_RECORDS);
    limit = rdtime() + GRACE;
    trap_done = idle;
    if (module_run(image, 0) || !ended)
        fail("module-ended", count);
    trap_done = NULL;
    if (TM_OPERATION_FINISH())
        board_finish(1);
    console_puts("m7-spin: ticks=");
    console_dec(length);
    console_puts(" interrupts=");
    console_dec(count);
    console_puts(" stamped=1 records=");
    console_dec(count);
    console_puts("\n");
    rec_print("M7", "-", "cycle", count, 0);
}
