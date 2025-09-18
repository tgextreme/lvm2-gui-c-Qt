#include "vg_manager.h"
#include "../utils/log_utils.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <QTableWidgetItem>
#include <QProcess>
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

void vg_manager_create_vg(const char *name, const char *pv_list) {
    try {
        if (!name || !pv_list || !name[0] || !pv_list[0]) {
            LOG_ERROR("Nombre de VG o PV inválido", true);
            return;
        }

        LOG_INFO(QString("Creando grupo de volumen: ") + name + " en " + pv_list);
        
        // Format command with -y flag to auto-confirm
        QString cmd = "vgcreate";
        QStringList args;
        args << "-y" << name << QString(pv_list);
        
        // Use QProcess which handles process execution better
        QProcess process;
        process.setProcessChannelMode(QProcess::MergedChannels); // Merge stdout and stderr
        LOG_DEBUG("Ejecutando: vgcreate -y " + QString(name) + " " + QString(pv_list));
        process.start(cmd, args);
        
        // Set a reasonable timeout (10 seconds)
        if (!process.waitForFinished(10000)) {
            process.kill();
            QString errorMsg = "El comando vgcreate está tardando demasiado. Se ha cancelado.";
            LOG_ERROR(errorMsg, true);
            return;
        }
        
        // Get output
        QString output = process.readAll();
        
        // Check exit code
        if (process.exitCode() != 0) {
            LOG_ERROR("Error al crear VG: " + output, true);
        } else {
            LOG_INFO("VG creado exitosamente: " + output);
            LOG_INFO("Grupo de volumen " + QString(name) + " creado exitosamente", true);
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Excepción al crear VG: ") + e.what(), true);
    }
    catch (...) {
        LOG_ERROR("Excepción desconocida al crear VG", true);
    }
}

void vg_manager_remove_vg(const char *vg_name) {
    char cmd[256];
    sprintf(cmd, "sudo vgremove %s", vg_name);
    
    FILE* pipe = popen(cmd, "r");
    if (pipe) {
        pclose(pipe);
        printf("Removed VG %s\n", vg_name);
    }
}

void vg_manager_refresh_list(QTableWidget *table) {
    try {
        // Clear the table
        table->setRowCount(0);
        
        LOG_INFO("Actualizando lista de grupos de volumen (VGs)");
        
        // Get VG information using vgs
        QProcess process;
        process.start("vgs", QStringList() << "--noheadings" << "--units" << "m" << "-o" 
                     << "vg_name,vg_size,vg_free,pv_count");
        
        if (!process.waitForFinished(5000)) {
            process.kill();
            LOG_ERROR("Tiempo de espera agotado al obtener información de VGs", true);
            return;
        }
        
        if (process.exitCode() != 0) {
            LOG_ERROR("Error al obtener VGs: " + process.readAllStandardError(), true);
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
                table->setItem(row, 0, new QTableWidgetItem(parts[0])); // VG name
                table->setItem(row, 1, new QTableWidgetItem(parts[1])); // VG size
                table->setItem(row, 2, new QTableWidgetItem(parts[2])); // VG free
                table->setItem(row, 3, new QTableWidgetItem(parts[3])); // PV count
                
                row++;
            }
        }
        
        // If no VGs found
        if (row == 0) {
            LOG_INFO("No se encontraron grupos de volumen");
            table->insertRow(0);
            table->setItem(0, 0, new QTableWidgetItem("No hay VGs"));
            table->setItem(0, 1, new QTableWidgetItem(""));
            table->setItem(0, 2, new QTableWidgetItem(""));
            table->setItem(0, 3, new QTableWidgetItem(""));
        } else {
            LOG_INFO("Se encontraron " + QString::number(row) + " grupos de volumen");
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Excepción al refrescar VGs: ") + e.what(), true);
    }
    catch (...) {
        LOG_ERROR("Excepción desconocida al refrescar VGs", true);
    }
}

void vg_manager_rename_vg(const char *old_name, const char *new_name) {
    try {
        if (!old_name || !new_name || !old_name[0] || !new_name[0]) {
            LOG_ERROR("Invalid VG names for rename operation", true);
            return;
        }

        LOG_INFO(QString("Renaming volume group from: ") + old_name + " to " + new_name);
        
        // Format command
        QString cmd = "vgrename";
        QStringList args;
        args << old_name << new_name;
        
        // Use QProcess
        QProcess process;
        process.setProcessChannelMode(QProcess::MergedChannels); // Merge stdout and stderr
        process.start(cmd, args);
        
        // Set a reasonable timeout
        if (!process.waitForFinished(5000)) {
            process.kill();
            LOG_ERROR("Timeout while renaming volume group", true);
            return;
        }
        
        // Get output
        QString output = process.readAll();
        
        // Check exit code
        if (process.exitCode() != 0) {
            LOG_ERROR("Error renaming VG: " + output, true);
        } else {
            LOG_INFO("VG renamed successfully: " + output);
            QMessageBox::information(nullptr, "Success", 
                QString("Volume group '%1' renamed to '%2'").arg(old_name).arg(new_name));
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Exception renaming VG: ") + e.what(), true);
    }
    catch (...) {
        LOG_ERROR("Unknown exception renaming VG", true);
    }
}
