#ifndef VG_MANAGER_H
#define VG_MANAGER_H

#include <QTableWidget>

void vg_manager_create_vg(const char *name, const char *pv_list);
void vg_manager_remove_vg(const char *vg_name);
void vg_manager_refresh_list(QTableWidget *table);
void vg_manager_rename_vg(const char *old_name, const char *new_name);

#endif // VG_MANAGER_H
