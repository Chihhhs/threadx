# The ThreadX kernel, S-mode RISC-V port and Duo 256M board files, for the
# builds that include this. Needs THREADX_ROOT.
TX_PORT_DIR  := $(THREADX_ROOT)/ports/risc-v64/gnu
TX_BOARD_DIR := $(TX_PORT_DIR)/example_build/milkv-duo256m

TX_INC  := -I$(TX_BOARD_DIR)/libc -I$(TX_BOARD_DIR) \
           -I$(THREADX_ROOT)/common/inc -I$(TX_PORT_DIR)/inc
# The board has its own tx_initialize_low_level.S.
TX_SRCS := $(wildcard $(THREADX_ROOT)/common/src/*.c) \
           $(filter-out %/tx_initialize_low_level.S,$(wildcard $(TX_PORT_DIR)/src/*.S))
TX_BOARD_SRCS := $(filter-out %/tm-trace.c,$(wildcard $(TX_BOARD_DIR)/*.c $(TX_BOARD_DIR)/*.S))
TX_HDRS := $(wildcard $(TX_BOARD_DIR)/*.h $(TX_BOARD_DIR)/libc/*.h \
           $(THREADX_ROOT)/common/inc/*.h $(TX_PORT_DIR)/inc/*.h)

# The flags of RTMux's user programs (rtmux/mk/toolchain.mk ARCH_FLAGS).
TX_ARCH_FLAGS := -march=rv64g -mabi=lp64d -mcmodel=medany -mno-relax -mno-strict-align
TX_CFLAGS     := $(TX_ARCH_FLAGS) -ffreestanding -fno-common -DTX_RISCV_SMODE
TX_LDFLAGS    := $(TX_ARCH_FLAGS) -nostdlib -static -Wl,--no-relax -Wl,--build-id=none \
                 -T $(TX_BOARD_DIR)/link.ld

# The trace points of tm-trace.c, for a build that asks for them and defines
# TM_TRACE; the module manager's sources.mk adds its own. The hooks of the
# scheduler and the context save are ThreadX's own; the calls of the tests are caught by the linker, so the tests
# pay for no check and the port for no wrapper when the trace is off.
TX_TRACE_SRCS     := $(TX_BOARD_DIR)/tm-trace.c
TX_TRACE_HDRS     := $(TX_BOARD_DIR)/trace/tx_user.h
TX_TRACE_CFLAGS   := -I$(TX_BOARD_DIR)/trace -DTX_INCLUDE_USER_DEFINE_FILE \
                     -DTX_ENABLE_EXECUTION_CHANGE_NOTIFY
TX_TRACE_SERVICES := _txe_thread_resume _txe_thread_suspend _txe_thread_relinquish \
                     _tx_thread_sleep _txe_queue_send _txe_queue_receive \
                     _txe_semaphore_get _txe_semaphore_put _txe_block_allocate \
                     _txe_block_release
# What a traced fixture takes from the Thread-Metric tree besides, TM_ROOT. Its
# rounds are warm after as many as it drops from its samples (REC_WARMUP).
TX_TRACE_FIXTURE_CFLAGS := -DTM_TRACE -I$(TM_ROOT)/ports/common/c906 -I$(TM_ROOT)/include \
                     -DTM_OPERATION_WARMUP=1000 -DTM_TEST_DURATION=1 -DTM_TEST_CYCLES=1
TX_TRACE_FIXTURE_SRCS := $(TM_ROOT)/ports/common/c906/tm-operation.c $(TM_ROOT)/src/tm_report.c
TX_TRACE_FIXTURE_HDRS := $(TM_ROOT)/ports/common/c906/tm-operation.h $(TM_ROOT)/include/tm_api.h
TX_COMMA          := ,
TX_TRACE_LDFLAGS  := $(addprefix -Wl$(TX_COMMA)--wrap=,$(TX_TRACE_SERVICES))
