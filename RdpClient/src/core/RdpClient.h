#pragma once
#include <QObject>
#include <QImage>
#include <QMutex>
#include <QThread>
#include <memory>
#include "RdpContext.h"

class RdpClient : public QObject {
    Q_OBJECT

public:
    explicit RdpClient(QObject *parent = nullptr);
    ~RdpClient() override;

    void setServer(const QString& host, int port = 3389);
    void setCredentials(const QString& user, const QString& password, const QString& domain = "");
    void setResolution(int width, int height);
    void enableFullscreen(bool enable);
    
    bool connect();
    void disconnect();
    bool isConnected() const;

    QImage getFrameBuffer() const;

signals:
    void connected();
    void disconnected(int reason);
    void errorOccurred(const QString& message);
    void frameUpdated(int x, int y, int w, int h);

private slots:
    void runLoop();

private:
    static DWORD verifyCertificateEx(freerdp* instance, const char* host, UINT16 port, 
                                      const char* commonName, const char* subject, 
                                      const char* issuer, const char* fingerprint, DWORD flags);
    static BOOL growBuffer(freerdp* instance, rdpContext* context);
    static BOOL updateSurface(rdpContext* context);
    
    bool initializeContext();
    void cleanupContext();

    freerdp* m_instance;
    RdpContext m_customContext;
    QThread* m_thread;
    
    mutable QMutex m_frameMutex;
    QImage m_frameBuffer;
    
    QString m_host;
    int m_port;
    QString m_user;
    QString m_password;
    QString m_domain;
    int m_width;
    int m_height;
    bool m_fullscreen;
    bool m_running;
};
