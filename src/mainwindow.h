#ifndef MAINWINDOW_H
#define MAINWINDOW_H

typedef struct MainWindow MainWindow;

MainWindow* mainWindow_create(void);
void mainWindow_show(MainWindow *window);
void mainWindow_destroy(MainWindow *window);

#endif // MAINWINDOW_H
