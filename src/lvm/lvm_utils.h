#ifndef LVM_UTILS_H
#define LVM_UTILS_H

#include <QMessageBox>
#include <QProcess>
#include "../utils/log_utils.h"

// Check if LVM2 tools are installed
static bool verify_lvm_tools() {
    try {
        LOG_INFO("Verificando herramientas LVM2...");
        
        QStringList tools = {"pvs", "vgs", "lvs", "pvcreate", "vgcreate", "lvcreate"};
        QStringList missingTools;
        
        foreach (const QString &tool, tools) {
            QProcess process;
            process.start("which", QStringList() << tool);
            process.waitForFinished(3000);
            
            if (process.exitCode() != 0) {
                missingTools.append(tool);
            }
        }
        
        if (!missingTools.isEmpty()) {
            QString errorMsg = "Las siguientes herramientas LVM2 no están instaladas:\n" + 
                               missingTools.join(", ") + 
                               "\n\nPor favor instale el paquete lvm2:\n" +
                               "sudo apt-get install lvm2\n" +
                               "o\n" +
                               "sudo yum install lvm2";
            
            LOG_ERROR(errorMsg, true);
            return false;
        }
        
        LOG_INFO("Todas las herramientas LVM2 están disponibles.");
        return true;
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Excepción al verificar herramientas LVM: ") + e.what(), true);
        return false;
    }
    catch (...) {
        LOG_ERROR("Excepción desconocida al verificar herramientas LVM", true);
        return false;
    }
}

#endif // LVM_UTILS_H
