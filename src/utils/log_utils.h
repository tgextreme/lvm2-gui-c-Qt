#ifndef LOG_UTILS_H
#define LOG_UTILS_H

#include <QDebug>
#include <QMessageBox>
#include <QString>
#include <iostream>

enum LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR
};

static void log_message(LogLevel level, const QString& message, bool showMessageBox = false) {
    QString prefix;
    
    switch (level) {
        case DEBUG:   prefix = "[DEBUG] "; break;
        case INFO:    prefix = "[INFO] "; break;
        case WARNING: prefix = "[WARNING] "; break;
        case ERROR:   prefix = "[ERROR] "; break;
    }
    
    // Print to terminal
    std::cerr << prefix.toStdString() << message.toStdString() << std::endl;
    
    // Also output to Qt debug system
    if (level == DEBUG)
        qDebug() << message;
    else if (level == INFO)
        qInfo() << message;
    else if (level == WARNING)
        qWarning() << message;
    else if (level == ERROR)
        qCritical() << message;
    
    // Show message box for errors if requested
    if (showMessageBox) {
        if (level == ERROR) {
            QMessageBox::critical(nullptr, "Error", message);
        }
        else if (level == WARNING) {
            QMessageBox::warning(nullptr, "Advertencia", message);
        }
        else if (level == INFO) {
            QMessageBox::information(nullptr, "Información", message);
        }
    }
}

#define LOG_DEBUG(msg) log_message(DEBUG, msg)
#define LOG_INFO(msg, ...) log_message(INFO, msg, ##__VA_ARGS__)
#define LOG_WARNING(msg, ...) log_message(WARNING, msg, ##__VA_ARGS__)
#define LOG_ERROR(msg, ...) log_message(ERROR, msg, ##__VA_ARGS__)

#endif // LOG_UTILS_H