The metric fixtures of the RTMux latency project (task I0). Each `.c` file is one
image, named after its mode, and measures one metric: `m2_gpio.c` to `m7_spin.c`,
and `cache-probe.c`. `record.c` holds what they share: the sample records and
their output, the L1 load and the PMU event.

    make -C fixtures BUILD=/tmp/fx BOARD=virt      # QEMU virt, correctness only
    ../build.sh --config TX --wiring wiring.tsv --out <dir>   # with the tests

    ../build.sh --config TX --virt --trace --out <dir>

With `--trace` M2 to M5 and M7 also record what the kernel does in the sampled
rounds, for task L: `operation.h` has the marks, and RTMux's
`docs/wcet/trace-format.md` the format. These images report `config=TX+t` or
`TXM+t`, take `--sample-every=<n>` and `--trace-ops=<n>`, and are not for results.

The comment on top of each file says what its stamps are.

On TXM the measured threads are a module: see `fixtures/` in the example of
`ports_module/risc-v64/gnu`, which has M2 to M7 and shares `record.c` and `gap.h`.
