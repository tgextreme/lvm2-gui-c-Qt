#include "mainwindow.h"
#include "gui/volume_editor.h"
#include <QStringList>
#include "utils/disk_utils.h"
#include "lvm/pv_manager.h"
#include "lvm/vg_manager.h"
#include "lvm/lv_manager.h"
#include "utils/log_utils.h"

#include <QMainWindow>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QToolBar>
#include <QStatusBar>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QTabWidget>
#include <QInputDialog>

struct MainWindow {
    QMainWindow *window;
    QTableWidget *disksTable;
    QTableWidget *pvTable;
    QTableWidget *vgTable;
    QTableWidget *lvTable;
    QTabWidget *tabWidget;
};

static void setupMenuBar(MainWindow *mainWindow);
static void setupTabWidget(MainWindow *mainWindow);
static void setupActions(MainWindow *mainWindow);
static void showAboutDialog(MainWindow *mainWindow);
static void refreshTables(MainWindow *mainWindow);
static void setupContextMenus(MainWindow *mainWindow);

MainWindow* mainWindow_create(void) {
    try {
        MainWindow *mainWindow = (MainWindow *)malloc(sizeof(MainWindow));
        if (!mainWindow) {
            LOG_ERROR("Failed to allocate memory for main window", true);
            return nullptr;
        }
        
        mainWindow->window = new QMainWindow();
        mainWindow->window->setWindowTitle("LVM Manager");
        mainWindow->window->resize(800, 600);
        
        // Initialize pointers to nullptr to prevent segfaults
        mainWindow->disksTable = nullptr;
        mainWindow->pvTable = nullptr;
        mainWindow->vgTable = nullptr;
        mainWindow->lvTable = nullptr;
        mainWindow->tabWidget = nullptr;
        
        // Set central widget with tabs
        setupTabWidget(mainWindow);
        
        // Setup menu and toolbar
        setupMenuBar(mainWindow);
        setupActions(mainWindow);
        setupContextMenus(mainWindow);
        
        // Setup status bar
        mainWindow->window->statusBar()->showMessage("Ready");
        
        // Initial data load
        refreshTables(mainWindow);
        
        return mainWindow;
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Exception creating main window: ") + e.what(), true);
        return nullptr;
    }
    catch (...) {
        LOG_ERROR("Unknown exception creating main window", true);
        return nullptr;
    }
}

void mainWindow_show(MainWindow *mainWindow) {
    if (mainWindow && mainWindow->window) {
        mainWindow->window->show();
    }
}

void mainWindow_destroy(MainWindow *mainWindow) {
    if (mainWindow) {
        delete mainWindow->window;
        free(mainWindow);
    }
}

static void setupTabWidget(MainWindow *mainWindow) {
    mainWindow->tabWidget = new QTabWidget();
    
    // Disks tab
    QWidget *disksTab = new QWidget();
    QVBoxLayout *disksLayout = new QVBoxLayout(disksTab);
    mainWindow->disksTable = new QTableWidget();
    mainWindow->disksTable->setColumnCount(4);
    mainWindow->disksTable->setHorizontalHeaderLabels({"Device", "Size", "Used", "Status"});
    disksLayout->addWidget(mainWindow->disksTable);
    mainWindow->tabWidget->addTab(disksTab, "Physical Disks");
    
    // PV tab
    QWidget *pvTab = new QWidget();
    QVBoxLayout *pvLayout = new QVBoxLayout(pvTab);
    mainWindow->pvTable = new QTableWidget();
    mainWindow->pvTable->setColumnCount(4);
    mainWindow->pvTable->setHorizontalHeaderLabels({"PV Name", "VG Name", "Size", "Free"});
    pvLayout->addWidget(mainWindow->pvTable);
    mainWindow->tabWidget->addTab(pvTab, "Physical Volumes");
    
    // VG tab
    QWidget *vgTab = new QWidget();
    QVBoxLayout *vgLayout = new QVBoxLayout(vgTab);
    mainWindow->vgTable = new QTableWidget();
    mainWindow->vgTable->setColumnCount(4);
    mainWindow->vgTable->setHorizontalHeaderLabels({"VG Name", "Size", "Free", "PV Count"});
    vgLayout->addWidget(mainWindow->vgTable);
    mainWindow->tabWidget->addTab(vgTab, "Volume Groups");
    
    // LV tab
    QWidget *lvTab = new QWidget();
    QVBoxLayout *lvLayout = new QVBoxLayout(lvTab);
    mainWindow->lvTable = new QTableWidget();
    mainWindow->lvTable->setColumnCount(4);
    mainWindow->lvTable->setHorizontalHeaderLabels({"LV Name", "VG Name", "Size", "Type"});
    lvLayout->addWidget(mainWindow->lvTable);
    mainWindow->tabWidget->addTab(lvTab, "Logical Volumes");
    
    mainWindow->window->setCentralWidget(mainWindow->tabWidget);
}

static void setupMenuBar(MainWindow *mainWindow) {
    QMenuBar *menuBar = mainWindow->window->menuBar();
    
    // File menu
    QMenu *fileMenu = menuBar->addMenu("&File");
    QAction *refreshAction = fileMenu->addAction("&Refresh");
    QObject::connect(refreshAction, &QAction::triggered, [mainWindow]() {
        refreshTables(mainWindow);
    });
    fileMenu->addSeparator();
    QAction *exitAction = fileMenu->addAction("E&xit");
    QObject::connect(exitAction, &QAction::triggered, mainWindow->window, &QMainWindow::close);
    
    // Operations menu
    QMenu *operationsMenu = menuBar->addMenu("&Operations");
    QAction *createPVAction = operationsMenu->addAction("Create &Physical Volume");
    QAction *createVGAction = operationsMenu->addAction("Create &Volume Group");
    QAction *createLVAction = operationsMenu->addAction("Create &Logical Volume");
    
    // Help menu
    QMenu *helpMenu = menuBar->addMenu("&Help");
    QAction *aboutAction = helpMenu->addAction("&About");
    QObject::connect(aboutAction, &QAction::triggered, [mainWindow]() {
        showAboutDialog(mainWindow);
    });
}

static void setupActions(MainWindow *mainWindow) {
    QToolBar *toolBar = mainWindow->window->addToolBar("Main Toolbar");
    
    QAction *refreshAction = toolBar->addAction("Refresh");
    QObject::connect(refreshAction, &QAction::triggered, [mainWindow]() {
        refreshTables(mainWindow);
    });
    
    toolBar->addSeparator();
    
    QAction *createPVAction = toolBar->addAction("Create PV");
    QObject::connect(createPVAction, &QAction::triggered, [mainWindow]() {
        VolumeEditor *editor = volumeEditor_create(VOLUME_TYPE_PV);
        volumeEditor_exec(editor);
        volumeEditor_destroy(editor);
        refreshTables(mainWindow);
    });
    
    QAction *createVGAction = toolBar->addAction("Create VG");
    QObject::connect(createVGAction, &QAction::triggered, [mainWindow]() {
        VolumeEditor *editor = volumeEditor_create(VOLUME_TYPE_VG);
        volumeEditor_exec(editor);
        volumeEditor_destroy(editor);
        refreshTables(mainWindow);
    });
    
    QAction *createLVAction = toolBar->addAction("Create LV");
    QObject::connect(createLVAction, &QAction::triggered, [mainWindow]() {
        VolumeEditor *editor = volumeEditor_create(VOLUME_TYPE_LV);
        volumeEditor_exec(editor);
        volumeEditor_destroy(editor);
        refreshTables(mainWindow);
    });
}

static void showAboutDialog(MainWindow *mainWindow) {
    QMessageBox::about(mainWindow->window, "About LVM Manager",
                       "LVM Manager 1.0\n\n"
                       "Software realizado por Tomás González Domínguez\n\n"
                       "Iconos: Oxygen Icons (KDE) - LGPL\n"
                       "Imágenes: Pixabay License - Free for commercial use");
}

static void refreshTables(MainWindow *mainWindow) {
    // Clear tables
    mainWindow->disksTable->setRowCount(0);
    mainWindow->pvTable->setRowCount(0);
    mainWindow->vgTable->setRowCount(0);
    mainWindow->lvTable->setRowCount(0);
    
    // Explicitly refresh each table
    disk_utils_refresh_devices(mainWindow->disksTable);
    pv_manager_refresh_list(mainWindow->pvTable);
    vg_manager_refresh_list(mainWindow->vgTable);
    lv_manager_refresh_list(mainWindow->lvTable);
    
    mainWindow->window->statusBar()->showMessage("Datos actualizados", 2000);
}

void mainWindow_refresh(MainWindow* mainWindow) {
    try {
        if (!mainWindow || !mainWindow->tabWidget) {
            LOG_ERROR("Invalid main window structure", false);
            return;
        }
        
        // Refresh all tables
        refreshTables(mainWindow);
        
        // Safety check before accessing current tab
        if (mainWindow->tabWidget) {
            // Get current tab index
            int currentTab = mainWindow->tabWidget->currentIndex();
            LOG_DEBUG(QString("Current tab index: ") + QString::number(currentTab));
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR(QString("Error refreshing main window: ") + e.what(), false);
    }
    catch (...) {
        LOG_ERROR("Unknown error refreshing main window", false);
    }
}

static void setupContextMenus(MainWindow *mainWindow) {
    // Setup context menu for Physical Volumes table
    mainWindow->pvTable->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(mainWindow->pvTable, &QTableWidget::customContextMenuRequested, 
        [mainWindow](const QPoint &pos) {
            QTableWidgetItem *item = mainWindow->pvTable->itemAt(pos);
            if (!item) return;
            
            int row = item->row();
            QString pvName = mainWindow->pvTable->item(row, 0)->text();
            
            QMenu contextMenu(mainWindow->window);
            QAction *removeAction = contextMenu.addAction("Remove PV");
            
            QAction *selectedAction = contextMenu.exec(mainWindow->pvTable->viewport()->mapToGlobal(pos));
            
            if (selectedAction == removeAction) {
                int confirm = QMessageBox::warning(
                    mainWindow->window, 
                    "Confirm Removal", 
                    QString("Are you sure you want to remove physical volume %1?\n\nThis operation cannot be undone!").arg(pvName),
                    QMessageBox::Yes | QMessageBox::No
                );
                
                if (confirm == QMessageBox::Yes) {
                    LOG_INFO("Removing physical volume: " + pvName);
                    pv_manager_remove_pv(pvName.toStdString().c_str());
                    refreshTables(mainWindow);
                }
            }
        }
    );
    
    // Setup context menu for Volume Groups table
    mainWindow->vgTable->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(mainWindow->vgTable, &QTableWidget::customContextMenuRequested, 
        [mainWindow](const QPoint &pos) {
            QTableWidgetItem *item = mainWindow->vgTable->itemAt(pos);
            if (!item) return;
            
            int row = item->row();
            QString vgName = mainWindow->vgTable->item(row, 0)->text();
            
            QMenu contextMenu(mainWindow->window);
            QAction *removeAction = contextMenu.addAction("Remove VG");
            QAction *renameAction = contextMenu.addAction("Rename VG");
            
            QAction *selectedAction = contextMenu.exec(mainWindow->vgTable->viewport()->mapToGlobal(pos));
            
            if (selectedAction == removeAction) {
                int confirm = QMessageBox::warning(
                    mainWindow->window, 
                    "Confirm Removal", 
                    QString("Are you sure you want to remove volume group %1?\n\nAll logical volumes in this group will be lost!").arg(vgName),
                    QMessageBox::Yes | QMessageBox::No
                );
                
                if (confirm == QMessageBox::Yes) {
                    LOG_INFO("Removing volume group: " + vgName);
                    vg_manager_remove_vg(vgName.toStdString().c_str());
                    refreshTables(mainWindow);
                }
            }
            else if (selectedAction == renameAction) {
                bool ok;
                QString newName = QInputDialog::getText(
                    mainWindow->window, 
                    "Rename Volume Group",
                    "Enter new name for volume group " + vgName + ":",
                    QLineEdit::Normal,
                    vgName,
                    &ok
                );
                
                if (ok && !newName.isEmpty()) {
                    LOG_INFO("Renaming volume group: " + vgName + " to " + newName);
                    vg_manager_rename_vg(vgName.toStdString().c_str(), newName.toStdString().c_str());
                    refreshTables(mainWindow);
                }
            }
        }
    );
    
    // Setup context menu for Logical Volumes table
    mainWindow->lvTable->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(mainWindow->lvTable, &QTableWidget::customContextMenuRequested, 
        [mainWindow](const QPoint &pos) {
            QTableWidgetItem *item = mainWindow->lvTable->itemAt(pos);
            if (!item) return;
            
            int row = item->row();
            QString lvName = mainWindow->lvTable->item(row, 0)->text();
            QString vgName = mainWindow->lvTable->item(row, 1)->text();
            
            QMenu contextMenu(mainWindow->window);
            QAction *removeAction = contextMenu.addAction("Remove LV");
            QAction *renameAction = contextMenu.addAction("Rename LV");
            QAction *resizeAction = contextMenu.addAction("Resize LV");
            
            QAction *selectedAction = contextMenu.exec(mainWindow->lvTable->viewport()->mapToGlobal(pos));
            
            if (selectedAction == removeAction) {
                int confirm = QMessageBox::warning(
                    mainWindow->window, 
                    "Confirm Removal", 
                    QString("Are you sure you want to remove logical volume %1/%2?\n\nAll data on this volume will be lost!").arg(vgName).arg(lvName),
                    QMessageBox::Yes | QMessageBox::No
                );
                
                if (confirm == QMessageBox::Yes) {
                    LOG_INFO("Removing logical volume: " + vgName + "/" + lvName);
                    lv_manager_remove_lv(vgName.toStdString().c_str(), lvName.toStdString().c_str());
                    refreshTables(mainWindow);
                }
            }
            else if (selectedAction == renameAction) {
                bool ok;
                QString newName = QInputDialog::getText(
                    mainWindow->window, 
                    "Rename Logical Volume",
                    "Enter new name for logical volume " + lvName + ":",
                    QLineEdit::Normal,
                    lvName,
                    &ok
                );
                
                if (ok && !newName.isEmpty()) {
                    LOG_INFO("Renaming logical volume: " + lvName + " to " + newName);
                    lv_manager_rename_lv(vgName.toStdString().c_str(), lvName.toStdString().c_str(), newName.toStdString().c_str());
                    refreshTables(mainWindow);
                }
            }
            else if (selectedAction == resizeAction) {
                // Get current size
                QString sizeStr = mainWindow->lvTable->item(row, 2)->text();
                sizeStr = sizeStr.split(".")[0]; // Remove decimal portion if any
                int currentSize = sizeStr.toInt();
                
                bool ok;
                int newSize = QInputDialog::getInt(
                    mainWindow->window, 
                    "Resize Logical Volume",
                    "Enter new size (MB) for logical volume " + lvName + ":",
                    currentSize,
                    1, 1000000, 1,
                    &ok
                );
                
                if (ok) {
                    LOG_INFO("Resizing logical volume: " + vgName + "/" + lvName + " to " + QString::number(newSize) + " MB");
                    lv_manager_resize_lv(vgName.toStdString().c_str(), lvName.toStdString().c_str(), newSize);
                    refreshTables(mainWindow);
                }
            }
        }
    );
    
    // Setup context menu for Physical Disks table (simpler, just for consistency)
    mainWindow->disksTable->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(mainWindow->disksTable, &QTableWidget::customContextMenuRequested, 
        [mainWindow](const QPoint &pos) {
            QTableWidgetItem *item = mainWindow->disksTable->itemAt(pos);
            if (!item) return;
            
            int row = item->row();
            QString deviceName = mainWindow->disksTable->item(row, 0)->text();
            
            QMenu contextMenu(mainWindow->window);
            QAction *createPVAction = contextMenu.addAction("Create PV from this disk");
            
            QAction *selectedAction = contextMenu.exec(mainWindow->disksTable->viewport()->mapToGlobal(pos));
            
            if (selectedAction == createPVAction) {
                LOG_INFO("Creating PV from disk: " + deviceName);
                pv_manager_create_pv(deviceName.toStdString().c_str(), 0);
                refreshTables(mainWindow);
            }
        }
    );
}