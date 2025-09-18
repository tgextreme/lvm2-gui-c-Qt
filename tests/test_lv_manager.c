#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lv_manager.h"

void test_create_logical_volume() {
    // Test creating a logical volume
    const char *lv_name = "test_lv";
    const char *vg_name = "test_vg";
    int size = 10; // Size in GB

    int result = create_logical_volume(lv_name, vg_name, size);
    if (result == 0) {
        printf("Logical volume '%s' created successfully in volume group '%s'.\n", lv_name, vg_name);
    } else {
        printf("Failed to create logical volume '%s'. Error code: %d\n", lv_name, result);
    }
}

void test_delete_logical_volume() {
    // Test deleting a logical volume
    const char *lv_name = "test_lv";
    const char *vg_name = "test_vg";

    int result = delete_logical_volume(lv_name, vg_name);
    if (result == 0) {
        printf("Logical volume '%s' deleted successfully from volume group '%s'.\n", lv_name, vg_name);
    } else {
        printf("Failed to delete logical volume '%s'. Error code: %d\n", lv_name, result);
    }
}

void test_list_logical_volumes() {
    // Test listing logical volumes
    printf("Listing logical volumes:\n");
    list_logical_volumes();
}

int main() {
    test_create_logical_volume();
    test_delete_logical_volume();
    test_list_logical_volumes();

    return 0;
}