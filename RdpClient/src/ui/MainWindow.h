#pragma once
#include <QMainWindow>
#include <QListWidget>
#include <QTabWidget>
#include <QStackedWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QVBoxLayout>
#include <QComboBox>
#include <QCheckBox>
#include "core/RdpClient.h"
#include "data/DatabaseManager.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onConnectionSelected();
    void onAddConnection();
    void onDeleteConnection();
    void onSaveConnection();
    void onConnectClicked();
    void onRdpConnected();
    void onRdpDisconnected(int reason);
    void onRdpError(const QString& msg);
    void loadProfiles();

private:
    void setupUi();
    void switchToSessionView();
    void switchToListView();

    QWidget* m_centralWidget;
    QStackedWidget* m_stackWidget;
    
    // Панель списка подключений
    QWidget* m_listPanel;
    QListWidget* m_connectionList;
    QPushButton* m_btnAdd;
    QPushButton* m_btnDelete;
    QPushButton* m_btnConnect;
    
    // Панель настроек
    QWidget* m_settingsPanel;
    QTabWidget* m_tabs;
    
    // Вкладка Общие
    QWidget* m_tabGeneral;
    QLineEdit* m_editName;
    QLineEdit* m_editHost;
    QLineEdit* m_editPort;
    QLineEdit* m_editUser;
    QLineEdit* m_editPassword;
    QLineEdit* m_editDomain;
    QPushButton* m_btnSave;
    
    // Вкладка Экран
    QWidget* m_tabDisplay;
    QComboBox* m_comboResolution;
    QCheckBox* m_checkFullscreen;
    
    // Просмотр сессии
    QWidget* m_sessionView;
    QLabel* m_renderLabel;
    QPushButton* m_btnDisconnectSession;

    RdpClient* m_rdpClient;
    DatabaseManager* m_dbManager;
    int m_currentProfileId;
};
