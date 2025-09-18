#ifndef PV_MANAGER_H
#define PV_MANAGER_H

#include <QTableWidget>

void pv_manager_create_pv(const char *device, int size);
void pv_manager_remove_pv(const char *pv_name);
void pv_manager_refresh_list(QTableWidget *table);

#endif // PV_MANAGER_H
