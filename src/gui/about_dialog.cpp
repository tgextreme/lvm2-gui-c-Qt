#include <QDialog>
#include <QLabel>
#include <QVBoxLayout>
#include <QPushButton>
#include "about_dialog.h"

AboutDialog::AboutDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("About LVM Manager");

    QVBoxLayout *layout = new QVBoxLayout(this);

    QLabel *infoLabel = new QLabel("Software created by Tomás González Domínguez", this);
    layout->addWidget(infoLabel);

    QLabel *resourcesLabel = new QLabel("Icons and images used from licensed sources.", this);
    layout->addWidget(resourcesLabel);

    QPushButton *closeButton = new QPushButton("Close", this);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(closeButton);

    setLayout(layout);
}