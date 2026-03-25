# TCP

## Environment
Run the following commands to create the required enviroment.
``` bash
    git clone https://gitlab.com/qemu-project/qemu.git -b stable-8.2
    build_env QEMU_PATH=<QEMU repo>
```

## RISC-V VM
``` bash
    make run_vm
```

## GDB
Currently using the QEMU -s flag to open gdbserver on tcp:1234
``` bash
    # Make sure the bin/boot.dbg file is built
    make build
    make gdb
```

## TESTS
```
make run_vm CUSTOM_DELEG=true TEST_FILE=tests/deleg_test.c

make run_vm GUESTS=5 TEST_FILE=tests/aia_guest_test.c

make run_vm HARTS=N TEST_FILE=tests/multihart_test.c

make run_vm TEST_FILE=tests/eithreshold_test.c

make run_vm PRIO_INDEX="true" TEST_FILE=tests/msi_priority_test.c

make run_vm CUSTOM_DELEG="true" TEST_FILE=tests/msiaddrcfg_rw_test.c

make run_vm TEST_FILE=tests/raw_irq_test.c

make run_vm PRIV_DELEG="true" TEST_FILE=tests/priv_deleg_test.c

// For also testing with guest:

make run_vm PRIV_DELEG="true" GUESTS=5 TEST_FILE=tests/priv_deleg_test.c

make run_vm TEST_FILE=tests/same_eiid_test.c

make run_vm HARTS=5 CUSTOM_DELEG="true" TEST_FILE=tests/5harts_irq_deleg.c

make run_vm HARTS=10 PRIO_INDEX="true" DIRECT_MODE="true" TEST_FILE=tests/direct_mode_test.c"
```

### Configuration Flags
```
PRIV_DELEG = Delegates the SEI to HS trap handler. If GUESTS is also given then delegates VSEI to VS trap handler.

PRIO_INDEX = By default logger uses eiid's as hash to store data. This is efficient when retrieving data based on EIID.
             This behavior is changed to a buffer based ordering when PRIO_INDEX is set to true, which is helpful when
             we want interrupts to have time of arrival information as well.

CUSTOM_DELEG = By default APLIC uses the M_S domain configuration. CUSTOM DELEGATION sets it to a custom mode (defined in the make file).

HARTS: Number of harts used by the test

GUESTS: Number of VS guests in the current test
```
