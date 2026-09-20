#pragma once
#include <QString>

struct ConnectionProfile {
    int id;
    QString name;
    QString host;
    int port;
    QString username;
    QString password; // В реальном проекте хранить зашифрованным!
    QString domain;
    int width;
    int height;
    bool fullscreen;
    
    ConnectionProfile() 
        : id(0), port(3389), width(1280), height(720), fullscreen(false) {}
};
