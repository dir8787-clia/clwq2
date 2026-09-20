#include "RdpClient.h"
#include <freerdp/freerdp.h>
#include <freerdp/input.h>
#include <freerdp/client/cmdline.h>
#include <freerdp/channels/channels.h>
#include <freerdp/log.h>
#include <QCoreApplication>
#include <QDebug>

#define TAG "RDP.CLIENT"

// Статические методы-коллбэки для FreeRDP
// Они вызываются из нативного потока FreeRDP и должны перекидывать события в Qt поток

// Сигнатура VerifyCertificateEx для FreeRDP 2.11.x
DWORD RdpClient::verifyCertificateEx(freerdp* instance, const char* host, UINT16 port, 
                                      const char* commonName, const char* subject, 
                                      const char* issuer, const char* fingerprint, DWORD flags) {
    Q_UNUSED(instance);
    Q_UNUSED(host);
    Q_UNUSED(port);
    Q_UNUSED(commonName);
    Q_UNUSED(subject);
    Q_UNUSED(issuer);
    Q_UNUSED(fingerprint);
    Q_UNUSED(flags);
    // ВНИМАНИЕ: Всегда возвращает TRUE. В продакшене нужно реализовать проверку через UI
    return 0; // ACCEPT_CERT
}

RdpClient::RdpClient(QObject *parent)
    : QObject(parent), m_instance(nullptr), m_thread(new QThread(this)), 
      m_port(3389), m_width(1280), m_height(720), m_fullscreen(false), m_running(false)
{
    // Перемещаем объект в отдельный поток для неблокирующей работы
    moveToThread(m_thread);
    m_thread->start();
}

RdpClient::~RdpClient() {
    disconnect();
    m_thread->quit();
    m_thread->wait();
}

void RdpClient::setServer(const QString& host, int port) {
    m_host = host;
    m_port = port;
}

void RdpClient::setCredentials(const QString& user, const QString& password, const QString& domain) {
    m_user = user;
    m_password = password;
    m_domain = domain;
}

void RdpClient::setResolution(int width, int height) {
    m_width = width;
    m_height = height;
}

void RdpClient::enableFullscreen(bool enable) {
    m_fullscreen = enable;
}

bool RdpClient::isConnected() const {
    return m_instance != nullptr && m_running;
}

bool RdpClient::connect() {
    if (m_instance) {
        qDebug() << "Already connected";
        return false;
    }

    m_instance = freerdp_new();
    if (!m_instance) {
        emit errorOccurred("Failed to create FreeRDP instance");
        return false;
    }

    // Устанавливаем размер контекста для наших данных
    m_instance->ContextSize = sizeof(RdpContext);
    
    // Привязываем коллбэки жизненного цикла соединения
    m_instance->PreConnect = [](freerdp* inst) -> BOOL {
        auto ctx = GET_CUSTOM_CONTEXT(inst);
        return ctx->clientWrapper->initializeContext() ? TRUE : FALSE;
    };
    
    m_instance->PostConnect = [](freerdp* inst) -> BOOL {
        auto ctx = GET_CUSTOM_CONTEXT(inst);
        // Эмитим сигнал в правильном потоке Qt
        QMetaObject::invokeMethod(ctx->clientWrapper, "connected", Qt::QueuedConnection);
        return TRUE;
    };
    
    m_instance->ContextFree = [](freerdp*, rdpContext*) {
        // Очистка при уничтожении контекста
    };
    
    // Игнорируем проверку сертификатов для демо (в проде нужно диалоговое окно)
    m_instance->VerifyCertificateEx = verifyCertificateEx;

    // Настройка параметров подключения
    rdpSettings* settings = m_instance->settings;
    if (!settings) {
        emit errorOccurred("Failed to get settings");
        freerdp_free(m_instance);
        m_instance = nullptr;
        return false;
    }

    settings->ServerHostname = strdup(m_host.toUtf8().constData());
    settings->ServerPort = m_port;
    settings->Username = strdup(m_user.toUtf8().constData());
    settings->Password = strdup(m_password.toUtf8().constData());
    if (!m_domain.isEmpty()) {
        settings->Domain = strdup(m_domain.toUtf8().constData());
    }
    
    settings->DesktopWidth = m_width;
    settings->DesktopHeight = m_height;
    settings->ColorDepth = 32;
    settings->SupportGraphicsPipeline = TRUE; // Для H.264 если поддерживается
    settings->FastPathOutput = TRUE;
    settings->FastPathInput = TRUE;
    
    // Включаем базовые каналы
    settings->RedirectClipboard = TRUE;
    settings->AudioPlayback = TRUE;

    m_running = true;
    // Запускаем цикл обработки в потоке RDP
    QMetaObject::invokeMethod(this, "runLoop", Qt::QueuedConnection);

    return true;
}

void RdpClient::disconnect() {
    if (!m_instance) return;
    
    m_running = false;
    if (freerdp_shall_disconnect(m_instance) == FALSE) {
        freerdp_disconnect(m_instance);
    }
    cleanupContext();
}

bool RdpClient::initializeContext() {
    RdpContext* ctx = GET_CUSTOM_CONTEXT(m_instance);
    ctx->clientWrapper = this;

    // Инициализация GDI для рендеринга графики
    if (!gdi_init(m_instance, PIXEL_FORMAT_ARGB32)) {
        qDebug() << "Failed to init GDI";
        return FALSE;
    }
    
    ctx->gdi = m_instance->context->gdi;
    return TRUE;
}

void RdpClient::runLoop() {
    if (!m_instance) return;

    qDebug() << "Connecting to" << m_host << ":" << m_port;

    if (!freerdp_connect(m_instance)) {
        unsigned long err = freerdp_get_last_error(m_instance->context);
        QString errorMsg = "Connection failed. Error code: " + QString::number(err);
        
        if (err == FREERDP_ERROR_CONNECT_FAILED) {
            errorMsg += " (Host unreachable or port closed)";
        } else if (err == FREERDP_ERROR_AUTHENTICATION_FAILED) {
            errorMsg += " (Authentication failed)";
        }
        
        emit errorOccurred(errorMsg);
        cleanupContext();
        return;
    }

    qDebug() << "Connected! Entering event loop...";

    while (m_running && freerdp_shall_disconnect(m_instance) == FALSE) {
        HANDLE handles[64];
        DWORD count = freerdp_get_event_handles(m_instance->context, handles, 64);
        
        if (count == 0) {
            qDebug() << "Failed to get event handles";
            break;
        }

        // Ждем события от FreeRDP с таймаутом 10мс
        DWORD waitResult = WaitForMultipleObjects(count, handles, FALSE, 10);
        
        if (waitResult == WAIT_FAILED) {
            qDebug() << "WaitForMultipleObjects failed";
            break;
        }
        
        if (waitResult == WAIT_TIMEOUT) {
            continue;
        }

        // Обрабатываем события
        if (!freerdp_check_event_handles(m_instance->context)) {
            if (freerdp_get_last_error(m_instance->context) == FREERDP_ERROR_SUCCESS)
                continue;
            
            qDebug() << "Event check failed, disconnecting";
            break;
        }
    }

    qDebug() << "Disconnecting...";
    freerdp_disconnect(m_instance);
    emit disconnected(0);
    cleanupContext();
}

void RdpClient::cleanupContext() {
    if (m_instance) {
        gdi_free(m_instance);
        freerdp_free(m_instance);
        m_instance = nullptr;
    }
    m_running = false;
}

QImage RdpClient::getFrameBuffer() const {
    QMutexLocker locker(&m_frameMutex);
    return m_frameBuffer;
}

BOOL RdpClient::growBuffer(freerdp*, rdpContext*) {
    return TRUE;
}

BOOL RdpClient::updateSurface(rdpContext*) {
    return TRUE;
}
