# Copyright (c) 2026-present Eclipse ThreadX contributors
# SPDX-License-Identifier: MIT
#
# Portions of this file were generated with AI assistance.
#
# The measurement fixtures, one raw image each, named after its mode.
#   make -C fixtures BUILD=<dir> [CFG=TX|TX100|TXnc] [BOARD=virt]
#        [WIRING_H=<file> | UNWIRED=1] [TRACE=1 TM_ROOT=<Thread-Metric tree>]
# TRACE=1, with CFG=TX, adds the trace points of task L to M2 to M5 and M7.
CROSS_COMPILE ?= riscv-none-elf-
BUILD ?= build
BOARD ?= milkv
CFG   ?= TX
THREADX_ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../../../../../..)
include $(THREADX_ROOT)/ports/risc-v64/gnu/example_build/milkv-duo256m/sources.mk

.DEFAULT_GOAL := all
.DELETE_ON_ERROR:
.SECONDARY:
.PHONY: all clean

CC      := $(CROSS_COMPILE)gcc
OBJCOPY := $(CROSS_COMPILE)objcopy
F       := $(TX_BOARD_DIR)/fixtures
TX_BUILD_ID ?= $(shell git -C $(THREADX_ROOT) describe --always --dirty --abbrev=12 --exclude='*')

FLAGS := -O2 -Wall -Wextra $(TX_CFLAGS) $(TX_INC) \
         -DTX_TIMER_TICKS_PER_SECOND=$(if $(filter TX100,$(CFG)),100,1000) \
         -DTX_CONFIG_NAME=\"$(CFG)$(if $(filter 1,$(TRACE)),+t)\" -DTX_BUILD_ID=\"$(TX_BUILD_ID)\"
ifeq ($(CFG),TXnc)
  FLAGS += -DTX_DISABLE_ERROR_CHECKING
endif
ifeq ($(BOARD),virt)
  FLAGS += -DTX_BOARD_VIRT
else ifeq ($(UNWIRED),1)
  FLAGS += -DTX_UNWIRED
else ifneq ($(WIRING_H),)
  FLAGS += -I$(dir $(WIRING_H))
endif
ifeq ($(TRACE),1)
  ifneq ($(CFG),TX)
    $(error TRACE=1 needs CFG=TX, not $(CFG))
  endif
  FLAGS      += $(TX_TRACE_CFLAGS) $(TX_TRACE_FIXTURE_CFLAGS)
  TX_LDFLAGS += $(TX_TRACE_LDFLAGS)
  TRACE_SRCS := $(TX_TRACE_SRCS) $(TX_TRACE_FIXTURE_SRCS) $(F)/operation.c
  TRACE_HDRS := $(TX_TRACE_HDRS) $(TX_TRACE_FIXTURE_HDRS)
endif

# Rebuild when the flags change.
STAMP := $(BUILD)/.flags
$(shell mkdir -p $(BUILD)/plain $(BUILD)/stamp; \
    echo '$(CC) $(FLAGS)' | cmp -s - $(STAMP) || echo '$(CC) $(FLAGS)' >$(STAMP))
DEPS := $(STAMP) $(TX_HDRS) $(WIRING_H) $(F)/record.h $(F)/m3_wake.h $(F)/operation.h $(F)/Makefile \
        $(TX_BOARD_DIR)/sources.mk $(TRACE_HDRS)

# board.c names the mode, so it is compiled once per image. The rest is built
# with and without the trap stamps, which only M2 and M7 may pay for.
SRCS := $(TX_SRCS) $(filter-out %/board.c,$(TX_BOARD_SRCS)) $(F)/record.c $(TRACE_SRCS)
define object
$(BUILD)/$(1)/$(basename $(notdir $(3))).o: $(3) $(DEPS)
	$$(CC) $(FLAGS) $(2) -c -o $$@ $$<
endef
$(foreach s,$(SRCS),$(eval $(call object,plain,,$(s))))
$(foreach s,$(SRCS),$(eval $(call object,stamp,-DTX_TRAP_STAMP,$(s))))
objects = $(patsubst %,$(BUILD)/$(1)/%.o,$(basename $(notdir $(SRCS))))

# 1: mode, 2: plain or stamp, 3: sources
define image
$(BUILD)/$(1).elf: $(3) $(TX_BOARD_DIR)/board.c $(call objects,$(2)) $(DEPS)
	$$(CC) $(FLAGS) $(if $(filter stamp,$(2)),-DTX_TRAP_STAMP) -DTX_MODE=\"$(1)\" $(TX_LDFLAGS) \
	    -Wl,-z,noexecstack -Wl,-Map,$$@.map -o $$@ $(3) $(TX_BOARD_DIR)/board.c $(call objects,$(2)) -lgcc
$(BUILD)/$(1).bin: $(BUILD)/$(1).elf
	$$(OBJCOPY) -O binary $$< $$@
IMAGES += $(BUILD)/$(1).bin
endef
ifneq ($(CFG),TX100)
$(eval $(call image,m2-gpio,stamp,$(F)/m2_gpio.c))
$(eval $(call image,m3-wake,plain,$(F)/m3_wake.c))
$(eval $(call image,m4-ipc,plain,$(F)/m4_ipc.c))
$(eval $(call image,m5-sem,plain,$(F)/m5_sem.c))
ifneq ($(TRACE),1)
$(eval $(call image,m6-pmu,plain,$(F)/m6_pmu.c))
$(eval $(call image,cache-probe,plain,$(F)/cache-probe.c $(F)/cache-chase.S))
endif
endif
$(eval $(call image,m7-spin,stamp,$(F)/m7_spin.c))
all: $(IMAGES)

clean:
	rm -rf $(BUILD)
