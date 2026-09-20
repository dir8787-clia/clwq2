#pragma once
#include <QObject>

// Заглушка для будущего класса потока RDP
// В текущей реализации логика вынесена в RdpClient::runLoop
class RdpThread : public QThread {
    Q_OBJECT
public:
    explicit RdpThread(QObject *parent = nullptr) : QThread(parent) {}
};
