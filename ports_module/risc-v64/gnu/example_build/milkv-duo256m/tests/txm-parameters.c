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

/* Pointers that the module manager has to refuse, and their neighbours that it
   has to take.  */
#include "tests.h"

#ifdef TXM_MODULE

#define BYTES           64              /* TX_16_ULONG */
#define CALL(id, a, b, c) ((UINT)_txm_module_kernel_call_dispatcher(id, (ALIGN_TYPE)(a), (ALIGN_TYPE)(b), (ALIGN_TYPE)(c)))

static ULONG            data[64];
static const ULONG      constant[16] = { 1, 2, 3 };
extern ULONG64          __txm_bss_end[];

VOID txm_module_start(ULONG input)
{
    struct test_info info;
    TX_QUEUE *queue;
    TX_EVENT_FLAGS_GROUP *flags;
    ALIGN_TYPE edge, extra[8];
    ALIGN_TYPE bad[5];
    CHAR *name[5] = { "other-module", "wrap", "into-unmapped-page", "resident", "null" };
    CHAR text[64], *d, *s;
    UINT i;

    (VOID)input;
    info_get(&info);
    if (object(TXM_QUEUE_OBJECT, "messages", &queue) || object(TXM_EVENT_FLAGS_OBJECT, "flags", &flags))
        report("objects", 0);

    /* The last page of .bss is followed by one that is not mapped.  */
    edge = ((ALIGN_TYPE)__txm_bss_end + 4095) & ~4095UL;
    bad[0] = info.other;
    bad[1] = ~0UL - 31;
    bad[2] = edge - 32;
    bad[3] = info.resident;
    bad[4] = 0;

    for (i = 0; i < 5; i++)
    {
        /* The other two ranges are shorter: move them so that they cross too.  */
        ALIGN_TYPE array = i == 2 ? edge - 16 : i == 1 ? ~0UL - 15 : bad[i];
        ALIGN_TYPE word = i == 2 ? edge - 2 : i == 1 ? ~0UL - 1 : bad[i];
        /* The dispatcher leaves null buffers to the service.  */
        UINT refused = i == 4 ? TX_PTR_ERROR : TXM_MODULE_INVALID_MEMORY;
        UINT ok = CALL(TXM_QUEUE_SEND_CALL, queue, bad[i], TX_NO_WAIT) == refused &&
                  CALL(TXM_QUEUE_RECEIVE_CALL, queue, bad[i], TX_NO_WAIT) == refused &&
                  /* the array of further parameters itself */
                  CALL(TXM_EVENT_FLAGS_GET_CALL, flags, 1, array) == TXM_MODULE_INVALID_MEMORY;

        /* a pointer inside that array: option, actual flags, wait */
        extra[0] = TX_OR;
        extra[1] = word;
        extra[2] = TX_NO_WAIT;
        ok = ok && CALL(TXM_EVENT_FLAGS_GET_CALL, flags, 1, extra) == refused;

        d = text;
        for (s = "pointer-"; *s; )
            *d++ = *s++;
        for (s = name[i]; *s; )
            *d++ = *s++;
        *d = 0;
        report(text, ok);
    }

    report("pointer-own-data", tx_queue_send(queue, data, TX_NO_WAIT) == TX_SUCCESS &&
                               tx_queue_receive(queue, data, TX_NO_WAIT) == TX_SUCCESS);
    report("pointer-last-bytes", tx_queue_send(queue, (VOID *)(edge - BYTES), TX_NO_WAIT) == TX_SUCCESS);
    report("pointer-read-only", tx_queue_receive(queue, (VOID *)constant, TX_NO_WAIT) == TXM_MODULE_INVALID_MEMORY &&
                                tx_queue_receive(queue, data, TX_NO_WAIT) == TX_SUCCESS &&
                                tx_queue_send(queue, (VOID *)constant, TX_NO_WAIT) == TX_SUCCESS &&
                                tx_queue_receive(queue, data, TX_NO_WAIT) == TX_SUCCESS && data[2] == 3);
    /* An object has to be one that the module manager handed out.  */
    report("pointer-not-an-object", CALL(TXM_QUEUE_SEND_CALL, data, data, TX_NO_WAIT) == TXM_MODULE_INVALID_MEMORY);
    report("pointer-text", CALL(TXM_QUEUE_RECEIVE_CALL, queue, txm_module_start, TX_NO_WAIT) == TXM_MODULE_INVALID_MEMORY);

    /* The page that the resident enabled for this module.  */
    *(volatile ULONG *)info.shared += 1;
    report("shared-page", *(volatile ULONG *)info.shared == 0x5601 &&
                          tx_queue_send(queue, (VOID *)info.shared, TX_NO_WAIT) == TX_SUCCESS &&
                          tx_queue_receive(queue, (VOID *)info.shared, TX_NO_WAIT) == TX_SUCCESS &&
                          tx_queue_send(queue, (VOID *)(info.shared + 4096 - 32), TX_NO_WAIT) == TXM_MODULE_INVALID_MEMORY);
    finish(0);
}

#else

static TX_QUEUE             messages;
static ULONG                messages_area[16];
static TX_EVENT_FLAGS_GROUP flags;
static unsigned long        victim[16];

void parameters_run(void)
{
    TXM_MODULE_INSTANCE *probe, *m;
    volatile ULONG *shared = (volatile ULONG *)TXM_SHARED_PAGE;
    struct test_info info = { 0 };
    unsigned long i;

    must("messages", tx_queue_create(&messages, "messages", TX_16_ULONG, messages_area, sizeof messages_area));
    must("flags", tx_event_flags_create(&flags, "flags"));
    probe = module_load(module_find("fault-probe"));
    m = module_load(module_find("txm-parameters"));

    /* Only shared and device regions, on whole pages.  */
    check("enable-refused",
          txm_module_manager_external_memory_enable(m, victim, 64, 0) != TX_SUCCESS &&
          txm_module_manager_external_memory_enable(m, (VOID *)((unsigned long)victim & ~4095UL), 4096, 0) ==
              TXM_MODULE_EXTERNAL_MEMORY_ENABLE_ERROR &&
          txm_module_manager_external_memory_enable(m, probe->txm_module_instance_data_start, 4096, 0) ==
              TXM_MODULE_EXTERNAL_MEMORY_ENABLE_ERROR &&
          txm_module_manager_external_memory_enable(m, (VOID *)TXM_SHARED_PAGE, 8192, 0) ==
              TXM_MODULE_EXTERNAL_MEMORY_ENABLE_ERROR);
    must("shared-read", txm_module_manager_external_memory_enable(m, (VOID *)TXM_SHARED_PAGE, 4096, 0));
    check("shared-read-only", TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_READ(m, TXM_SHARED_PAGE, 4096) &&
                              !TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_WRITE(m, TXM_SHARED_PAGE, 4096));
    must("shared-write", txm_module_manager_external_memory_enable(m, (VOID *)TXM_SHARED_PAGE, 4096, TXM_MMU_ATTRIBUTE_WRITE));
    check("shared-not-for-others", !TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_READ(probe, TXM_SHARED_PAGE, 4));

    *shared = 0x5600;
    info.other = (unsigned long)probe->txm_module_instance_data_start;
    info.shared = TXM_SHARED_PAGE;
    info.resident = (unsigned long)victim;
    test_info_set(0, &info);
    module_start(m);
    check("parameters-finished", module_wait(5) == 0);
    check("shared-seen", *shared == 0x5601);
    for (i = 0; i < 16 && victim[i] == 0; i++)
        ;
    check("resident-untouched", i == 16);
    module_remove(m);
    must("probe-unload", txm_module_manager_unload(probe));
}

#endif
