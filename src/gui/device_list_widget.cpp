#include <QWidget>
#include <QListWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QDir>

class DeviceListWidget : public QWidget {
    Q_OBJECT

public:
    DeviceListWidget(QWidget *parent = nullptr) : QWidget(parent) {
        QVBoxLayout *layout = new QVBoxLayout(this);
        QLabel *label = new QLabel("Available Devices:", this);
        deviceList = new QListWidget(this);
        QPushButton *refreshButton = new QPushButton("Refresh", this);

        layout->addWidget(label);
        layout->addWidget(deviceList);
        layout->addWidget(refreshButton);

        connect(refreshButton, &QPushButton::clicked, this, &DeviceListWidget::refreshDeviceList);
        refreshDeviceList();
    }

private slots:
    void refreshDeviceList() {
        deviceList->clear();
        QStringList devices = getAvailableDevices();
        deviceList->addItems(devices);
    }

private:
    QListWidget *deviceList;

    QStringList getAvailableDevices() {
        QStringList devices;
        QDir dir("/dev");
        QStringList filters;
        filters << "sd*" << "nvme*"; // Add more filters as needed
        foreach (QString file, dir.entryList(filters, QDir::Files)) {
            devices << file;
        }
        return devices;
    }
};