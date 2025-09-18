#ifndef LV_MANAGER_H
#define LV_MANAGER_H

#include <QTableWidget>

void lv_manager_create_lv(const char *vg_name, const char *lv_name, int size);
void lv_manager_remove_lv(const char *vg_name, const char *lv_name);
void lv_manager_refresh_list(QTableWidget *table);
void lv_manager_rename_lv(const char *vg_name, const char *old_lv_name, const char *new_lv_name);
void lv_manager_resize_lv(const char *vg_name, const char *lv_name, int new_size_mb);

#endif // LV_MANAGER_H
