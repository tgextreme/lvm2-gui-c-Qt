#include <QApplication>
#include <QMessageBox>
#include <unistd.h>
#include <iostream>
#include "mainwindow.h"
#include "lvm/lvm_utils.h"
#include "utils/log_utils.h"

int main(int argc, char *argv[]) {
    try {
        QApplication app(argc, argv);
        
        std::cout << "===========================================" << std::endl;
        std::cout << "Iniciando LVM Manager" << std::endl;
        std::cout << "===========================================" << std::endl;
        
        LOG_INFO("Aplicación iniciada");
        
        // Check if running as root
        if (geteuid() != 0) {
            LOG_ERROR("Este programa requiere privilegios de administrador", true);
            return 1;
        }
        
        // Verify LVM tools are installed
        if (!verify_lvm_tools()) {
            return 1;
        }
        
        // Set application info
        QApplication::setApplicationName("LVM Manager");
        QApplication::setApplicationVersion("1.0");
        
        LOG_INFO("Creando ventana principal");
        
        // Create and show main window
        MainWindow *mainWindow = mainWindow_create();
        if (!mainWindow) {
            LOG_ERROR("Error al crear la ventana principal", true);
            return 1;
        }
        
        mainWindow_show(mainWindow);
        
        LOG_INFO("Interfaz de usuario inicializada");
        
        // Run the application
        int result = app.exec();
        
        // Clean up
        mainWindow_destroy(mainWindow);
        
        LOG_INFO("Aplicación finalizada");
        return result;
    }
    catch (const std::exception& e) {
        std::cerr << "ERROR FATAL: " << e.what() << std::endl;
        QMessageBox::critical(nullptr, "Error Fatal", 
                             QString("Error fatal en la aplicación: ") + e.what() + 
                             "\nLa aplicación se cerrará.");
        return 1;
    }
    catch (...) {
        std::cerr << "ERROR FATAL DESCONOCIDO" << std::endl;
        QMessageBox::critical(nullptr, "Error Fatal", 
                             "Error fatal desconocido.\nLa aplicación se cerrará.");
        return 1;
    }
}
