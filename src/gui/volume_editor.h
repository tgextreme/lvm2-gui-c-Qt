#ifndef VOLUME_EDITOR_H
#define VOLUME_EDITOR_H

typedef struct VolumeEditor VolumeEditor;

typedef enum {
    VOLUME_TYPE_PV,
    VOLUME_TYPE_VG,
    VOLUME_TYPE_LV
} VolumeType;

VolumeEditor* volumeEditor_create(VolumeType type);
int volumeEditor_exec(VolumeEditor *editor);
void volumeEditor_destroy(VolumeEditor *editor);

#endif // VOLUME_EDITOR_H
