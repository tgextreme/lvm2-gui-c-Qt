#ifndef FS_UTILS_H
#define FS_UTILS_H

#include <QTableWidget>
#include <QString>

typedef enum {
    FS_TYPE_EXT3,
    FS_TYPE_EXT4,
    FS_TYPE_BTRFS
} FilesystemType;

void fs_utils_refresh_table(QTableWidget *table);
int fs_utils_format_volume(const char *lvPath, FilesystemType fsType);
const char* fs_utils_get_current_fs(const char *lvPath);

#endif // FS_UTILS_H