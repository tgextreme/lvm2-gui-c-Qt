#include "lv_manager.h"
#include "../utils/log_utils.h"  // Add this for LOG_* macros
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <QTableWidgetItem>
#include <QProcess>
#include <QMessageBox>  // Add this for QMessageBox
#include <exception>

// Utility function to run system commands and capture output
static char* run_command(const char* cmd) {
    FILE* pipe = popen(cmd, "r");
    if (!pipe) return NULL;
    
    char* buffer = (char*)malloc(10000);
    if (!buffer) {
        pclose(pipe);
        return NULL;
    }
    
    char* line = buffer;
    size_t size = 0;
    while (fgets(line, 10000 - size, pipe) != NULL) {
        size_t len = strlen(line);
        size += len;
        line += len;
    }
    pclose(pipe);
    
    return buffer;
}

void lv_manager_create_lv(const char *vg_name, const char *lv_name, int size) {
    try {
        if (!vg_name || !lv_name || !vg_name[0] || !lv_name[0] || size <= 0) {
            LOG_ERROR("Parámetros inválidos para crear volumen lógico", true);
            return;
        }
        
        LOG_INFO(QString("Creando volumen lógico: ") + lv_name + " en " + vg_name + " con tamaño " + QString::number(size) + "MB");
        
        // Format command with -y flag to auto-confirm
        QString cmd = "lvcreate";
        QStringList args;
        args << "-y" << "-L" << QString::number(size) + "M" << "-n" << lv_name << vg_name;
        
        // Use QProcess which handles process execution better
        QProcess process;
        process.setProcessChannelMode(QProcess::MergedChannels); // Merge stdout and stderr
        LOG_DEBUG("Ejecutando: lvcreate -y -L " + QString::number(size) + "M -n " + lv_name + " " + vg_name);
        process.start(cmd, args);
        
        // Set a reasonable timeout (10 seconds)
        if (!process.waitForFinished(10000)) {
            process.kill();
            LOG_ERROR("El comando lvcreate está tardando demasiado. Se ha cancelado.", true);
            return;
        }
        
        // Get output
        QString output = process.readAll();
        
        // Check exit code
        if (process.exitCode() != 0) {
            LOG_ERROR("Error al crear LV: " + output, true);
        } else {
            LOG_INFO("LV creado exitosamente: " + output);
            QMessageBox::information(nullptr, "Éxito", 
                QString("Volumen lógico '%1' creado en el grupo '%2'").arg(lv_name).arg(vg_name));
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Excepción al crear LV: ") + e.what(), true);
    }
    catch (...) {
        LOG_ERROR("Excepción desconocida al crear LV", true);
    }
}

void lv_manager_remove_lv(const char *vg_name, const char *lv_name) {
    try {
        if (!vg_name || !lv_name || !vg_name[0] || !lv_name[0]) {
            LOG_ERROR("Invalid parameters for LV removal", true);
            return;
        }

        LOG_INFO(QString("Removing logical volume: ") + vg_name + "/" + lv_name);
        
        // Format command
        QString cmd = "lvremove";
        QStringList args;
        args << "-f" << QString(vg_name) + "/" + lv_name;  // -f to force removal without confirmation
        
        // Use QProcess
        QProcess process;
        process.setProcessChannelMode(QProcess::MergedChannels);
        process.start(cmd, args);
        
        if (!process.waitForFinished(5000)) {
            process.kill();
            LOG_ERROR("Timeout while removing logical volume", true);
            return;
        }
        
        QString output = process.readAll();
        
        if (process.exitCode() != 0) {
            LOG_ERROR("Error removing LV: " + output, true);
        } else {
            LOG_INFO("LV removed successfully: " + output);
            QMessageBox::information(nullptr, "Success", 
                QString("Logical volume '%1/%2' removed successfully").arg(vg_name).arg(lv_name));
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Exception removing LV: ") + e.what(), true);
    }
    catch (...) {
        LOG_ERROR("Unknown exception removing LV", true);
    }
}

void lv_manager_refresh_list(QTableWidget *table) {
    try {
        if (!table) {
            LOG_ERROR("Invalid table widget", false);
            return;
        }
        
        // Clear the table
        table->setRowCount(0);
        
        LOG_INFO("Actualizando lista de volúmenes lógicos (LVs)");
        
        // Use QProcess instead of run_command for better error handling
        QProcess process;
        process.start("lvs", QStringList() << "--noheadings" << "--units" << "m" << "-o" 
                     << "lv_name,vg_name,lv_size,segtype");
        
        if (!process.waitForFinished(5000)) {
            process.kill();
            LOG_ERROR("Timeout getting LV information", true);
            return;
        }
        
        if (process.exitCode() != 0) {
            LOG_WARNING("No LVs found or error getting LV information", false);
            table->insertRow(0);
            table->setItem(0, 0, new QTableWidgetItem("No LVs found"));
            return;
        }
        
        QString output = process.readAllStandardOutput();
        QStringList lines = output.split('\n', Qt::SkipEmptyParts);
        
        int row = 0;
        foreach (QString line, lines) {
            // Skip leading whitespace
            line = line.trimmed();
            
            QStringList parts = line.split(QRegExp("\\s+"));
            if (parts.size() >= 4) {
                table->insertRow(row);
                table->setItem(row, 0, new QTableWidgetItem(parts[0])); // LV name
                table->setItem(row, 1, new QTableWidgetItem(parts[1])); // VG name
                table->setItem(row, 2, new QTableWidgetItem(parts[2])); // LV size
                table->setItem(row, 3, new QTableWidgetItem(parts[3])); // Segment type
                
                row++;
            }
        }
        
        // If no LVs found
        if (row == 0) {
            LOG_INFO("No se encontraron volúmenes lógicos");
            table->insertRow(0);
            table->setItem(0, 0, new QTableWidgetItem("No hay LVs"));
            table->setItem(0, 1, new QTableWidgetItem(""));
            table->setItem(0, 2, new QTableWidgetItem(""));
            table->setItem(0, 3, new QTableWidgetItem(""));
        } else {
            LOG_INFO("Se encontraron " + QString::number(row) + " volúmenes lógicos");
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Excepción al refrescar LVs: ") + e.what(), true);
    }
    catch (...) {
        LOG_ERROR("Excepción desconocida al refrescar LVs", true);
    }
}

void lv_manager_rename_lv(const char *vg_name, const char *old_lv_name, const char *new_lv_name) {
    try {
        if (!vg_name || !old_lv_name || !new_lv_name || !vg_name[0] || !old_lv_name[0] || !new_lv_name[0]) {
            LOG_ERROR("Invalid parameters for LV rename", true);
            return;
        }

        LOG_INFO(QString("Renaming logical volume: ") + vg_name + "/" + old_lv_name + " to " + new_lv_name);
        
        // Format command
        QString cmd = "lvrename";
        QStringList args;
        args << vg_name << old_lv_name << new_lv_name;
        
        // Use QProcess
        QProcess process;
        process.setProcessChannelMode(QProcess::MergedChannels); // Merge stdout and stderr
        process.start(cmd, args);
        
        // Set a reasonable timeout
        if (!process.waitForFinished(5000)) {
            process.kill();
            LOG_ERROR("Timeout while renaming logical volume", true);
            return;
        }
        
        // Get output
        QString output = process.readAll();
        
        // Check exit code
        if (process.exitCode() != 0) {
            LOG_ERROR("Error renaming LV: " + output, true);
        } else {
            LOG_INFO("LV renamed successfully: " + output);
            QMessageBox::information(nullptr, "Success", 
                QString("Logical volume '%1/%2' renamed to '%1/%3'").arg(vg_name).arg(old_lv_name).arg(new_lv_name));
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Exception renaming LV: ") + e.what(), true);
    }
    catch (...) {
        LOG_ERROR("Unknown exception renaming LV", true);
    }
}

void lv_manager_resize_lv(const char *vg_name, const char *lv_name, int new_size_mb) {
    try {
        if (!vg_name || !lv_name || !vg_name[0] || !lv_name[0] || new_size_mb <= 0) {
            LOG_ERROR("Invalid parameters for LV resize", true);
            return;
        }

        LOG_INFO(QString("Resizing logical volume: ") + vg_name + "/" + lv_name + " to " + QString::number(new_size_mb) + "MB");
        
        // Format command
        QString cmd = "lvresize";
        QStringList args;
        args << "-L" << QString::number(new_size_mb) + "M" << QString(vg_name) + "/" + QString(lv_name);
        
        // Use QProcess
        QProcess process;
        process.setProcessChannelMode(QProcess::MergedChannels); // Merge stdout and stderr
        process.start(cmd, args);
        
        // Set a reasonable timeout
        if (!process.waitForFinished(10000)) { // Resizing might take longer
            process.kill();
            LOG_ERROR("Timeout while resizing logical volume", true);
            return;
        }
        
        // Get output
        QString output = process.readAll();
        
        // Check exit code
        if (process.exitCode() != 0) {
            LOG_ERROR("Error resizing LV: " + output, true);
        } else {
            LOG_INFO("LV resized successfully: " + output);
            QMessageBox::information(nullptr, "Success", 
                QString("Logical volume '%1/%2' resized to %3 MB").arg(vg_name).arg(lv_name).arg(new_size_mb));
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Exception resizing LV: ") + e.what(), true);
    }
    catch (...) {
        LOG_ERROR("Unknown exception resizing LV", true);
    }
}
