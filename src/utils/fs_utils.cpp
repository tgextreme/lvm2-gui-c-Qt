#include "fs_utils.h"
#include "log_utils.h"
#include <QProcess>
#include <QMessageBox>
#include <QDir>
#include <string.h>

void fs_utils_refresh_table(QTableWidget *table) {
    try {
        if (!table) {
            LOG_ERROR("Invalid table widget", false);
            return;
        }
        
        // Clear the table
        table->setRowCount(0);
        
        LOG_INFO("Refreshing filesystem information");
        
        // Get logical volumes first
        QProcess lvProcess;
        lvProcess.start("lvs", QStringList() << "--noheadings" << "-o" << "lv_path,lv_size");
        
        if (!lvProcess.waitForFinished(5000)) {
            lvProcess.kill();
            LOG_ERROR("Timeout getting LV information for filesystem tab", false);
            return;
        }
        
        QString output = lvProcess.readAllStandardOutput();
        QStringList lines = output.split('\n', Qt::SkipEmptyParts);
        
        int row = 0;
        foreach (QString line, lines) {
            // Skip leading whitespace
            line = line.trimmed();
            
            QStringList parts = line.split(QRegExp("\\s+"));
            if (parts.size() >= 2) {
                QString lvPath = parts[0];
                QString size = parts[1];
                
                // Get filesystem information
                QString currentFs = fs_utils_get_current_fs(lvPath.toStdString().c_str());
                
                // Add to table
                table->insertRow(row);
                table->setItem(row, 0, new QTableWidgetItem(lvPath));
                table->setItem(row, 1, new QTableWidgetItem(size));
                table->setItem(row, 2, new QTableWidgetItem(currentFs));
                
                // Check if mounted
                QProcess mountProcess;
                mountProcess.start("mount");
                mountProcess.waitForFinished(3000);
                QString mountOutput = mountProcess.readAllStandardOutput();
                
                QString status;
                if (mountOutput.contains(lvPath)) {
                    status = "Mounted";
                } else {
                    status = "Not mounted";
                }
                table->setItem(row, 3, new QTableWidgetItem(status));
                
                row++;
            }
        }
        
        // If no LVs found
        if (row == 0) {
            LOG_INFO("No logical volumes found for formatting");
            table->insertRow(0);
            table->setItem(0, 0, new QTableWidgetItem("No volumes available"));
            table->setItem(0, 1, new QTableWidgetItem(""));
            table->setItem(0, 2, new QTableWidgetItem(""));
            table->setItem(0, 3, new QTableWidgetItem(""));
        } else {
            LOG_INFO("Found " + QString::number(row) + " logical volumes");
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Exception refreshing filesystem table: ") + e.what(), true);
    }
    catch (...) {
        LOG_ERROR("Unknown exception refreshing filesystem table", true);
    }
}

const char* fs_utils_get_current_fs(const char *lvPath) {
    static char fsBuffer[256];
    strcpy(fsBuffer, "Unknown");
    
    QProcess blkidProcess;
    QStringList args;
    args << "-o" << "value" << "-s" << "TYPE" << lvPath;
    blkidProcess.start("blkid", args);
    
    if (blkidProcess.waitForFinished(3000)) {
        QString output = blkidProcess.readAllStandardOutput().trimmed();
        if (!output.isEmpty()) {
            strncpy(fsBuffer, output.toStdString().c_str(), sizeof(fsBuffer) - 1);
            fsBuffer[sizeof(fsBuffer) - 1] = '\0';
        } else {
            strcpy(fsBuffer, "Not formatted");
        }
    }
    
    return fsBuffer;
}

int fs_utils_format_volume(const char *lvPath, FilesystemType fsType) {
    try {
        if (!lvPath || !lvPath[0]) {
            LOG_ERROR("Invalid logical volume path for formatting", true);
            return -1;
        }
        
        QString fsCommand;
        QStringList args;
        QString fsName;
        
        // Check if volume is mounted
        QProcess mountProcess;
        mountProcess.start("mount");
        mountProcess.waitForFinished(3000);
        QString mountOutput = mountProcess.readAllStandardOutput();
        
        if (mountOutput.contains(lvPath)) {
            LOG_ERROR("Volume is currently mounted. Please unmount it first.", true);
            return -1;
        }
        
        // Format based on filesystem type
        switch (fsType) {
            case FS_TYPE_EXT3:
                fsCommand = "mkfs.ext3";
                fsName = "ext3";
                break;
                
            case FS_TYPE_EXT4:
                fsCommand = "mkfs.ext4";
                fsName = "ext4";
                break;
                
            case FS_TYPE_BTRFS:
                fsCommand = "mkfs.btrfs";
                fsName = "btrfs";
                break;
                
            default:
                LOG_ERROR("Unknown filesystem type", true);
                return -1;
        }
        
        // Check if the formatting tool is available
        QProcess whichProcess;
        whichProcess.start("which", QStringList() << fsCommand);
        if (!whichProcess.waitForFinished(3000) || whichProcess.exitCode() != 0) {
            LOG_ERROR("Formatting tool '" + fsCommand + "' not found. Please install the appropriate package.", true);
            return -1;
        }
        
        // Check if the volume exists
        QProcess lsProcess;
        lsProcess.start("ls", QStringList() << "-la" << lvPath);
        if (!lsProcess.waitForFinished(3000) || lsProcess.exitCode() != 0) {
            LOG_ERROR("Cannot access volume " + QString(lvPath) + ". It may not exist or you may not have permissions.", true);
            return -1;
        }
        
        // Confirm format operation
        int confirm = QMessageBox::warning(
            nullptr, 
            "Format Confirmation", 
            QString("Are you sure you want to format %1 with %2?\n\nALL DATA ON THIS VOLUME WILL BE LOST!").arg(lvPath).arg(fsName),
            QMessageBox::Yes | QMessageBox::No
        );
        
        if (confirm != QMessageBox::Yes) {
            LOG_INFO("Format operation cancelled by user");
            return 0;
        }
        
        // Format the volume with different options based on filesystem
        LOG_INFO(QString("Formatting %1 with %2").arg(lvPath).arg(fsName));
        
        if (fsType == FS_TYPE_BTRFS) {
            // For btrfs, use these specific options
            args << "-f" << lvPath;  // -f is force option for btrfs
        } else {
            // For ext3/ext4, use these options
            args << "-F" << lvPath;  // -F is force option for ext filesystems
        }
        
        QProcess formatProcess;
        formatProcess.setProcessChannelMode(QProcess::MergedChannels);
        LOG_INFO("Executing: " + fsCommand + " " + args.join(" "));
        formatProcess.start(fsCommand, args);
        
        // Increase timeout to 3 minutes (180000 ms)
        if (!formatProcess.waitForFinished(180000)) {
            formatProcess.kill();
            LOG_ERROR("Timeout while formatting volume. The operation is taking too long.", true);
            return -1;
        }
        
        QString output = formatProcess.readAll();
        
        if (formatProcess.exitCode() != 0) {
            LOG_ERROR("Error formatting volume: " + output, true);
            return -1;
        } else {
            LOG_INFO("Volume successfully formatted: " + output);
            QMessageBox::information(nullptr, "Format Complete", 
                QString("Volume %1 has been successfully formatted with %2").arg(lvPath).arg(fsName));
            return 0;
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Exception during formatting: ") + e.what(), true);
        return -1;
    }
    catch (...) {
        LOG_ERROR("Unknown exception during formatting", true);
        return -1;
    }
}