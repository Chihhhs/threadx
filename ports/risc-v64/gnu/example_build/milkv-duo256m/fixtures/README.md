The metric fixtures of the RTMux latency project (task I0). Each `.c` file is one
image, named after its mode, and measures one metric: `m2_gpio.c` to `m7_spin.c`,
and `cache-probe.c`. `record.c` holds what they share: the sample records and
their output, the L1 load and the PMU event.

    make -C fixtures BUILD=/tmp/fx BOARD=virt      # QEMU virt, correctness only
    ../build.sh --config TX --wiring wiring.tsv --out <dir>   # with the tests

The comment on top of each file says what its stamps are.

On TXM the measured threads are a module: see `fixtures/` in the example of
`ports_module/risc-v64/gnu`, which has M2 to M5 and M7 so far and shares `record.c` and `gap.h`.
