#include "DatabaseManager.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDir>
#include <QDebug>

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
{
    initDatabase();
}

DatabaseManager::~DatabaseManager() {
    if (QSqlDatabase::contains("rdp_profiles")) {
        QSqlDatabase::database("rdp_profiles").close();
    }
}

void DatabaseManager::initDatabase() {
    QString dbPath = QDir::homePath() + "/.config/LinuxRdpClient/profiles.db";
    QDir().mkpath(QFileInfo(dbPath).absolutePath());

    m_db = QSqlDatabase::addDatabase("QSQLITE", "rdp_profiles");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        qCritical() << "Failed to open database:" << m_db.lastError().text();
        return;
    }

    QSqlQuery query(m_db);
    QString createTableSql = R"(
        CREATE TABLE IF NOT EXISTS profiles (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL,
            host TEXT NOT NULL,
            port INTEGER DEFAULT 3389,
            username TEXT,
            password TEXT,
            domain TEXT,
            width INTEGER DEFAULT 1280,
            height INTEGER DEFAULT 720,
            fullscreen INTEGER DEFAULT 0
        )
    )";

    if (!query.exec(createTableSql)) {
        qCritical() << "Failed to create table:" << query.lastError().text();
    } else {
        qDebug() << "Database initialized at:" << dbPath;
    }
}

QList<ConnectionProfile> DatabaseManager::getAllProfiles() {
    QList<ConnectionProfile> profiles;
    
    if (!m_db.isOpen()) return profiles;

    QSqlQuery query(m_db);
    if (!query.exec("SELECT id, name, host, port, username, password, domain, width, height, fullscreen FROM profiles")) {
        qWarning() << "Failed to fetch profiles:" << query.lastError().text();
        return profiles;
    }

    while (query.next()) {
        ConnectionProfile profile;
        profile.id = query.value(0).toInt();
        profile.name = query.value(1).toString();
        profile.host = query.value(2).toString();
        profile.port = query.value(3).toInt();
        profile.username = query.value(4).toString();
        profile.password = query.value(5).toString();
        profile.domain = query.value(6).toString();
        profile.width = query.value(7).toInt();
        profile.height = query.value(8).toInt();
        profile.fullscreen = query.value(9).toBool();
        
        profiles.append(profile);
    }

    return profiles;
}

bool DatabaseManager::saveProfile(const ConnectionProfile& profile) {
    if (!m_db.isOpen()) return false;

    QSqlQuery query(m_db);
    
    if (profile.id > 0) {
        // Обновление существующего
        QString updateSql = R"(
            UPDATE profiles SET 
                name=?, host=?, port=?, username=?, password=?, domain=?, 
                width=?, height=?, fullscreen=?
            WHERE id=?
        )";
        query.prepare(updateSql);
        query.addBindValue(profile.name);
        query.addBindValue(profile.host);
        query.addBindValue(profile.port);
        query.addBindValue(profile.username);
        query.addBindValue(profile.password);
        query.addBindValue(profile.domain);
        query.addBindValue(profile.width);
        query.addBindValue(profile.height);
        query.addBindValue(profile.fullscreen ? 1 : 0);
        query.addBindValue(profile.id);
    } else {
        // Вставка нового
        QString insertSql = R"(
            INSERT INTO profiles (name, host, port, username, password, domain, width, height, fullscreen)
            VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)
        )";
        query.prepare(insertSql);
        query.addBindValue(profile.name);
        query.addBindValue(profile.host);
        query.addBindValue(profile.port);
        query.addBindValue(profile.username);
        query.addBindValue(profile.password);
        query.addBindValue(profile.domain);
        query.addBindValue(profile.width);
        query.addBindValue(profile.height);
        query.addBindValue(profile.fullscreen ? 1 : 0);
    }

    if (!query.exec()) {
        qWarning() << "Failed to save profile:" << query.lastError().text();
        return false;
    }

    return true;
}

bool DatabaseManager::deleteProfile(int id) {
    if (!m_db.isOpen() || id <= 0) return false;

    QSqlQuery query(m_db);
    query.prepare("DELETE FROM profiles WHERE id = ?");
    query.addBindValue(id);

    if (!query.exec()) {
        qWarning() << "Failed to delete profile:" << query.lastError().text();
        return false;
    }

    return true;
}
