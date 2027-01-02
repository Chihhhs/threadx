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

/* The resident: it owns the devices and the page tables, loads the modules
   that are linked into its image and runs the mode that tx.run= names.
     tm-all, tm-<test>            Thread-Metric, each test as a module
     tm-port-test, tm-capacity    what the port has in common with the others
     txm-context, txm-protection  tests/, when built with TXM_TESTS
     txm-reach                    what the modules of tm-all can reach, without
                                  running them, when built with TXM_REACH
     m2-gpio, m3-wake, m4-ipc,
     m5-sem, m6-pmu, m7-spin      fixtures/, when built with TXM_FIXTURE
   The argument noasid makes every change of address space flush the TLB.  */
#include <stdlib.h>
#include <string.h>
#include "resident.h"

#ifdef TX_BOARD_VIRT
#define IRQ_PAGE                RTC_BASE
#else
#define IRQ_PAGE                (GPIO_BASE & ~0xfffUL)
#endif

#define PAGE_SIZE               4096UL

extern char _image_start[], _user_entry_start[], _user_entry_end[], _rodata_start[], _data_start[];

TXM_MODULE_INSTANCE     modules[TXM_MODULES_COUNT];
TX_SEMAPHORE            module_done;
volatile int            module_exit_code;

static TX_THREAD        control_thread;
static ULONG64          control_stack[1024];
static ULONG64          module_pool[1024];
static ULONG64          object_pool[32768];
static int              failed;


void check(const char *name, int passed)
{
    console_puts("CASE ");
    console_puts(name);
    console_puts(passed ? " PASS\n" : " FAIL\n");
    if (!passed)
        failed = 1;
}

void must(const char *what, UINT status)
{
    if (status == TX_SUCCESS)
        return;
    console_puts("CASE ");
    console_puts(what);
    console_puts(" FAIL status=");
    console_hex(status);
    console_puts("\n");
    board_finish(1);
}


UINT _txm_module_manager_application_request(ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c)
{
    TX_THREAD *thread = tx_thread_identify();
    TXM_MODULE_INSTANCE *module = thread->tx_thread_module_instance_ptr;
    const char *text = (const char *)a;

    if (request == REQUEST_WRITE)
    {
        /* Bounded, so that a module cannot keep the console to itself.  */
        if (b > 1024 || !TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_READ(module, a, b))
            return TXM_MODULE_INVALID_MEMORY;
        while (b--)
            console_putc(*text++);
        return TX_SUCCESS;
    }
    if (request == REQUEST_EXIT)
    {
        module_exit_code = (int)(a & 3);
        return tx_semaphore_put(&module_done);
    }
#ifdef TXM_TESTS
    return test_request(request, a, b, c);
#elif defined(TXM_FIXTURE)
#ifdef TM_TRACE
    if (request >= REQUEST_TRACE_OPTION && request <= REQUEST_TRACE_DEADLINE)
        return trace_request(request, a, b, c);
#endif
    return fixture_request(request, a, b, c);
#else
    (void)c;
    if (request == REQUEST_EVENT24 && board_arg("--event24"))
    {
        if (!TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_WRITE(module, a, sizeof(unsigned long)))
            return TXM_MODULE_INVALID_MEMORY;
        __asm__ volatile("csrr %0, hpmcounter5" : "=r"(*(unsigned long *)a));
        return TX_SUCCESS;
    }
#ifdef TM_TRACE
    return trace_request(request, a, b, c);
#else
    return TX_NOT_AVAILABLE;
#endif
#endif
}


/* Runs on the faulting thread with preemption disabled.  */
static VOID fault_notify(TX_THREAD *thread, TXM_MODULE_INSTANCE *module)
{
    (void)thread;
    (void)module;
    module_exit_code = -2;
    tx_semaphore_put(&module_done);
}


const struct module_image *module_find(const char *name)
{
    unsigned long i;

    for (i = 0; i < module_image_count; i++)
        if (!strcmp(module_images[i].name, name))
            return &module_images[i];
    console_puts("CASE module-in-image FAIL no ");
    console_puts(name);
    console_puts("\n");
    board_finish(1);
}

/* Copy a fresh image into its window and load it there.  */
TXM_MODULE_INSTANCE *module_load(const struct module_image *image)
{
    char *window = (char *)(TXM_MODULES_START + image->slot * TXM_MODULE_WINDOW_SIZE);
    TXM_MODULE_INSTANCE *module = &modules[image->slot];

    memset(window, 0, TXM_MODULE_WINDOW_SIZE);
    memcpy(window, image->start, (size_t)(image->end - image->start));
    must("module-load", txm_module_manager_in_place_load(module, (CHAR *)image->name, window));
#ifdef TXM_TRACE_SHARED
    must("trace-page", txm_module_manager_external_memory_enable(module, (VOID *)TXM_SHARED_PAGE, PAGE_SIZE,
                                                                 TXM_MMU_ATTRIBUTE_WRITE));
#endif
    return module;
}

void module_start(TXM_MODULE_INSTANCE *module)
{
    module_exit_code = -1;
    must("module-start", txm_module_manager_start(module));
}

/* The exit code, or -1 when the module did not end in time. 0 is no limit: a
   timeout would run the timer thread every 32 ticks of a benchmark.  */
int module_wait(unsigned long seconds)
{
    ULONG ticks = seconds ? (ULONG)(seconds * TX_TIMER_TICKS_PER_SECOND) : TX_WAIT_FOREVER;

    return tx_semaphore_get(&module_done, ticks) == TX_SUCCESS ?
           module_exit_code : -1;
}

void module_remove(TXM_MODULE_INSTANCE *module)
{
#ifdef TM_TRACE
    trace_close();
#endif
    must("module-stop", txm_module_manager_stop(module));
    must("module-unload", txm_module_manager_unload(module));
}


/* Run a module to its end and return its exit code. With irq it has the device
   page to raise the interrupt with; the handler stays in the resident and wakes
   a thread of the module.  */
int module_run(const struct module_image *image, int irq)
{
    TXM_MODULE_INSTANCE *module;
    int code;

    console_puts("test: ");
    console_puts(image->name);
    console_puts("\n");
    module = module_load(image);
    (void)irq;
#ifndef TX_UNWIRED
    if (irq)
        must("irq-page", txm_module_manager_external_memory_enable(module, (VOID *)IRQ_PAGE, PAGE_SIZE,
                                                                   TXM_MMU_ATTRIBUTE_WRITE));
#endif
    module_start(module);
    code = module_wait(0);
    if (code == -2)
    {
        console_puts("fault: scause=");
        console_hex(_txm_module_manager_memory_fault_info.txm_module_manager_memory_fault_info_scause);
        console_puts(" sepc=");
        console_hex(_txm_module_manager_memory_fault_info.txm_module_manager_memory_fault_info_sepc);
        console_puts(" stval=");
        console_hex(_txm_module_manager_memory_fault_info.txm_module_manager_memory_fault_info_stval);
        console_puts("\n");
    }
    check(image->name, code == 0);
    module_remove(module);
    return code;
}


#if !defined(TXM_TESTS) && !defined(TXM_FIXTURE)
static TX_SEMAPHORE     irq_semaphore;

static void irq_isr(void)
{
    tx_semaphore_put(&irq_semaphore);
}

/* These two measure nothing, so tm-all leaves them out.  */
static int compares_ports(const char *name)
{
    return !strcmp(name, "tm-port-test") || !strcmp(name, "tm-capacity");
}

#ifdef TXM_REACH
/* Loads every module of tm-all with the memory that module_run() gives it.  */
static void tm_reach(void)
{
    unsigned long i;

    if (strcmp(board_mode, "txm-reach"))
    {
        check("mode-in-image", 0);
        return;
    }
    must("irq-semaphore", tx_semaphore_create(&irq_semaphore, "tm-irq", 0));
    irq_source_init(irq_isr);
    for (i = 0; i < module_image_count; i++)
        if (!compares_ports(module_images[i].name))
        {
            TXM_MODULE_INSTANCE *module = module_load(&module_images[i]);

#ifndef TX_UNWIRED
            if (!strcmp(module_images[i].name, "tm-interrupt-preemption"))
                must("irq-page", txm_module_manager_external_memory_enable(module, (VOID *)IRQ_PAGE, PAGE_SIZE,
                                                                           TXM_MMU_ATTRIBUTE_WRITE));
#endif
            reach_report(module_images[i].name);
            must("module-unload", txm_module_manager_unload(module));
        }
}
#else
static void tm_all(void)
{
    unsigned long i;
    int all = !strcmp(board_mode, "tm-all"), run = 0;

#ifdef TM_TRACE
    /* A log holds one trace.  */
    if (all)
    {
        check("trace-of-one-test", 0);
        return;
    }
#endif
    must("irq-semaphore", tx_semaphore_create(&irq_semaphore, "tm-irq", 0));
    irq_source_init(irq_isr);
    for (i = 0; i < module_image_count; i++)
        if (all ? !compares_ports(module_images[i].name) : !strcmp(module_images[i].name, board_mode))
        {
            module_run(&module_images[i], !strcmp(module_images[i].name, "tm-interrupt-preemption"));
            run++;
        }
    if (!run)
        check("mode-in-image", 0);
}
#endif
#endif


static VOID control(ULONG input)
{
    (void)input;
#ifdef TXM_TESTS
    if (!test_run())
        check("mode-in-image", 0);
#elif defined(TXM_FIXTURE)
    fixture_run();
#elif defined(TXM_REACH)
    tm_reach();
#else
    tm_all();
#endif
    board_finish(failed);
}

VOID tx_application_define(VOID *first_unused_memory)
{
    (void)first_unused_memory;
    must("manager", txm_module_manager_initialize(module_pool, sizeof module_pool));
    must("object-pool", txm_module_manager_object_pool_create(object_pool, sizeof object_pool));
    must("fault-notify", txm_module_manager_memory_fault_notify(fault_notify));
    must("done", tx_semaphore_create(&module_done, "module done", 0));
    must("control", tx_thread_create(&control_thread, "control", control, 0, control_stack, sizeof control_stack,
                                     0, 0, TX_NO_TIME_SLICE, TX_AUTO_START));
}


static TXM_MODULE_MANAGER_REGION regions[9];
static UINT region_count;

static void region(unsigned long start, unsigned long end, UINT type)
{
    regions[region_count].txm_module_manager_region_start = start;
    regions[region_count].txm_module_manager_region_size = end - start;
    regions[region_count++].txm_module_manager_region_type = type;
}

int main(void)
{
    region((unsigned long)_image_start, (unsigned long)_user_entry_start, TXM_MODULE_REGION_TEXT);
    region((unsigned long)_user_entry_start, (unsigned long)_user_entry_end, TXM_MODULE_REGION_USER_ENTRY);
    region((unsigned long)_rodata_start, (unsigned long)_data_start, TXM_MODULE_REGION_RODATA);
    region((unsigned long)_data_start, (unsigned long)_end, TXM_MODULE_REGION_DATA);
    region(TXM_MODULES_START, TXM_MODULES_START + TXM_MODULES_COUNT * TXM_MODULE_WINDOW_SIZE,
           TXM_MODULE_REGION_MODULES);
    region(TXM_SHARED_PAGE, TXM_SHARED_PAGE + PAGE_SIZE, TXM_MODULE_REGION_SHARED);
#ifdef TXM_FIXTURE
    region(RECORDS_START, TXM_MODULES_START, TXM_MODULE_REGION_DATA);
#endif
    region(PLIC_BASE, PLIC_BASE + 0x400000, TXM_MODULE_REGION_DEVICE);
#ifndef TX_UNWIRED
    region(IRQ_PAGE, IRQ_PAGE + PAGE_SIZE, TXM_MODULE_REGION_DEVICE);
#endif
    must("page-tables", txm_module_manager_mm_initialize(regions, region_count, !board_arg("noasid")));
    console_puts("asid: ");
    console_dec(_txm_module_manager_asid_enabled);
    console_puts("\n");
    tx_kernel_enter();
    return 0;
}
