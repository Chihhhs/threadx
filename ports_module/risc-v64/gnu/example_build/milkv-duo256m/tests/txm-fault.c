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

/* A module that does something it may not. Each kind runs three times, each
   time with a fresh copy of the module, while fault-probe runs on.  */
#include "tests.h"

#ifdef TXM_MODULE

static ULONG64  stack[512];

/* Must stop along with the thread that faults.  */
static VOID bystander(ULONG input)
{
    (VOID)input;
    for (;;)
    {
        txm_module_application_request(REQUEST_ECHO, 0, ~0UL, ECHO_KEY);
        tx_thread_sleep(1);
    }
}

VOID txm_module_start(ULONG input)
{
    struct test_info info;
    TX_THREAD *thread;

    (VOID)input;
    info_get(&info);
    if (txm_module_object_allocate((VOID **)&thread, sizeof(TX_THREAD)) ||
        tx_thread_create(thread, "bystander", bystander, 0, stack, sizeof stack, 0, 0, TX_NO_TIME_SLICE, TX_AUTO_START))
        report("bystander", 0);
    tx_thread_sleep(3);

    switch (info.kind)
    {
    case FAULT_FETCH_UNMAPPED:
        ((VOID (*)(VOID))info.target)();
        break;
    case FAULT_PRIVILEGED:
        __asm__ volatile("csrw satp, zero");
        break;
    default:
        *(volatile ULONG64 *)info.target = 0xbad0bad0bad0bad0UL;
    }
    report("fault-did-not-happen", 0);
    finish(1);
}

#else

struct fault_case { const char *name; unsigned long scause; int fetch; };
static const struct fault_case cases[FAULT_KINDS] = {
    [FAULT_RESIDENT_DATA] =     { "store-resident-data", 15, 0 },
    [FAULT_OTHER_MODULE] =      { "store-other-module", 15, 0 },
    [FAULT_OWN_TEXT] =          { "store-own-text", 15, 0 },
    [FAULT_FETCH_UNMAPPED] =    { "fetch-unmapped", 12, 1 },
    [FAULT_GUARD_PAGE] =        { "store-guard-page", 15, 0 },
    [FAULT_PRIVILEGED] =        { "privileged-instruction", 2, 0 },
};

static volatile unsigned long victim = 0x600dUL;

static int one_fault(UINT kind, TXM_MODULE_INSTANCE *probe)
{
    extern TX_THREAD *_tx_thread_created_ptr;
    extern ULONG _tx_thread_created_count;
    const struct fault_case *c = &cases[kind];
    const TXM_MODULE_MANAGER_MEMORY_FAULT_INFO *f = &_txm_module_manager_memory_fault_info;
    struct test_info info = { .kind = kind };
    const TXM_MODULE_PREAMBLE *p;
    TXM_MODULE_INSTANCE *m;
    TX_THREAD *t;
    unsigned long start, before = 0, beats, pc;
    ULONG i, live = 0;
    int code, ok;

    m = module_load(module_find("txm-fault"));
    p = m->txm_module_instance_preamble_ptr;
    start = (unsigned long)m->txm_module_instance_code_start;
    switch (kind)
    {
    case FAULT_RESIDENT_DATA: info.target = (unsigned long)&victim; break;
    case FAULT_OTHER_MODULE: info.target = (unsigned long)probe->txm_module_instance_data_start; break;
    case FAULT_OWN_TEXT: info.target = start + 256; break;
    case FAULT_FETCH_UNMAPPED: info.target = start + p->txm_module_preamble_data_offset - 4096; break;
    case FAULT_GUARD_PAGE: info.target = start + p->txm_module_preamble_stack_offset - 8; break;
    }
    if (info.target && kind != FAULT_FETCH_UNMAPPED && kind != FAULT_GUARD_PAGE)
        before = *(volatile unsigned long *)info.target;
    test_info_set(0, &info);

    module_start(m);
    code = module_wait(5);
    pc = f->txm_module_manager_memory_fault_info_sepc;
    ok = code == -2 && f->txm_module_manager_memory_fault_info_module_ptr == m &&
         f->txm_module_manager_memory_fault_info_scause == c->scause &&
         (kind == FAULT_PRIVILEGED || f->txm_module_manager_memory_fault_info_stval == info.target) &&
         (c->fetch ? pc == info.target : pc >= start && pc < start + p->txm_module_preamble_text_size);
    if (!ok)
    {
        console_puts("code=");
        console_dec((unsigned long)-code);
        console_puts(" scause=");
        console_hex(f->txm_module_manager_memory_fault_info_scause);
        console_puts(" sepc=");
        console_hex(pc);
        console_puts(" stval=");
        console_hex(f->txm_module_manager_memory_fault_info_stval);
        console_puts("\n");
    }
    if (info.target && kind != FAULT_FETCH_UNMAPPED && kind != FAULT_GUARD_PAGE)
        ok = ok && *(volatile unsigned long *)info.target == before;

    /* The whole module is stopped and nothing else is.  */
    tx_thread_sleep(1);
    beats = test_beats;
    tx_thread_sleep(20);
    ok = ok && test_beats >= beats + 15;
    t = _tx_thread_created_ptr;
    for (i = 0; i < _tx_thread_created_count; i++, t = t->tx_thread_created_next)
        if (t->tx_thread_module_instance_ptr == m && t->tx_thread_state != TX_TERMINATED && t->tx_thread_state != TX_COMPLETED)
            live++;
    ok = ok && live == 0;
    module_remove(m);
    return ok;
}

void fault_run(void)
{
    TXM_MODULE_INSTANCE *probe = module_load(module_find("fault-probe"));
    char name[64];
    UINT kind, n;

    module_start(probe);
    must("fault-probe", module_wait(5) == 0 ? TX_SUCCESS : TX_NOT_DONE);
    for (kind = 0; kind < FAULT_KINDS; kind++)
        for (n = 1; n <= 3; n++)
        {
            const char *s = cases[kind].name;
            char *d = name;

            while (*s)
                *d++ = *s++;
            *d++ = '-';
            *d++ = (char)('0' + n);
            *d = 0;
            check(name, one_fault(kind, probe));
        }
    module_remove(probe);
}

#endif
