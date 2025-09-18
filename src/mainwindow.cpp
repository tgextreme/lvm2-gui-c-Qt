#include "mainwindow.h"
#include "gui/volume_editor.h"
#include <QStringList>
#include "utils/disk_utils.h"
#include "lvm/pv_manager.h"
#include "lvm/vg_manager.h"
#include "lvm/lv_manager.h"
#include "utils/log_utils.h"
#include <QLabel>
#include <QPushButton>
#include <QHeaderView>
#include "utils/fs_utils.h"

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

static void setupMenuBar(MainWindow *mainWindow);
static void setupTabWidget(MainWindow *mainWindow);
static void setupActions(MainWindow *mainWindow);
static void showAboutDialog(MainWindow *mainWindow);
static void refreshTables(MainWindow *mainWindow);
static void setupContextMenus(MainWindow *mainWindow);
static void formatSelectedVolume(MainWindow *mainWindow); // Add this line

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
        mainWindow->fsTable = nullptr;
        mainWindow->fsTypeCombo = nullptr;
        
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
    // Create tab widget
    mainWindow->tabWidget = new QTabWidget();
    mainWindow->window->setCentralWidget(mainWindow->tabWidget);
    
    // Create tabs for different views
    QWidget *disksTab = new QWidget();
    QWidget *pvTab = new QWidget();
    QWidget *vgTab = new QWidget();
    QWidget *lvTab = new QWidget();
    QWidget *fsTab = new QWidget();  // New filesystem tab
    
    // Create table widgets for each tab
    mainWindow->disksTable = new QTableWidget();
    mainWindow->disksTable->setColumnCount(4);
    mainWindow->disksTable->setHorizontalHeaderLabels({"Device", "Size", "Status", "Info"});
    
    mainWindow->pvTable = new QTableWidget();
    mainWindow->pvTable->setColumnCount(4);
    mainWindow->pvTable->setHorizontalHeaderLabels({"PV Name", "VG Name", "Size", "Free"});
    
    mainWindow->vgTable = new QTableWidget();
    mainWindow->vgTable->setColumnCount(4);
    mainWindow->vgTable->setHorizontalHeaderLabels({"VG Name", "Size", "Free", "PV Count"});
    
    mainWindow->lvTable = new QTableWidget();
    mainWindow->lvTable->setColumnCount(4);
    mainWindow->lvTable->setHorizontalHeaderLabels({"LV Name", "VG Name", "Size", "Type"});

    // Create filesystem formatting table and layout
    mainWindow->fsTable = new QTableWidget();
    mainWindow->fsTable->setColumnCount(4);
    mainWindow->fsTable->setHorizontalHeaderLabels({"LV Path", "Size", "Current FS", "Status"});
    mainWindow->fsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    mainWindow->fsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    
    // Create filesystem formatting controls
    QVBoxLayout *fsLayout = new QVBoxLayout(fsTab);
    QHBoxLayout *fsControlsLayout = new QHBoxLayout();
    
    // Dropdown for selecting filesystem type
    QLabel *fsTypeLabel = new QLabel("Filesystem Type:");
    mainWindow->fsTypeCombo = new QComboBox();
    mainWindow->fsTypeCombo->addItem("ext3");
    mainWindow->fsTypeCombo->addItem("ext4");
    mainWindow->fsTypeCombo->addItem("btrfs");
    
    // Format button
    QPushButton *formatButton = new QPushButton("Format Selected Volume");
    QObject::connect(formatButton, &QPushButton::clicked, mainWindow->window, [mainWindow]() {
        formatSelectedVolume(mainWindow);
    });
    
    // Add widgets to layout
    fsControlsLayout->addWidget(fsTypeLabel);
    fsControlsLayout->addWidget(mainWindow->fsTypeCombo);
    fsControlsLayout->addWidget(formatButton);
    fsControlsLayout->addStretch(1);
    
    fsLayout->addWidget(mainWindow->fsTable);
    fsLayout->addLayout(fsControlsLayout);
    
    // Set layouts for other tabs
    QVBoxLayout *disksLayout = new QVBoxLayout(disksTab);
    disksLayout->addWidget(mainWindow->disksTable);
    
    QVBoxLayout *pvLayout = new QVBoxLayout(pvTab);
    pvLayout->addWidget(mainWindow->pvTable);
    
    QVBoxLayout *vgLayout = new QVBoxLayout(vgTab);
    vgLayout->addWidget(mainWindow->vgTable);
    
    QVBoxLayout *lvLayout = new QVBoxLayout(lvTab);
    lvLayout->addWidget(mainWindow->lvTable);
    
    // Add tabs to the tab widget
    mainWindow->tabWidget->addTab(disksTab, "Physical Disks");
    mainWindow->tabWidget->addTab(pvTab, "Physical Volumes");
    mainWindow->tabWidget->addTab(vgTab, "Volume Groups");
    mainWindow->tabWidget->addTab(lvTab, "Logical Volumes");
    mainWindow->tabWidget->addTab(fsTab, "Format Filesystem"); // Add the new tab
    
    // Make tables fill their tabs
    mainWindow->disksTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    mainWindow->pvTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    mainWindow->vgTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    mainWindow->lvTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    mainWindow->fsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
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
    mainWindow->fsTable->setRowCount(0);  // Add this line
    
    // Refresh each table
    disk_utils_refresh_devices(mainWindow->disksTable);
    pv_manager_refresh_list(mainWindow->pvTable);
    vg_manager_refresh_list(mainWindow->vgTable);
    lv_manager_refresh_list(mainWindow->lvTable);
    fs_utils_refresh_table(mainWindow->fsTable);  // Add this line
    
    mainWindow->window->statusBar()->showMessage("Data updated", 2000);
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

// Add this function

static void formatSelectedVolume(MainWindow *mainWindow) {
    if (!mainWindow || !mainWindow->fsTable) {
        LOG_ERROR("Invalid main window structure", false);
        return;
    }
    
    // Check if a row is selected
    QTableWidget *table = mainWindow->fsTable;
    QList<QTableWidgetItem*> selectedItems = table->selectedItems();
    
    if (selectedItems.isEmpty()) {
        QMessageBox::warning(mainWindow->window, "No Selection", 
            "Please select a logical volume to format");
        return;
    }
    
    // Get the selected row (using the first selected item's row)
    int row = selectedItems.first()->row();
    
    // Get volume path from the first column of the selected row
    QTableWidgetItem *pathItem = table->item(row, 0);
    if (!pathItem) {
        QMessageBox::warning(mainWindow->window, "Selection Error", 
            "Could not get volume path from selection");
        return;
    }
    
    QString lvPath = pathItem->text();
    
    // Check if the volume is mounted
    QTableWidgetItem *statusItem = table->item(row, 3);
    if (statusItem && statusItem->text() == "Mounted") {
        QMessageBox::warning(mainWindow->window, "Volume Mounted", 
            "The selected volume is currently mounted. Please unmount it first.");
        return;
    }
    
    // Get selected filesystem type
    FilesystemType fsType;
    QString fsName;
    
    switch (mainWindow->fsTypeCombo->currentIndex()) {
        case 0: 
            fsType = FS_TYPE_EXT3; 
            fsName = "ext3";
            break;
        case 1: 
            fsType = FS_TYPE_EXT4; 
            fsName = "ext4";
            break;
        case 2: 
            fsType = FS_TYPE_BTRFS; 
            fsName = "btrfs";
            break;
        default: 
            fsType = FS_TYPE_EXT4; 
            fsName = "ext4";
            break;
    }
    
    // Confirm formatting
    int confirm = QMessageBox::warning(
        mainWindow->window,
        "Format Confirmation",
        QString("Are you sure you want to format %1 with %2?\n\nALL DATA ON THIS VOLUME WILL BE LOST!").arg(lvPath).arg(fsName),
        QMessageBox::Yes | QMessageBox::No
    );
    
    if (confirm != QMessageBox::Yes) {
        LOG_INFO("Format operation cancelled by user");
        return;
    }
    
    LOG_INFO(QString("Formatting %1 with %2").arg(lvPath).arg(fsName));
    
    // Format the volume
    if (fs_utils_format_volume(lvPath.toStdString().c_str(), fsType) == 0) {
        // Refresh the filesystem table
        fs_utils_refresh_table(mainWindow->fsTable);
    }
}