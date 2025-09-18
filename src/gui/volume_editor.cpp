#include "volume_editor.h"
#include "../lvm/pv_manager.h"
#include "../lvm/vg_manager.h"
#include "../lvm/lv_manager.h"
#include "../utils/disk_utils.h"
#include "../utils/log_utils.h"
#include <stdlib.h>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QMessageBox>

struct VolumeEditor {
    QDialog *dialog;
    QComboBox *typeComboBox;
    QComboBox *deviceComboBox;
    QComboBox *vgComboBox;
    QLineEdit *nameLineEdit;
    QSpinBox *sizeSpinBox;
    QPushButton *saveButton;
    QPushButton *cancelButton;
    VolumeType type;
};

// Forward declare helper functions
static void populate_device_list(QComboBox *comboBox);
static void populate_vg_list(QComboBox *comboBox);

VolumeEditor* volumeEditor_create(VolumeType type) {
    try {
        VolumeEditor *editor = (VolumeEditor *)malloc(sizeof(VolumeEditor));
        if (!editor) {
            LOG_ERROR("Failed to allocate memory for editor", true);
            return nullptr;
        }
        
        editor->type = type;
        
        // Create dialog manually 
        editor->dialog = new QDialog();
        editor->dialog->setWindowTitle("Volume Editor");
        editor->dialog->resize(400, 300);
        
        QVBoxLayout *layout = new QVBoxLayout(editor->dialog);
        
        // Add widgets
        QLabel *titleLabel = new QLabel("Edit Volume Properties");
        QFont titleFont = titleLabel->font();
        titleFont.setBold(true);
        titleFont.setPointSize(titleFont.pointSize() + 2);
        titleLabel->setFont(titleFont);
        layout->addWidget(titleLabel);
        
        editor->typeComboBox = new QComboBox();
        editor->typeComboBox->addItem("Physical Volume");
        editor->typeComboBox->addItem("Volume Group");
        editor->typeComboBox->addItem("Logical Volume");
        editor->typeComboBox->setCurrentIndex(type);
        layout->addWidget(editor->typeComboBox);
        
        // Device selection (for PV)
        QLabel *deviceLabel = new QLabel("Select Device:");
        layout->addWidget(deviceLabel);
        editor->deviceComboBox = new QComboBox();
        populate_device_list(editor->deviceComboBox);
        layout->addWidget(editor->deviceComboBox);
        
        // VG selection (for LV)
        QLabel *vgLabel = new QLabel("Volume Group:");
        layout->addWidget(vgLabel);
        editor->vgComboBox = new QComboBox();
        populate_vg_list(editor->vgComboBox);
        layout->addWidget(editor->vgComboBox);
        
        // Name field (for VG and LV)
        QLabel *nameLabel = new QLabel("Name:");
        layout->addWidget(nameLabel);
        editor->nameLineEdit = new QLineEdit();
        editor->nameLineEdit->setPlaceholderText("Volume Name");
        layout->addWidget(editor->nameLineEdit);
        
        // Size (for LV)
        QLabel *sizeLabel = new QLabel("Size (MB):");
        layout->addWidget(sizeLabel);
        editor->sizeSpinBox = new QSpinBox();
        editor->sizeSpinBox->setRange(1, 1000000);
        editor->sizeSpinBox->setValue(1000);
        layout->addWidget(editor->sizeSpinBox);
        
        // Buttons
        QHBoxLayout *buttonLayout = new QHBoxLayout();
        editor->saveButton = new QPushButton("Save");
        editor->cancelButton = new QPushButton("Cancel");
        buttonLayout->addWidget(editor->saveButton);
        buttonLayout->addWidget(editor->cancelButton);
        layout->addLayout(buttonLayout);
        
        // Set visibility based on volume type
        if (type == VOLUME_TYPE_PV) {
            deviceLabel->setVisible(true);
            editor->deviceComboBox->setVisible(true);
            vgLabel->setVisible(false);
            editor->vgComboBox->setVisible(false);
            nameLabel->setVisible(false);
            editor->nameLineEdit->setVisible(false);
            sizeLabel->setVisible(false);
            editor->sizeSpinBox->setVisible(false);
        } else if (type == VOLUME_TYPE_VG) {
            deviceLabel->setVisible(true);
            editor->deviceComboBox->setVisible(true);
            vgLabel->setVisible(false);
            editor->vgComboBox->setVisible(false);
            nameLabel->setVisible(true);
            editor->nameLineEdit->setVisible(true);
            sizeLabel->setVisible(false);
            editor->sizeSpinBox->setVisible(false);
        } else { // VOLUME_TYPE_LV
            deviceLabel->setVisible(false);
            editor->deviceComboBox->setVisible(false);
            vgLabel->setVisible(true);
            editor->vgComboBox->setVisible(true);
            nameLabel->setVisible(true);
            editor->nameLineEdit->setVisible(true);
            sizeLabel->setVisible(true);
            editor->sizeSpinBox->setVisible(true);
        }
        
        // Connect signals
        QObject::connect(editor->saveButton, &QPushButton::clicked, editor->dialog, &QDialog::accept);
        QObject::connect(editor->cancelButton, &QPushButton::clicked, editor->dialog, &QDialog::reject);
        
        QObject::connect(editor->typeComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            [editor](int index) {
                VolumeType newType = (VolumeType)index;
                editor->type = newType;
                
                bool showDevice = (newType == VOLUME_TYPE_PV || newType == VOLUME_TYPE_VG);
                bool showVG = (newType == VOLUME_TYPE_LV);
                bool showName = (newType == VOLUME_TYPE_VG || newType == VOLUME_TYPE_LV);
                bool showSize = (newType == VOLUME_TYPE_LV);
                
                editor->dialog->findChild<QLabel*>("Select Device:")->setVisible(showDevice);
                editor->deviceComboBox->setVisible(showDevice);
                editor->dialog->findChild<QLabel*>("Volume Group:")->setVisible(showVG);
                editor->vgComboBox->setVisible(showVG);
                editor->dialog->findChild<QLabel*>("Name:")->setVisible(showName);
                editor->nameLineEdit->setVisible(showName);
                editor->dialog->findChild<QLabel*>("Size (MB):")->setVisible(showSize);
                editor->sizeSpinBox->setVisible(showSize);
            }
        );
        
        // Make sure function properly returns the editor
        return editor;
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Exception creating volume editor: ") + e.what(), true);
        return nullptr;
    }
    catch (...) {
        LOG_ERROR("Unknown exception creating volume editor", true);
        return nullptr;
    }
}

int volumeEditor_exec(VolumeEditor *editor) {
    if (!editor || !editor->dialog) return 0;
    
    int result = editor->dialog->exec();
    
    if (result == QDialog::Accepted) {
        // Process the data
        VolumeType selectedType = editor->type;
        
        switch(selectedType) {
            case VOLUME_TYPE_PV: {
                QString device = editor->deviceComboBox->currentText();
                if (!device.isEmpty()) {
                    pv_manager_create_pv(device.toStdString().c_str(), 0);
                } else {
                    QMessageBox::warning(editor->dialog, "Error", "No device selected");
                }
                break;
            }
            case VOLUME_TYPE_VG: {
                QString name = editor->nameLineEdit->text();
                QString device = editor->deviceComboBox->currentText();
                if (!name.isEmpty() && !device.isEmpty()) {
                    vg_manager_create_vg(name.toStdString().c_str(), device.toStdString().c_str());
                } else {
                    QMessageBox::warning(editor->dialog, "Error", "Name and device are required");
                }
                break;
            }
            case VOLUME_TYPE_LV: {
                QString name = editor->nameLineEdit->text();
                QString vg = editor->vgComboBox->currentText();
                int size = editor->sizeSpinBox->value();
                if (!name.isEmpty() && !vg.isEmpty() && size > 0) {
                    LOG_INFO("Creando volumen lógico: " + name + " en " + vg + " con tamaño " + QString::number(size) + " MB");
                    lv_manager_create_lv(vg.toStdString().c_str(), name.toStdString().c_str(), size);
                } else {
                    QMessageBox::warning(editor->dialog, "Error", "Nombre, grupo de volumen y tamaño son requeridos");
                }
                break;
            }
        }
    }
    
    return result;
}

void volumeEditor_destroy(VolumeEditor *editor) {
    if (editor) {
        delete editor->dialog;
        free(editor);
    }
}

// Helper function to populate device dropdown
static void populate_device_list(QComboBox *comboBox) {
    comboBox->clear();
    
    char** devices = disk_utils_get_available_devices();
    if (devices) {
        for (int i = 0; devices[i] != NULL; i++) {
            comboBox->addItem(devices[i]);
        }
        disk_utils_free_device_list(devices);
    }
}

// Helper function to populate VG dropdown
static void populate_vg_list(QComboBox *comboBox) {
    comboBox->clear();
    
    // Get VG list using vgs command
    FILE* pipe = popen("sudo vgs --noheadings -o vg_name", "r");
    if (!pipe) return;
    
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), pipe)) {
        // Remove leading/trailing whitespace
        char* vg = buffer;
        while (*vg == ' ' || *vg == '\t') vg++;
        
        // Remove newline
        char* end = vg + strlen(vg) - 1;
        while (end > vg && (*end == '\n' || *end == '\r' || *end == ' ' || *end == '\t'))
            *end-- = '\0';
        
        if (*vg)
            comboBox->addItem(vg);
    }
    
    pclose(pipe);
}
