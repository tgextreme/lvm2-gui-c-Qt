#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <check.h>
#include "pv_manager.h"

START_TEST(test_list_physical_volumes) {
    // Setup
    char **pv_list = NULL;
    int count = 0;

    // Execute
    count = list_physical_volumes(&pv_list);

    // Verify
    ck_assert_int_gt(count, 0);
    for (int i = 0; i < count; i++) {
        ck_assert_str_nonempty(pv_list[i]);
        free(pv_list[i]);
    }
    free(pv_list);
}

START_TEST(test_create_physical_volume) {
    const char *device = "/dev/sdb1";
    int result = create_physical_volume(device);

    // Verify
    ck_assert_int_eq(result, 0);
}

START_TEST(test_delete_physical_volume) {
    const char *device = "/dev/sdb1";
    int result = delete_physical_volume(device);

    // Verify
    ck_assert_int_eq(result, 0);
}

Suite *pv_manager_suite(void) {
    Suite *s;
    TCase *tc_core;

    s = suite_create("PVManager");
    tc_core = tcase_create("Core");

    tcase_add_test(tc_core, test_list_physical_volumes);
    tcase_add_test(tc_core, test_create_physical_volume);
    tcase_add_test(tc_core, test_delete_physical_volume);
    suite_add_tcase(s, tc_core);

    return s;
}

int main(void) {
    int number_failed;
    Suite *s;
    SRunner *sr;

    s = pv_manager_suite();
    sr = srunner_create(s);

    srunner_run_all(sr, CK_NORMAL);
    number_failed = srunner_ntests_failed(sr);
    srunner_free(sr);

    return (number_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}