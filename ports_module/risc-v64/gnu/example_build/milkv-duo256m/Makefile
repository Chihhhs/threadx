# Copyright (c) 2026-present Eclipse ThreadX contributors
# SPDX-License-Identifier: MIT
#
# Portions of this file were generated with AI assistance.
#
# The module manager's resident for the Milk-V Duo 256M, or for QEMU virt with
# BOARD=virt.
#   make tests                  txm-tests: modes txm-context and txm-protection
#   make tm TM_MODULES=<dir>    tm-all: the Thread-Metric modules of
#                               thread-metric-benchmark built with CFG=TXM
#   make reach TM_MODULES=<dir> txm-reach: what those modules can reach; it loads
#                               them and runs none, and is never measured
#   make fixtures               m2-gpio, m3-wake, m4-ipc, m5-sem, m6-pmu, m7-spin:
#                               metrics M2 to M7 with their threads in modules,
#                               an image each
#   make trace-tests TRACE=1 TM_ROOT=<dir>
#                               trace-tests: mode trace-requests, what the traced
#                               images have to refuse a module; never measured
#   BUILD      where to build
#   TRACE=1    tm, fixtures and trace-tests with the trace points of the decomposition, tm for
#              modules built with TRACE=1 and fixtures without M6; TM_ROOT is
#              the Thread-Metric tree. Not for the tests
#   TRAP_STAMP=1   the tests with the trap entry of the fixtures
#   WIRING_H   the pins of the GPIO loopback; UNWIRED=1 only checks the build
CROSS_COMPILE ?= riscv-none-elf-
BUILD ?= build
BOARD ?= milkv
THREADX_ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../../../../..)
include $(THREADX_ROOT)/ports_module/risc-v64/gnu/sources.mk

.DEFAULT_GOAL := tests
.DELETE_ON_ERROR:
.SECONDARY:
.PHONY: tests trace-tests tm reach fixtures clean

CC      := $(CROSS_COMPILE)gcc
OBJCOPY := $(CROSS_COMPILE)objcopy
D       := $(TXM_BOARD_DIR)
F       := $(TX_BOARD_DIR)/fixtures
TX_BUILD_ID ?= $(shell git -C $(THREADX_ROOT) describe --always --dirty --abbrev=12 --exclude='*')

COMMON := -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -O2 $(TXM_CFLAGS) \
          -DTX_TIMER_TICKS_PER_SECOND=1000 -I$(D)
ifeq ($(BOARD),virt)
  COMMON += -DTX_BOARD_VIRT
else
  COMMON += -DTXM_MODULE_THEAD_MAE
  ifeq ($(UNWIRED),1)
    COMMON += -DTX_UNWIRED
  else ifneq ($(WIRING_H),)
    COMMON += -I$(dir $(WIRING_H))
  endif
endif
RESIDENT := $(COMMON) -DTX_MODE=\"any\" -DTX_CONFIG_NAME=\"TXM$(if $(filter 1,$(TRACE)),+t)\" -DTX_BUILD_ID=\"$(TX_BUILD_ID)\" \
            -DTX_DEVICE_ALIAS=0x2000000000UL $(TXM_INC)
MODULE   := $(COMMON) -DTXM_MODULE= $(TXM_INC)
ifeq ($(TRAP_STAMP),1)
  RESIDENT += -DTX_TRAP_STAMP -DTXM_USER_COUNTERS=7
endif
RESIDENT_LD := $(filter-out -T $(TX_BOARD_DIR)/link.ld,$(TX_LDFLAGS)) -Wl,-z,noexecstack -T $(D)/resident.ld
ifeq ($(TRACE),1)
  RESIDENT    += -DTM_TRACE $(TXM_TRACE_CFLAGS) -I$(TM_ROOT)/ports/common/c906
  RESIDENT_LD += $(TXM_TRACE_LDFLAGS)
  # The modules of the fixtures; those of the tests come from TM_ROOT. The trace
  # adds to TX_THREAD, whose size the resident checks.
  MODULE      += $(TX_TRACE_CFLAGS) $(TX_TRACE_FIXTURE_CFLAGS)
endif
# tm-all: with the trace its modules read cycle.
TM_RESIDENT := $(RESIDENT)$(if $(filter 1,$(TRACE)), -DTXM_USER_COUNTERS=3)

# Rebuild when the flags change.
STAMP := $(BUILD)/.flags
$(shell mkdir -p $(BUILD)/r $(BUILD)/t $(BUILD)/m $(BUILD)/m2 $(BUILD)/m3 $(BUILD)/m4 $(BUILD)/m5 $(BUILD)/m6 $(BUILD)/m7 $(BUILD)/module $(BUILD)/reach; \
    echo '$(CC) $(RESIDENT)' | cmp -s - $(STAMP) || echo '$(CC) $(RESIDENT)' >$(STAMP))

DEPS := $(STAMP) $(TXM_HDRS) $(WIRING_H) $(wildcard $(D)/*.h $(D)/tests/*.h $(D)/fixtures/*.h $(D)/*.ld $(F)/*.h) \
        $(TXM_PORT_DIR)/sources.mk $(D)/Makefile
ifeq ($(TRACE),1)
  DEPS += $(TX_TRACE_HDRS) $(TX_TRACE_FIXTURE_HDRS)
endif

# 1: object directory, 2: flags, 3: source
define object
$(BUILD)/$(1)/$(basename $(notdir $(3))).o: $(3) $(DEPS)
	$$(CC) $(2) -c -o $$@ $$<
endef
objects = $(patsubst %,$(BUILD)/$(1)/%.o,$(basename $(notdir $(2))))

R_SRCS := $(TXM_KERNEL_SRCS) $(TXM_BOARD_SRCS)
ifeq ($(TRACE),1)
  ifneq ($(filter-out tm fixtures trace-tests clean,$(or $(MAKECMDGOALS),tests)),)
    $(error TRACE=1 is for the targets tm, fixtures and trace-tests)
  endif
  R_SRCS += $(TX_TRACE_SRCS) $(D)/trace-requests.c
endif
$(foreach s,$(R_SRCS),$(eval $(call object,r,$(TM_RESIDENT),$(s))))
$(foreach s,$(TXM_MODULE_SRCS),$(eval $(call object,m,$(MODULE),$(s))))
$(BUILD)/r/resident.o: $(D)/resident.c $(DEPS)
	$(CC) $(TM_RESIDENT) -c -o $@ $<

# module_images[] of resident.h: name, start and end of the image, window.
images = { echo '.section .rodata'; echo '.global module_images, module_image_count'; echo '.balign 8'; \
    echo 'module_images:'; i=0; for f in $(1); do i=$$((i+1)); \
        case $$f in *.1.bin | *fault-probe.bin) w=1 ;; *) w=0 ;; esac; echo ".dword n$$i, s$$i, e$$i, $$w"; done; \
    echo "module_image_count: .dword $$i"; i=0; for f in $(1); do i=$$((i+1)); \
        echo "n$$i: .asciz \"$$(basename $$f .bin | sed s/^tm_/tm-/)\""; echo '.balign 16'; \
        echo "s$$i: .incbin \"$$f\""; echo "e$$i:"; done; } >$@

# The tests: storm.c takes the place of trap.c.
T_FLAGS := $(RESIDENT) -DTXM_TESTS -I$(D)/tests
T_SRCS  := $(D)/resident.c $(D)/reach.c $(addprefix $(D)/tests/,run.c storm.c txm-context.c txm-fault.c txm-parameters.c)
$(foreach s,$(T_SRCS),$(eval $(call object,t,$(T_FLAGS),$(s))))
$(foreach s,$(addprefix $(D)/tests/,module-common.c regs.S txm-context.c txm-fault.c txm-parameters.c fault-probe.c),\
    $(eval $(call object,m,$(MODULE) -I$(D)/tests,$(s))))

# 1: name, 2: test, 3: window
define module
$(BUILD)/$(1).elf: $(call objects,m,$(TXM_MODULE_SRCS) $(D)/tests/module-common.c $(D)/tests/regs.S $(D)/tests/$(2).c)
	$$(CC) -Wl,--defsym=MODULE_SLOT=$(3) $(TXM_MODULE_LDFLAGS) -Wl,-Map,$$@.map -o $$@ $$^ -lgcc
endef
$(eval $(call module,txm-context.0,txm-context,0))
$(eval $(call module,txm-context.1,txm-context,1))
$(eval $(call module,txm-fault,txm-fault,0))
$(eval $(call module,txm-parameters,txm-parameters,0))
$(eval $(call module,fault-probe,fault-probe,1))
TEST_MODULES := $(patsubst %,$(BUILD)/%.bin,txm-context.0 txm-context.1 txm-fault txm-parameters fault-probe)

$(BUILD)/%.bin: $(BUILD)/%.elf
	$(OBJCOPY) -O binary $< $@
$(BUILD)/t/images.S: $(TEST_MODULES)
	@$(call images,$(abspath $(TEST_MODULES)))
$(BUILD)/t/images.o: $(BUILD)/t/images.S
	$(CC) $(T_FLAGS) -c -o $@ $<
$(BUILD)/txm-tests.elf: $(call objects,r,$(filter-out %/trap.c,$(R_SRCS))) $(call objects,t,$(T_SRCS)) $(BUILD)/t/images.o
	$(CC) $(RESIDENT_LD) -Wl,-Map,$@.map -o $@ $^ -lgcc
tests: $(BUILD)/txm-tests.bin

TM_BINS := $(sort $(wildcard $(TM_MODULES)/tm_*.bin))
$(BUILD)/r/images.S: $(TM_BINS) $(STAMP)
	@[ $(words $(TM_BINS)) -eq 10 ] || { echo "TM_MODULES=$(TM_MODULES) needs the 10 Thread-Metric modules"; exit 1; }
	@$(call images,$(abspath $(TM_BINS)))
$(BUILD)/r/images.o: $(BUILD)/r/images.S
	$(CC) $(TM_RESIDENT) -c -o $@ $<
$(BUILD)/tm-all.elf: $(call objects,r,$(R_SRCS)) $(BUILD)/r/resident.o $(BUILD)/r/images.o
	$(CC) $(RESIDENT_LD) -Wl,-Map,$@.map -o $@ $^ -lgcc
tm: $(BUILD)/tm-all.bin

# The same modules in a resident that loads them and prints what they can reach.
$(foreach s,$(D)/resident.c $(D)/reach.c,$(eval $(call object,reach,$(RESIDENT) -DTXM_REACH,$(s))))
$(BUILD)/txm-reach.elf: $(call objects,r,$(R_SRCS)) $(call objects,reach,resident.c reach.c) $(BUILD)/r/images.o
	$(CC) $(RESIDENT_LD) -Wl,-Map,$@.map -o $@ $^ -lgcc
reach: $(BUILD)/txm-reach.bin

# The resident of tm-all with one module, which makes bad trace requests.
ifeq ($(TRACE),1)
$(eval $(call object,m,$(MODULE) -I$(TM_ROOT)/ports/common/c906,$(D)/tests/trace-requests.c))
$(BUILD)/trace-requests.elf: $(call objects,m,$(TXM_MODULE_SRCS) $(D)/tests/trace-requests.c)
	$(CC) -Wl,--defsym=MODULE_SLOT=0 $(TXM_MODULE_LDFLAGS) -Wl,-Map,$@.map -o $@ $^ -lgcc
$(BUILD)/q/images.S: $(BUILD)/trace-requests.bin
	@mkdir -p $(@D)
	@$(call images,$(abspath $(BUILD)/trace-requests.bin))
$(BUILD)/q/images.o: $(BUILD)/q/images.S
	$(CC) $(TM_RESIDENT) -c -o $@ $<
$(BUILD)/trace-tests.elf: $(call objects,r,$(R_SRCS)) $(BUILD)/r/resident.o $(BUILD)/q/images.o
	$(CC) $(RESIDENT_LD) -Wl,-Map,$@.map -o $@ $^ -lgcc
trace-tests: $(BUILD)/trace-tests.bin
else
trace-tests:
	$(error trace-tests needs TRACE=1)
endif

# The metric fixtures. Each has a resident of its own; only those of M2 and M7
# have the trap stamps, which no other image may pay for. TXM_USER_COUNTERS is
# what a module may read, by default time alone: M2 stamps with cycle and counts
# instret, M4 and M5 stamp with cycle. record.c is the plain fixtures'.
F_FLAGS := $(RESIDENT) -DTXM_FIXTURE -DREC_ONLY -I$(F)

# What traced fixtures add: to a module with marks, and to M7, whose marks are in
# the resident. counters: what the modules may read then, and otherwise.
ifeq ($(TRACE),1)
  F_FLAGS  += -I$(TM_ROOT)/include -DTM_OPERATION_WARMUP=1000 -DTM_TEST_DURATION=1 -DTM_TEST_CYCLES=1
  MARKS    := $(TX_TRACE_FIXTURE_SRCS) $(TM_ROOT)/ports/threadx/module-c906/tm-trace-request.c \
              $(D)/fixtures/operation_module.c
  M7_MARKS := $(TX_TRACE_FIXTURE_SRCS) $(F)/operation.c
  counters := -DTXM_USER_COUNTERS=3
  $(foreach s,$(MARKS),$(eval $(call object,m,$(MODULE),$(s))))
endif

# 1: source, 2: name, which images above turns into the window, 3: window,
# 4: more sources, compiled below
define fixture_module
$(eval $(call object,m,$(MODULE) -I$(F),$(D)/fixtures/$(1).c))
$(BUILD)/module/$(2).elf: $(call objects,m,$(TXM_MODULE_SRCS) $(4) $(D)/fixtures/$(1).c)
	$$(CC) -Wl,--defsym=MODULE_SLOT=$(3) $(TXM_MODULE_LDFLAGS) -Wl,-Map,$$@.map -o $$@ $$^ -lgcc
endef
$(eval $(call object,m,$(MODULE) -I$(F),$(TX_BOARD_DIR)/gpio.c))
$(eval $(call fixture_module,m2_module,m2-gpio,0,$(TX_BOARD_DIR)/gpio.c $(MARKS)))
$(eval $(call fixture_module,m3_module,m3-wake,0,$(MARKS)))
$(eval $(call fixture_module,m4_client,m4-ipc,0,$(MARKS)))
$(eval $(call fixture_module,m4_server,m4-ipc.1,1,))
$(eval $(call fixture_module,m5_module,m5-sem,0,$(MARKS)))
$(eval $(call fixture_module,m6_module,m6-pmu,0,$(TX_BOARD_DIR)/gpio.c))
$(eval $(call fixture_module,m7_module,m7-spin,0,))

# 1: resident's source and object directory, 2: name, 3: more flags of the
# resident, 4: modules, 5: more sources of the resident
define fixture
$(foreach s,$(R_SRCS) $(D)/resident.c $(F)/record.c $(D)/fixtures/$(1)_resident.c $(5),\
    $(eval $(call object,$(1),$(F_FLAGS) $(3),$(s))))
$(BUILD)/$(1)/images.S: $(patsubst %,$(BUILD)/module/%.bin,$(4))
	@$$(call images,$$(abspath $$^))
$(BUILD)/$(1)/images.o: $(BUILD)/$(1)/images.S
	$$(CC) $(F_FLAGS) $(3) -c -o $$@ $$<
$(BUILD)/$(2).elf: $(call objects,$(1),$(R_SRCS) $(D)/resident.c $(F)/record.c $(D)/fixtures/$(1)_resident.c $(5)) $(BUILD)/$(1)/images.o
	$$(CC) $(RESIDENT_LD) -Wl,-Map,$$@.map -o $$@ $$^ -lgcc
fixtures: $(BUILD)/$(2).bin
endef
$(eval $(call fixture,m2,m2-gpio,-DTX_TRAP_STAMP -DTXM_USER_COUNTERS=7,m2-gpio))
$(eval $(call fixture,m3,m3-wake,$(counters),m3-wake))
$(eval $(call fixture,m4,m4-ipc,-DTXM_USER_COUNTERS=3$(if $(MARKS), -DTXM_TRACE_SHARED),m4-ipc m4-ipc.1))
$(eval $(call fixture,m5,m5-sem,-DTXM_USER_COUNTERS=3,m5-sem))
ifneq ($(TRACE),1)
$(eval $(call fixture,m6,m6-pmu,,m6-pmu))
endif
$(eval $(call fixture,m7,m7-spin,-DTX_TRAP_STAMP,m7-spin,$(M7_MARKS)))

clean:
	rm -rf $(BUILD)
