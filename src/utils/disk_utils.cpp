#include "disk_utils.h"
#include "log_utils.h"
#include <QTableWidget>
#include <QHeaderView>
#include <QProcess>
#include <QDir>
#include <QFileInfo>
#include <QRegExp>
#include <cstdlib>
#include <cstring>
#include <exception>

void disk_utils_refresh_devices(QTableWidget *table) {
    try {
        // Set up the table headers
        if (table->columnCount() != 4) {
            table->setColumnCount(4);
            table->setHorizontalHeaderLabels({"Dispositivo", "Tamaño", "Estado", "Información"});
            table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        }
        
        // Clear the table
        table->setRowCount(0);
        
        LOG_INFO("Buscando dispositivos físicos...");
        
        // This approach is more direct and reliable than parsing lsblk output
        QStringList devices;
        QDir devDir("/dev");
        QRegExp diskPattern("^(sd[a-z]|nvme[0-9]n[0-9]|hd[a-z]|vd[a-z])$");
        
        foreach(QFileInfo info, devDir.entryInfoList(QDir::System)) {
            QString name = info.fileName();
            if (diskPattern.exactMatch(name)) {
                devices.append("/dev/" + name);
            }
        }
        
        LOG_INFO("Se encontraron " + QString::number(devices.size()) + " dispositivos");
        
        // If we found devices, get their details
        int row = 0;
        foreach(QString devicePath, devices) {
            LOG_DEBUG("Obteniendo información para " + devicePath);
            
            table->insertRow(row);
            table->setItem(row, 0, new QTableWidgetItem(devicePath));
            
            // Get size using blockdev command
            QProcess blockdev;
            blockdev.start("blockdev", QStringList() << "--getsize64" << devicePath);
            blockdev.waitForFinished(3000); // 3 second timeout
            
            if (blockdev.exitCode() != 0) {
                LOG_WARNING("Error al obtener el tamaño de " + devicePath + ": " + 
                            blockdev.readAllStandardError(), false);
                table->setItem(row, 1, new QTableWidgetItem("Desconocido"));
            } else {
                QString sizeBytes = blockdev.readAllStandardOutput().trimmed();
                
                // Convert bytes to human-readable format
                double size = sizeBytes.toLongLong();
                QString sizeStr;
                if (size > 1024LL*1024LL*1024LL*1024LL) {
                    sizeStr = QString::number(size/(1024.0*1024*1024*1024), 'f', 2) + " TB";
                } else if (size > 1024LL*1024LL*1024LL) {
                    sizeStr = QString::number(size/(1024.0*1024*1024), 'f', 2) + " GB";
                } else if (size > 1024LL*1024LL) {
                    sizeStr = QString::number(size/(1024.0*1024), 'f', 2) + " MB";
                } else {
                    sizeStr = QString::number(size) + " B";
                }
                
                table->setItem(row, 1, new QTableWidgetItem(sizeStr));
            }
            
            // Check if used by LVM
            QProcess pvsCheck;
            pvsCheck.start("pvs", QStringList() << "--noheadings" << "-o" << "pv_name");
            pvsCheck.waitForFinished(3000); // 3 second timeout
            QString pvsList = pvsCheck.readAllStandardOutput();
            
            if (pvsList.contains(devicePath)) {
                table->setItem(row, 2, new QTableWidgetItem("En uso (LVM)"));
            } else {
                table->setItem(row, 2, new QTableWidgetItem("Disponible"));
            }
            
            // Simplified model detection
            table->setItem(row, 3, new QTableWidgetItem("Disco " + QString::number(row + 1)));
            row++;
        }
        
        // If no devices found
        if (row == 0) {
            LOG_WARNING("No se detectaron dispositivos físicos", true);
            table->insertRow(0);
            table->setItem(0, 0, new QTableWidgetItem("No se encontraron dispositivos"));
            table->setItem(0, 1, new QTableWidgetItem(""));
            table->setItem(0, 2, new QTableWidgetItem(""));
            table->setItem(0, 3, new QTableWidgetItem(""));
        }
    } 
    catch (const std::exception& e) {
        LOG_ERROR(QString("Excepción al refrescar dispositivos: ") + e.what(), true);
    }
    catch (...) {
        LOG_ERROR("Excepción desconocida al refrescar dispositivos", true);
    }
}

char** disk_utils_get_available_devices(void) {
    try {
        // Use QDir to find devices more reliably
        QStringList devices;
        QDir devDir("/dev");
        QRegExp diskPattern("^(sd[a-z]|nvme[0-9]n[0-9]|hd[a-z]|vd[a-z])$");
        
        foreach(QFileInfo info, devDir.entryInfoList(QDir::System)) {
            QString name = info.fileName();
            if (diskPattern.exactMatch(name)) {
                devices.append("/dev/" + name);
            }
        }
        
        LOG_INFO("Se encontraron " + QString::number(devices.size()) + " dispositivos disponibles");
        
        // Convert to C-style array for compatibility
        char** deviceArray = (char**)malloc((devices.size() + 1) * sizeof(char*));
        if (!deviceArray) {
            LOG_ERROR("Error de asignación de memoria", false);
            return nullptr;
        }
        
        for (int i = 0; i < devices.size(); i++) {
            deviceArray[i] = strdup(devices[i].toUtf8().constData());
        }
        deviceArray[devices.size()] = NULL; // Null terminate
        
        return deviceArray;
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Excepción al obtener dispositivos disponibles: ") + e.what(), true);
        return nullptr;
    }
    catch (...) {
        LOG_ERROR("Excepción desconocida al obtener dispositivos disponibles", true);
        return nullptr;
    }
}

void disk_utils_free_device_list(char **devices) {
    if (!devices) return;
    
    for (int i = 0; devices[i] != NULL; i++) {
        free(devices[i]);
    }
    free(devices);
}
