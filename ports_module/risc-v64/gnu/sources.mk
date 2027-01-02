# Copyright (c) 2026-present Eclipse ThreadX contributors
# SPDX-License-Identifier: MIT
#
# Portions of this file were generated with AI assistance.
#
# The ThreadX module manager and module library for the C906 in S-mode. Needs
# THREADX_ROOT. Builds on the sources.mk of the plain port's board support.
include $(THREADX_ROOT)/ports/risc-v64/gnu/example_build/milkv-duo256m/sources.mk

TXM_PORT_DIR  := $(THREADX_ROOT)/ports_module/risc-v64/gnu
TXM_BOARD_DIR := $(TXM_PORT_DIR)/example_build/milkv-duo256m
TXM_COMMON    := $(THREADX_ROOT)/common_modules

# The module port's tx_port.h has to be found before the plain one.
TXM_INC := -I$(TXM_PORT_DIR)/inc -I$(TXM_COMMON)/inc -I$(TXM_COMMON)/module_manager/inc $(TX_INC)
TXM_HDRS := $(TX_HDRS) $(wildcard $(TXM_PORT_DIR)/inc/*.h $(TXM_COMMON)/inc/*.h \
            $(TXM_COMMON)/module_manager/inc/*.h)

# What replaces files of the plain port, and which:
#   tx_thread_context_restore.S               the same name
#   tx_thread_schedule.S                      the same name
#   txm_module_manager_thread_stack_build.c   tx_thread_stack_build.S
#   txm_module_manager_trap.S and the board's
#   tx_initialize_low_level.S                 the board's tx_initialize_low_level.S
TXM_REPLACED := \
    $(TX_PORT_DIR)/src/tx_thread_context_restore.S \
    $(TX_PORT_DIR)/src/tx_thread_schedule.S \
    $(TX_PORT_DIR)/src/tx_thread_stack_build.S \
    $(TX_BOARD_DIR)/tx_initialize_low_level.S

TXM_PORT_SRCS := $(addprefix $(TXM_PORT_DIR)/module_manager/src/, \
    tx_thread_context_restore.S \
    tx_thread_schedule.S \
    txm_module_manager_alignment_adjust.c \
    txm_module_manager_external_memory_enable.c \
    txm_module_manager_inside_data_check.c \
    txm_module_manager_memory_fault_handler.c \
    txm_module_manager_mm_initialize.c \
    txm_module_manager_thread_stack_build.c \
    txm_module_manager_trap.S)

# The resident defines _txm_module_manager_application_request() itself.
TXM_MANAGER_SRCS := $(filter-out %/txm_module_manager_application_request.c, \
    $(wildcard $(TXM_COMMON)/module_manager/src/*.c))

TXM_KERNEL_SRCS := $(filter-out $(TXM_REPLACED),$(TX_SRCS)) $(TXM_MANAGER_SRCS) $(TXM_PORT_SRCS)
TXM_BOARD_SRCS  := $(filter-out $(TXM_REPLACED),$(TX_BOARD_SRCS)) $(TXM_BOARD_DIR)/tx_initialize_low_level.S

# The trace points of a resident, besides TX_TRACE_*: the dispatcher of the
# requests and what it checks their arguments with. Where marks are in a module, it
# has to read cycle: the Makefile adds TXM_USER_COUNTERS.
TXM_TRACE_CHECKS  := _txm_module_manager_param_check_typed_object_for_use \
                     _txm_module_manager_inside_data_check
TXM_TRACE_CFLAGS  := $(TX_TRACE_CFLAGS) -DTM_TRACE_MODULES
TXM_TRACE_LDFLAGS := $(TX_TRACE_LDFLAGS) $(addprefix -Wl$(TX_COMMA)--wrap=, \
                     _txm_module_manager_kernel_dispatch $(TXM_TRACE_CHECKS))

# What a module links, with -DTXM_MODULE= (the library defines it so too).
TXM_MODULE_SRCS := $(wildcard $(TXM_COMMON)/module_lib/src/*.c) \
    $(TXM_PORT_DIR)/module_lib/src/txm_module_preamble.S \
    $(TXM_PORT_DIR)/module_lib/src/txm_module_thread_shell_entry.c \
    $(TX_BOARD_DIR)/libc.c

TXM_CFLAGS := $(TX_CFLAGS)
# MODULE_SLOT picks the window; see module.ld.
TXM_MODULE_LDFLAGS := $(TX_ARCH_FLAGS) -nostdlib -static -Wl,--no-relax -Wl,--build-id=none \
    -Wl,-z,noexecstack -T $(TXM_BOARD_DIR)/module.ld
