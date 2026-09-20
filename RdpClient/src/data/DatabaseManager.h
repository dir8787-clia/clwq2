#pragma once
#include <QObject>
#include <QSqlDatabase>
#include <QList>
#include "ConnectionProfile.h"

class DatabaseManager : public QObject {
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    void initDatabase();
    QList<ConnectionProfile> getAllProfiles();
    bool saveProfile(const ConnectionProfile& profile);
    bool deleteProfile(int id);

private:
    QSqlDatabase m_db;
};
