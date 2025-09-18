#ifndef DEVICE_LIST_WIDGET_H
#define DEVICE_LIST_WIDGET_H

#include <QWidget>
#include <QListWidget>

class DeviceListWidget : public QWidget {
    Q_OBJECT

public:
    explicit DeviceListWidget(QWidget *parent = nullptr);
    void refreshDeviceList();

private:
    QListWidget *deviceList;

    void populateDeviceList();
};

#endif // DEVICE_LIST_WIDGET_H