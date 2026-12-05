/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: test_main.c
 * Description: Entry point: runs all host test suites, exits non-zero on
 *              any failure (CI gate).
 *-----------------------------------------------------------------------------
 */

#include <stdio.h>

int run_uds_tests(void);
int run_cantp_tests(void);

int main(void)
{
    int failures = run_uds_tests();
    failures += run_cantp_tests();
    printf(failures == 0 ? "\nALL TESTS PASSED\n" : "\nTESTS FAILED\n");
    return (failures == 0) ? 0 : 1;
}
