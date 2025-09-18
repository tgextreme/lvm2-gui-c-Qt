#include "pv_manager.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <QTableWidgetItem>
#include <QProcess>
#include <QMessageBox>  // Add this for QMessageBox
#include <exception>
#include "../utils/log_utils.h"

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

void pv_manager_create_pv(const char *device, int size) {
    char cmd[256];
    sprintf(cmd, "sudo pvcreate %s", device);
    
    FILE* pipe = popen(cmd, "r");
    if (pipe) {
        pclose(pipe);
        printf("Created PV on %s\n", device);
    }
}

void pv_manager_remove_pv(const char *pv_name) {
    try {
        if (!pv_name || !pv_name[0]) {
            LOG_ERROR("Invalid PV name for removal", true);
            return;
        }

        LOG_INFO(QString("Removing physical volume: ") + pv_name);
        
        // Format command
        QString cmd = "pvremove";
        QStringList args;
        args << "-y" << pv_name;  // -y to auto-confirm
        
        // Use QProcess
        QProcess process;
        process.setProcessChannelMode(QProcess::MergedChannels);
        process.start(cmd, args);
        
        if (!process.waitForFinished(5000)) {
            process.kill();
            LOG_ERROR("Timeout while removing physical volume", true);
            return;
        }
        
        QString output = process.readAll();
        
        if (process.exitCode() != 0) {
            LOG_ERROR("Error removing PV: " + output, true);
        } else {
            LOG_INFO("PV removed successfully: " + output);
            QMessageBox::information(nullptr, "Success", 
                QString("Physical volume '%1' removed successfully").arg(pv_name));
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Exception removing PV: ") + e.what(), true);
    }
    catch (...) {
        LOG_ERROR("Unknown exception removing PV", true);
    }
}

void pv_manager_refresh_list(QTableWidget *table) {
    // Clear the table
    table->setRowCount(0);
    
    // Get PV information using pvs
    char* output = run_command("sudo pvs --noheadings --units m -o pv_name,vg_name,pv_size,pv_free");
    if (!output) {
        table->insertRow(0);
        table->setItem(0, 0, new QTableWidgetItem("No PVs found"));
        return;
    }
    
    // Parse output
    char* line = strtok(output, "\n");
    int row = 0;
    
    while (line) {
        // Skip leading whitespace
        while (*line == ' ' || *line == '\t') line++;
        
        char pv_name[256];
        char vg_name[256];
        char size_str[256];
        char free_str[256];
        
        if (sscanf(line, "%s %s %s %s", pv_name, vg_name, size_str, free_str) >= 3) {
            table->insertRow(row);
            table->setItem(row, 0, new QTableWidgetItem(pv_name));
            
            // Handle the case where no VG is assigned
            if (strcmp(vg_name, "") == 0 || strcmp(vg_name, "-") == 0) {
                table->setItem(row, 1, new QTableWidgetItem("Not assigned"));
            } else {
                table->setItem(row, 1, new QTableWidgetItem(vg_name));
            }
            
            table->setItem(row, 2, new QTableWidgetItem(size_str));
            table->setItem(row, 3, new QTableWidgetItem(free_str));
            
            row++;
        }
        
        line = strtok(NULL, "\n");
    }
    
    free(output);
}
