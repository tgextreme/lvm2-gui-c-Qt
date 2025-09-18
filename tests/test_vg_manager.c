#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vg_manager.h"

void test_create_volume_group() {
    // Test creating a volume group
    const char *vg_name = "test_vg";
    const char *pv_name = "/dev/sda1";
    
    int result = create_volume_group(vg_name, pv_name);
    if (result == 0) {
        printf("Volume group '%s' created successfully.\n", vg_name);
    } else {
        printf("Failed to create volume group '%s'.\n", vg_name);
    }
}

void test_list_volume_groups() {
    // Test listing volume groups
    printf("Listing volume groups:\n");
    list_volume_groups();
}

void test_delete_volume_group() {
    // Test deleting a volume group
    const char *vg_name = "test_vg";
    
    int result = delete_volume_group(vg_name);
    if (result == 0) {
        printf("Volume group '%s' deleted successfully.\n", vg_name);
    } else {
        printf("Failed to delete volume group '%s'.\n", vg_name);
    }
}

int main() {
    test_create_volume_group();
    test_list_volume_groups();
    test_delete_volume_group();
    
    return 0;
}