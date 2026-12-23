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

/* Sv39 page tables. The resident has root 0, module slot n has root n + 1.
   A module's root starts as a copy of the resident's; the lower tables are
   shared until the module needs one to differ.  */
#define TX_SOURCE_CODE

#include "tx_api.h"
#include "txm_module.h"

#define PAGE                    4096UL
#define ENTRIES                 512
#define LEVEL_SIZE(level)       (PAGE << (9 * (level)))
#define INDEX(va, level)        (((va) >> (12 + 9 * (level))) & (ENTRIES - 1))

#define PTE_V                   0x01UL
#define PTE_R                   0x02UL
#define PTE_W                   0x04UL
#define PTE_X                   0x08UL
#define PTE_U                   0x10UL
#define PTE_G                   0x20UL
#define PTE_A                   0x40UL
#define PTE_D                   0x80UL
#define PTE_LEAF                (PTE_R | PTE_W | PTE_X)
#define PTE_PPN                 0x003ffffffffffc00UL
#define PTE_PA(pte)             (((pte) & PTE_PPN) << 2)

/* Memory types of the C906 (PTE bits 63 to 60), valid once firmware has set
   MXSTATUS.MAEE. The same values as in RTMux's cpu-paging.h.  */
#ifdef TXM_MODULE_THEAD_MAE
#define ATTR_MEMORY             (7UL << 60)     /* cacheable, bufferable, shareable */
#define ATTR_DEVICE             (9UL << 60)     /* strongly ordered, shareable */
#else
#define ATTR_MEMORY             0UL
#define ATTR_DEVICE             0UL
#endif

#define SATP_SV39               (8UL << 60)
#define SATP_ASID_SHIFT         44
#define SATP_ASID_MASK          (0xffffUL << SATP_ASID_SHIFT)

#define FREE                    0xff

typedef struct { ULONG64 entry[ENTRIES]; } table_t;

static table_t                          tables[TXM_MODULE_PAGE_TABLES] __attribute__((aligned(4096)));
static UCHAR                            table_owner[TXM_MODULE_PAGE_TABLES];    /* a root number, or FREE */
static UINT                             tables_free;
static table_t                          *roots[TXM_MAXIMUM_MODULES + 1];

static const TXM_MODULE_MANAGER_REGION  *mm_regions;
static UINT                             mm_region_count;
static ALIGN_TYPE                       window_base;
static UINT                             window_count;

/* Read by tx_thread_schedule.S.  */
ULONG64                                 _txm_module_manager_resident_satp;
ULONG                                   _txm_module_manager_asid_enabled;


static VOID  flush_all(VOID)
{
    __asm__ volatile("sfence.vma" ::: "memory");
}

static table_t  *table_allocate(UINT owner)
{
UINT    i, j;

    for (i = 0; i < TXM_MODULE_PAGE_TABLES; i++)
    {
        if (table_owner[i] == FREE)
        {
            table_owner[i] =  (UCHAR) owner;
            tables_free--;
            for (j = 0; j < ENTRIES; j++)
                tables[i].entry[j] =  0;
            return(&tables[i]);
        }
    }
    return(TX_NULL);
}

static ULONG64  table_entry(table_t *table)
{
    return((((ULONG64) table) >> 2) | PTE_V);
}

/* The last-level or superpage entry of an address, or 0.  */
static ULONG64  lookup(UINT root, ALIGN_TYPE va, UINT *level_ptr)
{
table_t *table =  roots[root];
ULONG64 pte;
INT     level;

    if ((table == TX_NULL) || (va >> 38))
        return(0);
    for (level = 2; level >= 0; level--)
    {
        pte =  table -> entry[INDEX(va, level)];
        if (!(pte & PTE_V))
            return(0);
        if (pte & PTE_LEAF)
        {
            *level_ptr =  (UINT) level;
            return(pte);
        }
        table =  (table_t *) PTE_PA(pte);
    }
    return(0);
}

/* The entry of an address at a level, in a table that belongs to root alone.
   Tables of another owner are copied and superpages split on the way.  */
static ULONG64  *walk(UINT root, ALIGN_TYPE va, UINT target)
{
table_t *table =  roots[root];
table_t *child;
ULONG64 *entry;
UINT    level, i;

    for (level = 2; level > target; level--)
    {
        entry =  &table -> entry[INDEX(va, level)];
        child =  (table_t *) PTE_PA(*entry);
        if ((*entry & PTE_V) && !(*entry & PTE_LEAF) && (table_owner[child - tables] == root))
        {
            table =  child;
            continue;
        }
        table =  table_allocate(root);
        if (table == TX_NULL)
            return(TX_NULL);
        for (i = 0; (*entry & PTE_V) && (i < ENTRIES); i++)
        {
            if (*entry & PTE_LEAF)
                table -> entry[i] =  *entry + ((i * LEVEL_SIZE(level - 1)) >> 2);
            else
                table -> entry[i] =  child -> entry[i];
        }
        *entry =  table_entry(table);
    }
    return(&table -> entry[INDEX(va, target)]);
}

static ULONG64  leaf(ALIGN_TYPE pa, ULONG64 flags, UINT device)
{
    /* The C906 does not set A and D itself.  */
    return((pa >> 2) | flags | PTE_V | PTE_A | PTE_D | (device ? ATTR_DEVICE : ATTR_MEMORY));
}

/* Map a range, with 2 MiB pages where they fit. Flags of 0 unmap it.  */
static UINT  map(UINT root, ALIGN_TYPE va, ALIGN_TYPE pa, ALIGN_TYPE size, ULONG64 flags, UINT device, UINT large)
{
ALIGN_TYPE  step;
ULONG64     *entry;
UINT        level;

    for (; size; va += step, pa += step, size -= step)
    {
        level =  (large && !((va | pa) & (LEVEL_SIZE(1) - 1)) && (size >= LEVEL_SIZE(1))) ? 1 : 0;
        step =   LEVEL_SIZE(level);
        entry =  walk(root, va, level);
        if (entry == TX_NULL)
            return(TX_NO_MEMORY);
        *entry =  flags ? leaf(pa, flags, device) : 0;
    }
    return(TX_SUCCESS);
}

static UINT  ranges_overlap(ALIGN_TYPE a, ALIGN_TYPE a_size, ALIGN_TYPE b, ALIGN_TYPE b_size)
{
    return((a < (b + b_size)) && (b < (a + a_size)));
}


UINT  _txm_module_manager_mm_initialize(const TXM_MODULE_MANAGER_REGION *regions, UINT count, UINT use_asid)
{
static const ULONG64    flags[] = {
                            [TXM_MODULE_REGION_TEXT] =          PTE_R | PTE_X | PTE_G,
                            [TXM_MODULE_REGION_USER_ENTRY] =    PTE_X | PTE_U | PTE_G,
                            [TXM_MODULE_REGION_RODATA] =        PTE_R | PTE_G,
                            [TXM_MODULE_REGION_DATA] =          PTE_R | PTE_W | PTE_G,
                            [TXM_MODULE_REGION_SHARED] =        PTE_R | PTE_W,
                            [TXM_MODULE_REGION_DEVICE] =        PTE_R | PTE_W | PTE_G,
                            [TXM_MODULE_REGION_MODULES] =       PTE_R | PTE_W,
                        };
const TXM_MODULE_MANAGER_REGION *region;
ALIGN_TYPE  start, size;
ULONG64     satp;
UINT        i, j, type;

    for (i = 0; i < TXM_MODULE_PAGE_TABLES; i++)
        table_owner[i] =  FREE;
    tables_free =   TXM_MODULE_PAGE_TABLES;
    window_count =  0;
    roots[0] =      table_allocate(0);

    for (i = 0; i < count; i++)
    {
        region =  &regions[i];
        start =   region -> txm_module_manager_region_start;
        size =    region -> txm_module_manager_region_size;
        type =    region -> txm_module_manager_region_type;
        if ((type > TXM_MODULE_REGION_MODULES) || ((start | size) & (PAGE - 1)) || (size == 0) ||
            (start >= TXM_MODULE_DEVICE_ALIAS) || (size > (TXM_MODULE_DEVICE_ALIAS - start)))
            return(TX_SIZE_ERROR);
        for (j = 0; j < i; j++)
            if (ranges_overlap(start, size, regions[j].txm_module_manager_region_start,
                               regions[j].txm_module_manager_region_size))
                return(TX_SIZE_ERROR);
        if (type == TXM_MODULE_REGION_MODULES)
        {
            if (window_count || ((start | size) & (TXM_MODULE_WINDOW_SIZE - 1)) ||
                ((size / TXM_MODULE_WINDOW_SIZE) > TXM_MAXIMUM_MODULES))
                return(TX_SIZE_ERROR);
            window_base =   start;
            window_count =  (UINT) (size / TXM_MODULE_WINDOW_SIZE);
        }

        /* The windows get their last-level tables now: every module's root
           shares them, so a later module shows up in all roots.  */
        if (map(0, start + ((type == TXM_MODULE_REGION_DEVICE) ? TXM_MODULE_DEVICE_ALIAS : 0), start, size, flags[type],
                type == TXM_MODULE_REGION_DEVICE, type != TXM_MODULE_REGION_MODULES) != TX_SUCCESS)
            return(TX_NO_MEMORY);
    }
    mm_regions =       regions;
    mm_region_count =  count;

    _txm_module_manager_resident_satp =  SATP_SV39 | (((ULONG64) roots[0]) >> 12);
    __asm__ volatile("fence rw, rw; sfence.vma; csrw satp, %0; sfence.vma" : : "r"(_txm_module_manager_resident_satp) : "memory");

    /* The ASID bits that exist read back as 1.  */
    __asm__ volatile("csrw satp, %1; csrr %0, satp; csrw satp, %2; sfence.vma"
                     : "=&r"(satp) : "r"(_txm_module_manager_resident_satp | SATP_ASID_MASK),
                       "r"(_txm_module_manager_resident_satp) : "memory");
    _txm_module_manager_asid_enabled =  use_asid &&
                                        (((satp & SATP_ASID_MASK) >> SATP_ASID_SHIFT) >= window_count);
    return(TX_SUCCESS);
}


/* Check where a module lies and how its preamble divides the window. Nothing
   is reserved: the loader holds the module manager's mutex until
   _txm_module_manager_mm_register_setup().  */
UINT  _txm_module_manager_mm_layout_check(VOID *location, TXM_MODULE_PREAMBLE *preamble, ULONG code_size)
{
ALIGN_TYPE  offset =  ((ALIGN_TYPE) location) - window_base;
ALIGN_TYPE  text =       preamble -> txm_module_preamble_text_size;
ALIGN_TYPE  data =       preamble -> txm_module_preamble_data_offset;
ALIGN_TYPE  data_size =  preamble -> txm_module_preamble_data_size;
ALIGN_TYPE  stack =      preamble -> txm_module_preamble_stack_offset;
ALIGN_TYPE  callback =   preamble -> txm_module_preamble_callback_offset;
ALIGN_TYPE  stack_size =     (((ALIGN_TYPE) preamble -> txm_module_preamble_start_stop_stack_size) + PAGE - 1) & ~(PAGE - 1);
ALIGN_TYPE  callback_size =  (((ALIGN_TYPE) preamble -> txm_module_preamble_callback_stack_size) + PAGE - 1) & ~(PAGE - 1);

    if ((window_count == 0) || (((ALIGN_TYPE) location) < window_base) ||
        (offset & (TXM_MODULE_WINDOW_SIZE - 1)) || ((offset / TXM_MODULE_WINDOW_SIZE) >= window_count))
        return(TXM_MODULE_ALIGNMENT_ERROR);
    if ((text | data | stack | callback) & (PAGE - 1))
        return(TXM_MODULE_ALIGNMENT_ERROR);

    /* One unmapped page has to follow each part. All values are below 2^33.  */
    if ((text == 0) || (text > code_size) ||
        (data < (((ALIGN_TYPE) code_size) + PAGE)) ||
        (stack < (data + data_size + PAGE)) ||
        (callback < (stack + stack_size + PAGE)) ||
        ((callback + callback_size + PAGE) > TXM_MODULE_WINDOW_SIZE))
        return(TXM_MODULE_INVALID);

    /* A root, and the two tables that lead to its window.  */
    if ((roots[(offset / TXM_MODULE_WINDOW_SIZE) + 1] != TX_NULL) || (tables_free < 3))
        return(TX_NO_MEMORY);
    return(TX_SUCCESS);
}


/* Map one part of a module: for itself as a user page, for all others not.  */
static VOID  map_part(UINT root, ALIGN_TYPE start, ALIGN_TYPE size, ULONG64 flags)
{
    size =  (size + PAGE - 1) & ~(PAGE - 1);
    map(0, start, start, size, flags, TX_FALSE, TX_FALSE);
    map(root, start, start, size, flags | PTE_U, TX_FALSE, TX_FALSE);
}

/* Called with interrupts disabled, after _txm_module_manager_mm_layout_check()
   accepted the module.  */
VOID  _txm_module_manager_mm_register_setup(TXM_MODULE_INSTANCE *module_instance)
{
TXM_MODULE_PREAMBLE *preamble =  module_instance -> txm_module_instance_preamble_ptr;
ALIGN_TYPE          start =      (ALIGN_TYPE) module_instance -> txm_module_instance_code_start;
ALIGN_TYPE          text =       preamble -> txm_module_preamble_text_size;
ALIGN_TYPE          data =       start + preamble -> txm_module_preamble_data_offset;
ALIGN_TYPE          stack =      start + preamble -> txm_module_preamble_stack_offset;
ALIGN_TYPE          callback =   start + preamble -> txm_module_preamble_callback_offset;
UINT                slot =       (UINT) ((start - window_base) / TXM_MODULE_WINDOW_SIZE);
UINT                root =       slot + 1;
ULONG               data_size =  preamble -> txm_module_preamble_data_size;
ULONG               code_size =  module_instance -> txm_module_instance_code_size;
UINT                i;

    /* The loader has read the preamble through the old mapping; from here on
       it is only read.  */
    roots[root] =  table_allocate(root);
    for (i = 0; i < ENTRIES; i++)
        roots[root] -> entry[i] =  roots[0] -> entry[i];

    map(0, start, start, TXM_MODULE_WINDOW_SIZE, 0, TX_FALSE, TX_FALSE);
    map(root, start, start, TXM_MODULE_WINDOW_SIZE, 0, TX_FALSE, TX_FALSE);
    map_part(root, start, text, PTE_R | PTE_X);
    if (code_size > text)
        map_part(root, start + text, code_size - text, PTE_R);
    map_part(root, data, data_size, PTE_R | PTE_W);
    map_part(root, stack, module_instance -> txm_module_instance_start_stop_stack_size, PTE_R | PTE_W);
    map_part(root, callback, module_instance -> txm_module_instance_callback_stack_size, PTE_R | PTE_W);

    module_instance -> txm_module_instance_slot =  slot;
    module_instance -> txm_module_instance_satp =  SATP_SV39 | (((ULONG64) roots[root]) >> 12) |
                                                   (_txm_module_manager_asid_enabled ? ((ULONG64) root << SATP_ASID_SHIFT) : 0);

    /* Point the instance at the window instead of the byte pool.  */
    module_instance -> txm_module_instance_data_start =                     (VOID *) data;
    module_instance -> txm_module_instance_data_end =                       (VOID *) (data + data_size - 1);
    module_instance -> txm_module_instance_data_size =                      data_size;
    module_instance -> txm_module_instance_module_data_base_address =       (VOID *) data;
    module_instance -> txm_module_instance_start_stop_stack_start_address = (VOID *) stack;
    module_instance -> txm_module_instance_start_stop_stack_end_address =
        (VOID *) (stack + module_instance -> txm_module_instance_start_stop_stack_size - 1);
    module_instance -> txm_module_instance_callback_stack_start_address =   (VOID *) callback;
    module_instance -> txm_module_instance_callback_stack_end_address =
        (VOID *) (callback + module_instance -> txm_module_instance_callback_stack_size - 1);

    /* This also ends what an earlier module of the slot left under its ASID.  */
    flush_all();
    __asm__ volatile("fence.i" ::: "memory");
}


/* Called by a resident thread with interrupts disabled, so the module's root
   is not loaded. The window becomes plain resident memory again.  */
VOID  _txm_module_manager_mm_register_clear(TXM_MODULE_INSTANCE *module_instance)
{
UINT        root =   module_instance -> txm_module_instance_slot + 1;
ALIGN_TYPE  start =  window_base + (module_instance -> txm_module_instance_slot * TXM_MODULE_WINDOW_SIZE);
UINT        i;

    roots[root] =  TX_NULL;
    for (i = 0; i < TXM_MODULE_PAGE_TABLES; i++)
    {
        if (table_owner[i] == root)
        {
            table_owner[i] =  FREE;
            tables_free++;
        }
    }
    map(0, start, start, TXM_MODULE_WINDOW_SIZE, PTE_R | PTE_W, TX_FALSE, TX_FALSE);
    flush_all();
}


/* Give a loaded module access to pages of one shared or device region. The
   range is page-aligned and does not wrap.  */
UINT  _txm_module_manager_mm_external_map(UINT slot, ALIGN_TYPE start, ALIGN_TYPE size, UINT attributes)
{
TX_INTERRUPT_SAVE_AREA
const TXM_MODULE_MANAGER_REGION *region;
UINT        i, type;
UINT        status =  TXM_MODULE_EXTERNAL_MEMORY_ENABLE_ERROR;

    for (i = 0; i < mm_region_count; i++)
    {
        region =  &mm_regions[i];
        type =    region -> txm_module_manager_region_type;
        if (((type == TXM_MODULE_REGION_SHARED) || (type == TXM_MODULE_REGION_DEVICE)) &&
            (start >= region -> txm_module_manager_region_start) &&
            (size <= region -> txm_module_manager_region_size) &&
            ((start - region -> txm_module_manager_region_start) <= (region -> txm_module_manager_region_size - size)))
            break;
    }
    if (i == mm_region_count)
        return(status);

    TX_DISABLE

    /* All or nothing: a table per 2 MiB and per 1 GiB touched is the most that
       this can need.  */
    if (tables_free >= ((size / LEVEL_SIZE(1)) + 2 + (size / LEVEL_SIZE(2)) + 2))
    {
        status =  map(slot + 1, start, start, size,
                      PTE_U | PTE_R | ((attributes & TXM_MMU_ATTRIBUTE_WRITE) ? PTE_W : 0),
                      type == TXM_MODULE_REGION_DEVICE, TX_FALSE);
        flush_all();
    }
    TX_RESTORE
    return(status);
}


/* Whether user mode could access the page of an address with a slot's root.  */
UINT  _txm_module_manager_mm_user_check(UINT slot, ALIGN_TYPE address, UINT write_request)
{
UINT    level;
ULONG64 need =  PTE_U | ((write_request == TXM_MODULE_MANAGER_ACCESS_WRITE) ? (PTE_R | PTE_W) : PTE_R);

    return(((lookup(slot + 1, address, &level) & need) == need) ? TX_TRUE : TX_FALSE);
}


/* Report every mapping, joining neighbours that differ only in the address.  */
VOID  _txm_module_manager_mm_dump(VOID (*emit)(UINT, ALIGN_TYPE, ALIGN_TYPE, ALIGN_TYPE, UINT, ULONG64))
{
ALIGN_TYPE  va, start, size;
ULONG64     pte, first;
UINT        root, level, first_level;

    for (root = 0; root <= TXM_MAXIMUM_MODULES; root++)
    {
        if (roots[root] == TX_NULL)
            continue;
        first =        0;
        first_level =  0;
        start =        0;
        size =         0;
        for (va = 0; va < (1UL << 38); )
        {
            if (!(roots[root] -> entry[INDEX(va, 2)] & PTE_V))
            {
                pte =    0;
                level =  2;
            }
            else
            {
                level =  0;
                pte =    lookup(root, va, &level);
                if ((pte == 0) && !(va & (LEVEL_SIZE(1) - 1)) &&
                    !(((table_t *) PTE_PA(roots[root] -> entry[INDEX(va, 2)])) -> entry[INDEX(va, 1)] & PTE_V))
                    level =  1;
            }
            if (size && ((pte == 0) || (level != first_level) || ((pte & ~PTE_PPN) != (first & ~PTE_PPN)) ||
                         (PTE_PA(pte) != (PTE_PA(first) + size))))
            {
                emit(root, start, PTE_PA(first), size, first_level, first);
                size =  0;
            }
            if (pte)
            {
                if (size == 0)
                {
                    first =        pte;
                    first_level =  level;
                    start =        va;
                }
                size +=  LEVEL_SIZE(level);
            }
            va +=  LEVEL_SIZE(level);
        }
        if (size)
            emit(root, start, PTE_PA(first), size, first_level, first);
    }
}
