#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QTabWidget>
#include <QComboBox>

typedef struct MainWindow {
    QMainWindow *window;
    QTableWidget *disksTable;
    QTableWidget *pvTable;
    QTableWidget *vgTable;
    QTableWidget *lvTable;
    QTabWidget *tabWidget;
    QTableWidget *fsTable;      // New table for filesystem operations
    QComboBox *fsTypeCombo;     // New combo box for filesystem type selection
} MainWindow;

MainWindow* mainWindow_create(void);
void mainWindow_show(MainWindow *window);
void mainWindow_destroy(MainWindow *window);

#endif // MAINWINDOW_H
