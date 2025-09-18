#ifndef DISK_UTILS_H
#define DISK_UTILS_H

#include <QTableWidget>

void disk_utils_refresh_devices(QTableWidget *table);
char** disk_utils_get_available_devices(void);
void disk_utils_free_device_list(char **devices);

#endif // DISK_UTILS_H
