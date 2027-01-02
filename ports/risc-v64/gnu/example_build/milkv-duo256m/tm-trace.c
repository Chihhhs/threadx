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

/* The kernel stream of a traced build, Thread-Metric or a metric fixture: thread switches, traps,
   the services that the tests call, and SBI calls. The record format and what
   each row of the decomposition covers are in RTMux's docs/wcet/trace-format.md.

   The open frames of the running context are kept at all times, packed as the
   format says. A switch puts them into the thread that leaves and takes those of
   the thread that comes, so a service that was left half way is still open when
   its thread runs again. Records are made only while the gate is open, that is
   during a sampled operation, and each has the frames before the event.

   With TM_TRACE_MODULES this is a part of the module manager's resident. A
   request of a module is a trap frame then, with the dispatcher in it, and the
   argument checks and the service in that.

   One hart. Interrupts are off wherever a record is made.  */
#include "board.h"
#include "tx_api.h"
#include "tx_thread.h"
#include "tx_timer.h"
#include "tm-operation.h"
#ifdef TM_TRACE_MODULES
#include "txm_module.h"
#endif

/* 1 MiB: 32 records a round in the preemptive test, 1,024 rounds. 3 MiB for the
   modules, whose eight calls in it have eight to ten records each.  */
#ifndef TM_TRACE_RECORDS
#ifdef TM_TRACE_MODULES
#define TM_TRACE_RECORDS        131072
#else
#define TM_TRACE_RECORDS        43690
#endif
#endif

enum { SBI_OTHER, SBI_TIMER, SBI_CONSOLE, SBI_RESET };
enum { RESUME = 1, SUSPEND, RELINQUISH, SLEEP, QUEUE_SEND, QUEUE_RECEIVE, SEMAPHORE_GET, SEMAPHORE_PUT,
       BLOCK_ALLOCATE, BLOCK_RELEASE, DISPATCH };
enum { CHECK_OBJECT = 1, CHECK_BUFFER };

static struct tm_trace_record records[TM_TRACE_RECORDS];
static unsigned long used;              /* also counts those that did not fit */
static struct tm_trace_record nowhere;
static const volatile uint32_t closed;
static const volatile uint32_t *gate = &closed;

static unsigned long frames;            /* of the running thread, or of the scheduler */
static unsigned long unbalanced;

/* Where the assembly code that resumes a thread stores the time at which it is
   done, all but the integer registers: the last record, if that is a trap exit
   or a switch. tx_thread_schedule.S and tx_thread_context_restore.S.  */
uint64_t *tm_trace_resume_stamp = &nowhere.stamp;

static inline unsigned long irq_off(void)
{
    unsigned long s;

    __asm__ volatile("csrrci %0, sstatus, 2" : "=r"(s) :: "memory");
    return s & 2;
}

static inline void irq_restore(unsigned long s)
{
    __asm__ volatile("csrs sstatus, %0" :: "r"(s) : "memory");
}

static inline int gate_open(void)
{
#ifdef TM_TRACE_MODULES
    /* The gate is in a user page of the module. An interrupt of user mode comes
       with SUM clear, and under the resident's page table it makes no difference.  */
    unsigned long s;
    uint32_t open;

    __asm__ volatile("csrrs %0, sstatus, %1" : "=r"(s) : "r"(TXM_SSTATUS_SUM) : "memory");
    open = *gate;
    if (!(s & TXM_SSTATUS_SUM))
        __asm__ volatile("csrc sstatus, %0" :: "r"(TXM_SSTATUS_SUM) : "memory");
    return open != 0;
#else
    return *gate != 0;
#endif
}

static inline struct tm_trace_record *record(unsigned type, unsigned class, unsigned detail, uint64_t stamp)
{
    struct tm_trace_record *r = &nowhere;

    if (!gate_open())
        return r;
    if (used < TM_TRACE_RECORDS)
        r = &records[used];
    used++;
    r->stamp = stamp;
    r->value = frames;
    r->thread = (uint32_t)(uintptr_t)_tx_thread_current_ptr;
    r->type = (uint8_t)type;
    r->class = (uint8_t)class;
    r->detail = (uint16_t)detail;
    return r;
}

/* Entry: the stamp first. Exit: the stamp as late as it can be.  */
static inline void enter(unsigned class, unsigned detail, uint64_t stamp)
{
    record(TM_TRACE_ENTER, class, detail, stamp);
    if (frames >> 56)
        unbalanced++;
    frames = frames << 8 | class;
}

static inline struct tm_trace_record *leave(unsigned class, unsigned detail)
{
    struct tm_trace_record *r = record(TM_TRACE_EXIT, class, detail, 0);

    if ((frames & 0xff) != class)
        unbalanced++;
    frames >>= 8;
    r->stamp = tm_trace_clock();
    return r;
}

static inline void call_enter(unsigned class, unsigned detail)
{
    unsigned long s = irq_off();

    enter(class, detail, tm_trace_clock());
    irq_restore(s);
}

static inline void call_leave(unsigned class, unsigned detail)
{
    unsigned long s = irq_off();

    leave(class, detail);
    irq_restore(s);
}


/* Traps and switches: ThreadX calls these with interrupts off.  */

VOID _tx_execution_initialize(VOID);
VOID _tx_execution_isr_enter(VOID);
VOID _tx_execution_isr_exit(VOID);
VOID _tx_execution_thread_enter(VOID);
VOID _tx_execution_thread_exit(VOID);

VOID _tx_execution_initialize(VOID)
{
}

/* From the context save. The entry is as old as the first instruction of the
   vector that could store a stamp.  */
VOID _tx_execution_isr_enter(VOID)
{
    unsigned long cause;

    __asm__ volatile("csrr %0, scause" : "=r"(cause));
    enter(TM_TRACE_TRAP, TM_TRACE_CAUSE(cause), trap_entry_cycle);
}

static void switch_out(uint64_t stamp)
{
    TX_THREAD *thread = _tx_thread_current_ptr;

    record(TM_TRACE_SWITCH_OUT, 0, 0, stamp);
    thread->tm_trace_frames = frames;
    frames = 0;
}

/* From the context restore, which then decides as this function does.  */
VOID _tx_execution_isr_exit(VOID)
{
    unsigned long cause;
    struct tm_trace_record *r;

    __asm__ volatile("csrr %0, scause" : "=r"(cause));
    r = leave(TM_TRACE_TRAP, TM_TRACE_CAUSE(cause));
    tm_trace_resume_stamp = &r->stamp;
    if (_tx_thread_current_ptr && !_tx_thread_preempt_disable &&
        _tx_thread_current_ptr != _tx_thread_execute_ptr)
        switch_out(r->stamp);
}

/* From _tx_thread_system_return(), with the registers of the thread saved.  */
VOID _tx_execution_thread_exit(VOID)
{
    switch_out(tm_trace_clock());
}

/* From the scheduler, which has chosen the thread.  */
VOID _tx_execution_thread_enter(VOID)
{
    struct tm_trace_record *r;

    if (frames)                         /* a trap of the idle loop left some */
        unbalanced++;
    frames = _tx_thread_current_ptr->tm_trace_frames;
    r = record(TM_TRACE_SWITCH_IN, 0, 0, tm_trace_clock());
    tm_trace_resume_stamp = &r->stamp;
}


/* The services. The linker sends the calls of the Thread-Metric port here
   (--wrap in sources.mk); ThreadX itself calls none of these names.  */

#define WRAP(number, type, name, parameters, arguments) \
    type __real_##name parameters; \
    type __wrap_##name parameters; \
    type __wrap_##name parameters \
    { \
        type status; \
        call_enter(TM_TRACE_SERVICE, number); \
        status = __real_##name arguments; \
        call_leave(TM_TRACE_SERVICE, number); \
        return status; \
    }

WRAP(RESUME, UINT, _txe_thread_resume, (TX_THREAD *thread), (thread))
WRAP(SUSPEND, UINT, _txe_thread_suspend, (TX_THREAD *thread), (thread))
WRAP(SLEEP, UINT, _tx_thread_sleep, (ULONG ticks), (ticks))
WRAP(QUEUE_SEND, UINT, _txe_queue_send, (TX_QUEUE *queue, VOID *from, ULONG wait), (queue, from, wait))
WRAP(QUEUE_RECEIVE, UINT, _txe_queue_receive, (TX_QUEUE *queue, VOID *to, ULONG wait), (queue, to, wait))
WRAP(SEMAPHORE_GET, UINT, _txe_semaphore_get, (TX_SEMAPHORE *semaphore, ULONG wait), (semaphore, wait))
WRAP(SEMAPHORE_PUT, UINT, _txe_semaphore_put, (TX_SEMAPHORE *semaphore), (semaphore))
WRAP(BLOCK_ALLOCATE, UINT, _txe_block_allocate, (TX_BLOCK_POOL *pool, VOID **block, ULONG wait), (pool, block, wait))
WRAP(BLOCK_RELEASE, UINT, _txe_block_release, (VOID *block), (block))

VOID __real__txe_thread_relinquish(VOID);
VOID __wrap__txe_thread_relinquish(VOID);
VOID __wrap__txe_thread_relinquish(VOID)
{
    call_enter(TM_TRACE_SERVICE, RELINQUISH);
    __real__txe_thread_relinquish();
    call_leave(TM_TRACE_SERVICE, RELINQUISH);
}


#ifdef TM_TRACE_MODULES
/* The requests of a module. The trap code calls these two with interrupts
   disabled, as the thread, and stores the time at which the second is done.  */

void tm_trace_request_enter(void);
void tm_trace_request_exit(void);

void tm_trace_request_enter(void)
{
    enter(TM_TRACE_TRAP, 8, trap_entry_cycle);
}

void tm_trace_request_exit(void)
{
    tm_trace_resume_stamp = &leave(TM_TRACE_TRAP, 8)->stamp;
}

WRAP(DISPATCH, ALIGN_TYPE, _txm_module_manager_kernel_dispatch,
     (ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c), (request, a, b, c))

#undef WRAP
#define WRAP(number, name, parameters, arguments) \
    UINT __real_##name parameters; \
    UINT __wrap_##name parameters; \
    UINT __wrap_##name parameters \
    { \
        UINT status; \
        call_enter(TM_TRACE_CHECK, number); \
        status = __real_##name arguments; \
        call_leave(TM_TRACE_CHECK, number); \
        return status; \
    }

WRAP(CHECK_OBJECT, _txm_module_manager_param_check_typed_object_for_use,
     (TXM_MODULE_INSTANCE *module, ALIGN_TYPE object, UINT type), (module, object, type))
WRAP(CHECK_BUFFER, _txm_module_manager_inside_data_check,
     (TXM_MODULE_INSTANCE *module, ALIGN_TYPE start, ALIGN_TYPE size, UINT write), (module, start, size, write))
#endif


/* SBI calls; sbi.c has the plain one.  */

struct sbiret sbi_call_plain(long eid, long fid, long a0, long a1, long a2);

struct sbiret sbi_call(long eid, long fid, long a0, long a1, long a2)
{
    unsigned detail = eid == 0x54494D45 ? SBI_TIMER : eid == 0x4442434E ? SBI_CONSOLE
                    : eid == 0x53525354 ? SBI_RESET : SBI_OTHER;
    struct sbiret r;

    call_enter(TM_TRACE_SBI, detail);
    r = sbi_call_plain(eid, fid, a0, a1, a2);
    call_leave(TM_TRACE_SBI, detail);
    return r;
}


/* What tm-operation.c asks for.  */

void tm_trace_start(const volatile uint32_t *operation_gate)
{
    used = 0;
    gate = operation_gate;
}

/* A thread that ran out of its stack would have written over another's.  */
static void check_stack(const TX_THREAD *thread, const void *start)
{
    if (*(const ULONG *)start == TX_STACK_FILL)
        return;
    console_puts("CASE trace-stack FAIL ");
    console_puts(thread->tx_thread_name);
    console_puts("\n");
    board_finish(1);
}

static void check_stacks(void)
{
    TX_THREAD *thread = _tx_thread_created_ptr;
    ULONG i;

    for (i = 0; i < _tx_thread_created_count; i++, thread = thread->tx_thread_created_next)
    {
        check_stack(thread, thread->tx_thread_stack_start);
#ifdef TM_TRACE_MODULES
        if (thread->tx_thread_module_kernel_stack_start)
            check_stack(thread, thread->tx_thread_module_kernel_stack_start);
#endif
    }
}

void tm_trace_stop(struct tm_trace_info *info)
{
    gate = &closed;
    info->records = used < TM_TRACE_RECORDS ? used : TM_TRACE_RECORDS;
    info->capacity = TM_TRACE_RECORDS;
    info->dropped = used - info->records;
    info->unbalanced = unbalanced;
    check_stacks();
}

void tm_trace_read(unsigned long first, struct tm_trace_record *to, unsigned n)
{
    while (n--)
        *to++ = records[first++];
}

unsigned long tm_trace_option(const char *name, unsigned long fallback)
{
    return board_arg_value(name, fallback);
}

void tm_trace_describe(void)
{
    static const struct { unsigned class, detail; const char *name; } names[] = {
        {TM_TRACE_SERVICE, RESUME, "tx_thread_resume"},
        {TM_TRACE_SERVICE, SUSPEND, "tx_thread_suspend"},
        {TM_TRACE_SERVICE, RELINQUISH, "tx_thread_relinquish"},
        {TM_TRACE_SERVICE, SLEEP, "tx_thread_sleep"},
        {TM_TRACE_SERVICE, QUEUE_SEND, "tx_queue_send"},
        {TM_TRACE_SERVICE, QUEUE_RECEIVE, "tx_queue_receive"},
        {TM_TRACE_SERVICE, SEMAPHORE_GET, "tx_semaphore_get"},
        {TM_TRACE_SERVICE, SEMAPHORE_PUT, "tx_semaphore_put"},
        {TM_TRACE_SERVICE, BLOCK_ALLOCATE, "tx_block_allocate"},
        {TM_TRACE_SERVICE, BLOCK_RELEASE, "tx_block_release"},
#ifdef TM_TRACE_MODULES
        {TM_TRACE_SERVICE, DISPATCH, "module_dispatch"},
        {TM_TRACE_CHECK, CHECK_OBJECT, "object"},
        {TM_TRACE_CHECK, CHECK_BUFFER, "buffer"},
#endif
        {TM_TRACE_SBI, SBI_OTHER, "other"},
        {TM_TRACE_SBI, SBI_TIMER, "set_timer"},
        {TM_TRACE_SBI, SBI_CONSOLE, "console"},
        {TM_TRACE_SBI, SBI_RESET, "reset"},
    };
    TX_THREAD *thread = _tx_thread_created_ptr;
    ULONG i;

#ifdef TM_TRACE_MODULES
    console_puts("TRACE run system=TXM");
#else
    console_puts("TRACE run system=TX");
#endif
#ifdef TX_BOARD_VIRT
    console_puts(" board=virt clock=cycle mode=");
#else
    console_puts(" board=c906 clock=cycle mode=");
#endif
    console_puts(board_mode);
    /* The fixtures are named after their metric, m2-gpio; the tests are tm-*.  */
    if (board_mode[0] == 'm' && board_mode[1] >= '0' && board_mode[1] <= '9')
    {
        console_puts(" metric=M");
        console_putc(board_mode[1]);
        console_puts(board_arg("--load") ? " load=L1" : " load=L0");
    }
    console_puts("\n");
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
    {
        console_puts("TRACE name class=");
        console_dec(names[i].class);
        console_puts(" detail=");
        console_dec(names[i].detail);
        console_puts(" name=");
        console_puts(names[i].name);
        console_puts("\n");
    }
    for (i = 0; i < _tx_thread_created_count; i++, thread = thread->tx_thread_created_next)
    {
        console_puts("TRACE thread id=");
        console_dec((uint32_t)(uintptr_t)thread);
        console_puts(" priority=");
        console_dec(thread->tx_thread_priority);
        if (thread == &_tx_timer_thread)        /* it wakes those that sleep */
            console_puts(" role=timer");
        console_puts("\n");
    }
}
