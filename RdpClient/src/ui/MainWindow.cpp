#include "MainWindow.h"
#include <QMessageBox>
#include <QSplitter>
#include <QGroupBox>
#include <QFormLayout>
#include <QCheckBox>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), 
      m_rdpClient(new RdpClient(this)),
      m_dbManager(new DatabaseManager(this)),
      m_currentProfileId(0)
{
    setupUi();
    loadProfiles();
    
    connect(m_rdpClient, &RdpClient::connected, this, &MainWindow::onRdpConnected);
    connect(m_rdpClient, &RdpClient::disconnected, this, &MainWindow::onRdpDisconnected);
    connect(m_rdpClient, &RdpClient::errorOccurred, this, &MainWindow::onRdpError);
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi() {
    setWindowTitle("Linux RDP Client");
    resize(1000, 700);
    
    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);
    
    QHBoxLayout* mainLayout = new QHBoxLayout(m_centralWidget);
    
    // === Левая панель: Список подключений ===
    m_listPanel = new QWidget();
    m_listPanel->setMaximumWidth(250);
    QVBoxLayout* listLayout = new QVBoxLayout(m_listPanel);
    listLayout->setContentsMargins(5,5,5,5);
    
    QLabel* listTitle = new QLabel("Подключения");
    listTitle->setFont(QFont("Sans", 12, QFont::Bold));
    
    m_connectionList = new QListWidget();
    m_btnAdd = new QPushButton("+ Добавить");
    m_btnDelete = new QPushButton("- Удалить");
    m_btnConnect = new QPushButton("Подключиться");
    m_btnConnect->setDefault(true);
    m_btnConnect->setMinimumHeight(40);
    
    listLayout->addWidget(listTitle);
    listLayout->addWidget(m_connectionList);
    listLayout->addWidget(m_btnAdd);
    listLayout->addWidget(m_btnDelete);
    listLayout->addWidget(m_btnConnect);
    
    // === Правая часть: Настройки или Сессия ===
    m_stackWidget = new QStackedWidget();
    
    // -- Панель настроек --
    m_settingsPanel = new QWidget();
    QVBoxLayout* settingsLayout = new QVBoxLayout(m_settingsPanel);
    
    m_tabs = new QTabWidget();
    
    // Вкладка "Общие"
    m_tabGeneral = new QWidget();
    QFormLayout* formLayout = new QFormLayout(m_tabGeneral);
    formLayout->setLabelAlignment(Qt::AlignRight);
    
    m_editName = new QLineEdit();
    m_editHost = new QLineEdit();
    m_editPort = new QLineEdit("3389");
    m_editPort->setMaximumWidth(80);
    m_editUser = new QLineEdit();
    m_editPassword = new QLineEdit();
    m_editPassword->setEchoMode(QLineEdit::Password);
    m_editDomain = new QLineEdit();
    m_btnSave = new QPushButton("Сохранить профиль");
    
    formLayout->addRow("Имя:", m_editName);
    formLayout->addRow("Хост:", m_editHost);
    
    QHBoxLayout* portLayout = new QHBoxLayout();
    portLayout->addWidget(m_editPort);
    formLayout->addRow("Порт:", portLayout);
    
    formLayout->addRow("Пользователь:", m_editUser);
    formLayout->addRow("Пароль:", m_editPassword);
    formLayout->addRow("Домен:", m_editDomain);
    formLayout->addRow("", m_btnSave);
    
    // Вкладка "Экран"
    m_tabDisplay = new QWidget();
    QVBoxLayout* displayLayout = new QVBoxLayout(m_tabDisplay);
    
    m_comboResolution = new QComboBox();
    m_comboResolution->addItem("1280x720 (HD)", QVariant(QSize(1280, 720)));
    m_comboResolution->addItem("1920x1080 (Full HD)", QVariant(QSize(1920, 1080)));
    m_comboResolution->addItem("2560x1440 (2K)", QVariant(QSize(2560, 1440)));
    m_comboResolution->addItem("3840x2160 (4K)", QVariant(QSize(3840, 2160)));
    m_comboResolution->setCurrentIndex(1);
    
    m_checkFullscreen = new QCheckBox("Полноэкранный режим");
    
    displayLayout->addWidget(new QLabel("Разрешение:"));
    displayLayout->addWidget(m_comboResolution);
    displayLayout->addSpacing(20);
    displayLayout->addWidget(m_checkFullscreen);
    displayLayout->addStretch();
    
    m_tabs->addTab(m_tabGeneral, "Общие");
    m_tabs->addTab(m_tabDisplay, "Экран");
    
    settingsLayout->addWidget(m_tabs);
    m_stackWidget->addWidget(m_settingsPanel);
    
    // -- Просмотр сессии --
    m_sessionView = new QWidget();
    QVBoxLayout* sessionLayout = new QVBoxLayout(m_sessionView);
    sessionLayout->setContentsMargins(0,0,0,0);
    
    m_renderLabel = new QLabel();
    m_renderLabel->setAlignment(Qt::AlignCenter);
    m_renderLabel->setText("Ожидание подключения...\nЗдесь будет отображаться рабочий стол удаленной машины.");
    m_renderLabel->setStyleSheet("background-color: #1e1e1e; color: #aaaaaa; font-size: 16px;");
    m_renderLabel->setMinimumSize(640, 480);
    
    m_btnDisconnectSession = new QPushButton("Отключиться (Ctrl+Alt+Break)");
    m_btnDisconnectSession->setMaximumWidth(200);
    m_btnDisconnectSession->setAutoDefault(false);
    
    sessionLayout->addWidget(m_renderLabel);
    sessionLayout->addWidget(m_btnDisconnectSession, 0, Qt::AlignCenter);
    m_stackWidget->addWidget(m_sessionView);
    
    // Сборка главного лейаута
    mainLayout->addWidget(m_listPanel, 0);
    mainLayout->addWidget(m_stackWidget, 1);
    
    // Коннекты сигналов/слотов
    connect(m_btnAdd, &QPushButton::clicked, this, &MainWindow::onAddConnection);
    connect(m_btnDelete, &QPushButton::clicked, this, &MainWindow::onDeleteConnection);
    connect(m_btnConnect, &QPushButton::clicked, this, &MainWindow::onConnectClicked);
    connect(m_btnSave, &QPushButton::clicked, this, &MainWindow::onSaveConnection);
    
    connect(m_btnDisconnectSession, &QPushButton::clicked, [this]() {
        m_rdpClient->disconnect();
        switchToListView();
    });
    
    connect(m_connectionList, &QListWidget::currentItemChanged, this, &MainWindow::onConnectionSelected);
}

void MainWindow::loadProfiles() {
    m_connectionList->clear();
    auto profiles = m_dbManager->getAllProfiles();
    
    for (const auto& profile : profiles) {
        QListWidgetItem* item = new QListWidgetItem(profile.name.isEmpty() ? profile.host : profile.name);
        item->setData(Qt::UserRole, profile.id);
        m_connectionList->addItem(item);
    }
}

void MainWindow::onConnectionSelected() {
    QListWidgetItem* currentItem = m_connectionList->currentItem();
    if (!currentItem) return;
    
    int id = currentItem->data(Qt::UserRole).toInt();
    auto profiles = m_dbManager->getAllProfiles();
    
    for (const auto& profile : profiles) {
        if (profile.id == id) {
            m_currentProfileId = profile.id;
            m_editName->setText(profile.name);
            m_editHost->setText(profile.host);
            m_editPort->setText(QString::number(profile.port));
            m_editUser->setText(profile.username);
            m_editPassword->setText(profile.password);
            m_editDomain->setText(profile.domain);
            
            // Настройка экрана
            m_checkFullscreen->setChecked(profile.fullscreen);
            break;
        }
    }
}

void MainWindow::onAddConnection() {
    m_currentProfileId = 0;
    m_editName->clear();
    m_editHost->clear();
    m_editPort->setText("3389");
    m_editUser->clear();
    m_editPassword->clear();
    m_editDomain->clear();
    m_checkFullscreen->setChecked(false);
    m_connectionList->clearSelection();
}

void MainWindow::onDeleteConnection() {
    if (m_currentProfileId <= 0) {
        QMessageBox::warning(this, "Удаление", "Выберите профиль для удаления");
        return;
    }
    
    auto reply = QMessageBox::question(this, "Подтверждение", 
        "Вы уверены, что хотите удалить этот профиль?", 
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        m_dbManager->deleteProfile(m_currentProfileId);
        onAddConnection(); // Сброс формы
        loadProfiles();
    }
}

void MainWindow::onSaveConnection() {
    ConnectionProfile profile;
    profile.id = m_currentProfileId;
    profile.name = m_editName->text();
    profile.host = m_editHost->text();
    profile.port = m_editPort->text().toInt();
    profile.username = m_editUser->text();
    profile.password = m_editPassword->text();
    profile.domain = m_editDomain->text();
    
    QSize res = m_comboResolution->currentData().toSize();
    profile.width = res.width();
    profile.height = res.height();
    profile.fullscreen = m_checkFullscreen->isChecked();
    
    if (profile.host.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите адрес хоста");
        return;
    }
    
    if (m_dbManager->saveProfile(profile)) {
        QMessageBox::information(this, "Успех", "Профиль сохранен");
        m_currentProfileId = profile.id; // Обновляем ID если был создан новый
        loadProfiles();
    } else {
        QMessageBox::critical(this, "Ошибка", "Не удалось сохранить профиль");
    }
}

void MainWindow::onConnectClicked() {
    QString host = m_editHost->text();
    if (host.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите адрес хоста");
        return;
    }
    
    int port = m_editPort->text().toInt();
    QString user = m_editUser->text();
    QString pass = m_editPassword->text();
    
    m_rdpClient->setServer(host, port);
    m_rdpClient->setCredentials(user, pass, m_editDomain->text());
    
    QSize res = m_comboResolution->currentData().toSize();
    m_rdpClient->setResolution(res.width(), res.height());
    m_rdpClient->enableFullscreen(m_checkFullscreen->isChecked());
    
    m_rdpClient->connect();
}

void MainWindow::onRdpConnected() {
    qDebug() << "RDP Connected!";
    switchToSessionView();
    m_renderLabel->setText("Подключено!\nИдет передача данных...");
}

void MainWindow::onRdpDisconnected(int reason) {
    qDebug() << "RDP Disconnected, reason:" << reason;
    QMessageBox::information(this, "RDP", "Сессия завершена");
    switchToListView();
}

void MainWindow::onRdpError(const QString& msg) {
    qCritical() << "RDP Error:" << msg;
    QMessageBox::critical(this, "Ошибка RDP", msg);
    switchToListView();
}

void MainWindow::switchToSessionView() {
    m_stackWidget->setCurrentWidget(m_sessionView);
}

void MainWindow::switchToListView() {
    m_stackWidget->setCurrentWidget(m_settingsPanel);
}
