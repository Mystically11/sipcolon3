#pragma once

#include <QString>

struct AccountInfo {
    QString id;
    QString username;
    QString domain;
    QString transport;
    bool autoConnect = true;

    QString displayName() const {
        return username + "@" + domain;
    }

    static QString makeId(const QString &user, const QString &domain) {
        return user + "@" + domain;
    }
};