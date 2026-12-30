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

/* Requests, preemption and changes of address space under a storm of timer
   interrupts. The same module runs in both windows, so that its objects have
   the same offsets in each.

   Window 0 makes requests with known register contents while window 1 holds a
   thread of higher priority that every storm interrupt wakes. Then the two
   exchange messages through queues; every message suspends the receiver first,
   so the kernel copies it straight from one module's buffer to the other's.  */
#include "tests.h"

#ifdef TXM_MODULE

#define WORDS           16
#define STACK           4096

static ULONG            buffer[WORDS] __attribute__((aligned(64)));
static ULONG64          stack[STACK / 8];
static volatile ULONG   preemptions;
static TX_SEMAPHORE     *storm_semaphore, *go;
static TX_QUEUE         *there, *back;

static VOID waker(ULONG input)
{
    (VOID)input;
    for (;;)
        if (tx_semaphore_get(storm_semaphore, TX_WAIT_FOREVER) != TX_SUCCESS)
            report("storm-semaphore", 0);
        else
        {
            preemptions++;
            txm_module_application_request(REQUEST_BEAT, 0, 0, 0);
        }
}

static VOID fill(ULONG round, ULONG slot)
{
    ULONG i;

    for (i = 0; i < WORDS; i++)
        buffer[i] = round * 0x01000193u + i * 0x9e3779b9u + slot;
}

static UINT matches(ULONG round, ULONG slot)
{
    ULONG i;

    for (i = 0; i < WORDS; i++)
        if (buffer[i] != round * 0x01000193u + i * 0x9e3779b9u + slot)
            return 0;
    return 1;
}

/* Name the first register that changed.  */
static VOID registers(CHAR *name, UINT first)
{
    CHAR text[] = "register-0000";

    report(name, first == 0);
    if (first == 0)
        return;
    text[9] += first / 1000 % 10;
    text[10] += first / 100 % 10;
    text[11] += first / 10 % 10;
    text[12] += first % 10;
    report(text, 0);
}

VOID txm_module_start(ULONG input)
{
    struct test_info info;
    TX_THREAD *thread;
    ULONG64 a = 0x8000000100000003UL;
    ULONG round, bad = 0;
    UINT code, first = 0, first_stack = 0;

    (VOID)input;
    info_get(&info);
    if (object(TXM_SEMAPHORE_OBJECT, "storm", &storm_semaphore) || object(TXM_SEMAPHORE_OBJECT, "go", &go) ||
        object(TXM_QUEUE_OBJECT, "there", &there) || object(TXM_QUEUE_OBJECT, "back", &back))
        report("objects", 0);

    if (info.slot == 1)
    {
        if (txm_module_object_allocate((VOID **)&thread, sizeof(TX_THREAD)) ||
            tx_thread_create(thread, "waker", waker, 0, stack, sizeof stack, 2, 2, TX_NO_TIME_SLICE, TX_AUTO_START))
            report("waker", 0);
        tx_thread_priority_change(tx_thread_identify(), 5, &round);
        for (round = 0; round < CONTEXT_ROUNDS; round++)
        {
            if (tx_queue_receive(there, buffer, TX_WAIT_FOREVER) || !matches(round, 0))
                bad++;
            fill(round, 1);
            if (tx_queue_send(back, buffer, TX_WAIT_FOREVER))
                bad++;
        }
        report("queue-there", bad == 0);
        finish(0);
    }

    tx_thread_priority_change(tx_thread_identify(), 10, &round);
    tx_semaphore_get(go, TX_WAIT_FOREVER);
    for (round = 0; !info.stop; round++)
    {
        a = a * 6364136223846793005UL + 1442695040888963407UL;
        code = regs_request(TXM_APPLICATION_REQUEST_ID_BASE + REQUEST_ECHO, a, ~a, a ^ ECHO_KEY, 0);
        first = first ? first : code;
        code = regs_spin(1 + (a >> 57), 0);
        first = first ? first : code;
        /* Whatever user mode has in sp, neither a request nor an interrupt may
           use it.  */
        code = regs_request(TXM_APPLICATION_REQUEST_ID_BASE + REQUEST_ECHO, a, ~a, a ^ ECHO_KEY, info.resident);
        first_stack = first_stack ? first_stack : code;
        code = regs_spin(1 + (a >> 57), info.resident);
        first_stack = first_stack ? first_stack : code;
        if (!(round & 255))
            info_get(&info);
    }
    registers("registers", first);
    registers("registers-resident-sp", first_stack);

    for (round = 0, bad = 0; round < CONTEXT_ROUNDS; round++)
    {
        fill(round, 0);
        if (tx_queue_send(there, buffer, TX_WAIT_FOREVER) ||
            tx_queue_receive(back, buffer, TX_WAIT_FOREVER) || !matches(round, 1))
            bad++;
    }
    report("queue-back", bad == 0);
    finish(0);
}

#else

#include <string.h>

#define FILL            0x5ee5d00dcafef00dUL

static TX_SEMAPHORE     storm_semaphore, go;
static TX_QUEUE         there, back;
static ULONG            there_area[16], back_area[16];
static unsigned long    decoy[512];
static unsigned long    echoes, echo_errors;
static struct test_info info[2];

UINT context_echo(ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c)
{
    echoes++;
    if (b != ~a || c != (a ^ ECHO_KEY))
        echo_errors++;
    if (echoes >= CONTEXT_REQUESTS && test_beats >= CONTEXT_PREEMPTIONS)
    {
        info[0].stop = 1;
        test_info_set(0, &info[0]);
    }
    return b == ~a && c == (a ^ ECHO_KEY) ? TX_SUCCESS : TX_PTR_ERROR;
}

static const char *const fields[] = { "V", "R", "W", "X", "U", "G", "A", "D" };

static void emit(UINT root, ALIGN_TYPE va, ALIGN_TYPE pa, ALIGN_TYPE size, UINT level, ULONG64 entry)
{
    unsigned i;

    console_puts("PTE\t");
    console_dec(root);
    console_puts("\t0x");
    console_hex(va);
    console_puts("\t0x");
    console_hex(pa);
    console_puts("\t0x");
    console_hex(size);
    console_puts("\t");
    console_dec(level);
    console_puts("\t");
    for (i = 0; i < 8; i++)
        console_puts(entry >> i & 1 ? fields[i] : "-");
    console_puts("\t0x");
    console_hex(entry >> 59);
    console_puts("\n");
}

/* The unused end of every kernel stack still has the fill pattern.  */
static int kernel_stacks_intact(void)
{
    extern TX_THREAD *_tx_thread_created_ptr;
    extern ULONG _tx_thread_created_count;
    TX_THREAD *thread = _tx_thread_created_ptr;
    ULONG i, used, most = 0;
    int threads = 0;

    for (i = 0; i < _tx_thread_created_count; i++, thread = thread->tx_thread_created_next)
    {
        const UCHAR *bottom = thread->tx_thread_module_kernel_stack_start;

        if (!bottom)
            continue;
        threads++;
        for (used = 0; used < TXM_MODULE_KERNEL_STACK_SIZE && bottom[used] == (UCHAR)TX_STACK_FILL; used++)
            ;
        used = TXM_MODULE_KERNEL_STACK_SIZE - used;
        if (used > most)
            most = used;
    }
    console_puts("kernel stacks: threads=");
    console_dec((unsigned long)threads);
    console_puts(" most_used=");
    console_dec(most);
    console_puts("\n");
    return threads >= 5 && most < TXM_MODULE_KERNEL_STACK_SIZE - 256;
}

/* The page below and above each writable part of a module is not mapped.  */
static int guards_unmapped(TXM_MODULE_INSTANCE *m)
{
    const TXM_MODULE_PREAMBLE *p = m->txm_module_instance_preamble_ptr;
    ALIGN_TYPE start = (ALIGN_TYPE)m->txm_module_instance_code_start;
    ALIGN_TYPE edge[6] = {
        p->txm_module_preamble_data_offset - 1,
        (p->txm_module_preamble_data_offset + p->txm_module_preamble_data_size + 4095UL) & ~4095UL,
        p->txm_module_preamble_stack_offset - 1,
        p->txm_module_preamble_stack_offset + m->txm_module_instance_start_stop_stack_size,
        p->txm_module_preamble_callback_offset - 1,
        p->txm_module_preamble_callback_offset + m->txm_module_instance_callback_stack_size,
    };
    UINT i;

    for (i = 0; i < 6; i++)
        if (!TXM_MODULE_MANAGER_CHECK_OUTSIDE_DATA(m, start + edge[i], 1) ||
            !TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_WRITE(m, start + edge[i] + (i & 1 ? -1 : 1), 1))
            return 0;
    return 1;
}

/* An interrupt in S-mode gives back the registers that the trap entry works
   with. regs_spin() sees this for user mode only.  */
static int resident_registers_kept(void)
{
    unsigned long until = storm.total + 1000, bad = 0;

    while (storm.total < until)
    {
        unsigned long loops = 1000, wrong;

        __asm__ volatile(
            "   li   ra, 0x5a5a0001\n"
            "   li   t0, 0x5a5a0005\n"
            "   li   t1, 0x5a5a0006\n"
            "   li   t2, 0x5a5a0007\n"
            "1: addi %0, %0, -1\n"
            "   bnez %0, 1b\n"
            "   li   %1, 0x5a5a0001\n"
            "   xor  ra, ra, %1\n"
            "   addi %1, %1, 4\n"
            "   xor  t0, t0, %1\n"
            "   addi %1, %1, 1\n"
            "   xor  t1, t1, %1\n"
            "   addi %1, %1, 1\n"
            "   xor  t2, t2, %1\n"
            "   or   %1, ra, t0\n"
            "   or   %1, %1, t1\n"
            "   or   %1, %1, t2\n"
            : "+r"(loops), "=&r"(wrong) : : "ra", "t0", "t1", "t2");
        bad |= wrong;
    }
    return !bad;
}

void context_run(void)
{
    TXM_MODULE_INSTANCE *a, *b;
    unsigned i;
    int ok;

    must("storm", tx_semaphore_create(&storm_semaphore, "storm", 0));
    must("go", tx_semaphore_create(&go, "go", 0));
    must("there", tx_queue_create(&there, "there", TX_16_ULONG, there_area, sizeof there_area));
    must("back", tx_queue_create(&back, "back", TX_16_ULONG, back_area, sizeof back_area));
    for (i = 0; i < 512; i++)
        decoy[i] = FILL;
    info[1].slot = 1;
    info[0].resident = info[1].resident = (unsigned long)&decoy[256];
    test_info_set(0, &info[0]);
    test_info_set(1, &info[1]);

    a = module_load(module_find("txm-context.0"));
    b = module_load(module_find("txm-context.1"));
    _txm_module_manager_mm_dump(emit);
    check("guard-pages", guards_unmapped(a) && guards_unmapped(b));
    module_start(b);
    module_start(a);
    storm_start(&storm_semaphore);
    tx_semaphore_put(&go);
    ok = module_wait(900) == 0;
    ok = module_wait(900) == 0 && ok;
    check("registers-resident", resident_registers_kept());
    storm_stop();
    check("modules-finished", ok);

    console_puts("requests=");
    console_dec(echoes);
    console_puts(" preemptions=");
    console_dec(test_beats);
    console_puts(" storm: total=");
    console_dec(storm.total);
    console_puts(" user=");
    console_dec(storm.user);
    console_puts(" request=");
    console_dec(storm.request);
    console_puts(" scheduler=");
    console_dec(storm.scheduler);
    console_puts("\n");
    check("parameters-64-bit", echo_errors == 0);
    check("counts", echoes >= CONTEXT_REQUESTS && test_beats >= CONTEXT_PREEMPTIONS);
    check("interrupts-everywhere", storm.user > 1000 && storm.request > 1000 && storm.scheduler > 100);
    for (i = 0; i < 512 && decoy[i] == FILL; i++)
        ;
    check("resident-stack-untouched", i == 512);
    check("kernel-stacks", kernel_stacks_intact());
    module_remove(a);
    module_remove(b);
}

#endif
