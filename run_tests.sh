#!/bin/env bash

# Exit immediately if a command exits with a non-zero status
set -e

echo "Cleaning build directory..."
make -is clean

echo "Starting QEMU implementation review tests/aplic..."

# 1. Custom Delegation Test
echo "===== TEST 1 ====="
make run_vm CUSTOM_DELEG=true TEST_FILE=tests/aplic/deleg_test.c
make -is clean

# 2. AIA Guest Test (5 Guests)
echo "===== TEST 2 ====="
make run_vm GUESTS=5 TEST_FILE=tests/aplic/aia_guest_test.c
make -is clean

# 3. Multihart Test (Note: Replace N with desired number, using 4 as a default)
echo "===== TEST 3 ====="
make run_vm HARTS=4 TEST_FILE=tests/aplic/multihart_test.c
make -is clean

# 4. Interrupt Threshold Test
echo "===== TEST 4 ====="
make run_vm TEST_FILE=tests/aplic/eithreshold_test.c
make -is clean

# 5. MSI Priority Test
echo "===== TEST 5 ====="
make run_vm PRIO_INDEX="true" TEST_FILE=tests/aplic/msi_priority_test.c
make -is clean

# 6. MSI Address Config RW Test
echo "===== TEST 6 ====="
make run_vm CUSTOM_DELEG="true" TEST_FILE=tests/aplic/msiaddrcfg_rw_test.c
make -is clean

# 7. Raw IRQ Test
echo "===== TEST 7 ====="
make run_vm TEST_FILE=tests/aplic/raw_irq_test.c
make -is clean

# 8. Privilege Delegation Test
echo "===== TEST 8 ====="
make run_vm PRIV_DELEG="true" GUESTS=5 TEST_FILE=tests/aplic/priv_deleg_test.c
make -is clean

# 9. Same EIID Parallel Trap Test
# Ensures IMSICs sent in parallel with same EIID only invoke handler once
echo "===== TEST 9 ====="
make run_vm TEST_FILE=tests/aplic/same_eiid_test.c
make -is clean

# 10. 5-Hart IRQ Delegation
echo "===== TEST 10 ====="
make run_vm HARTS=5 CUSTOM_DELEG="true" TEST_FILE=tests/aplic/5harts_irq_deleg.c
make -is clean

# 11. Direct Mode Test (10 Harts)
echo "===== TEST 11 ====="
make run_vm HARTS=10 PRIO_INDEX="true" DIRECT_MODE="true" TEST_FILE=tests/aplic/direct_mode_test.c

echo "All tests/aplic completed successfully."
