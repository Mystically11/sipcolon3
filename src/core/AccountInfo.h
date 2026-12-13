#pragma once

#include <QString>

struct AccountInfo {
    QString id;
    QString username;
    QString domain;
    QString transport;
    QString displayName;
    bool autoConnect = true;

    QString label() const {
        return displayName.isEmpty() ? id : displayName;
    }

    static QString makeId(const QString &user, const QString &domain) {
        return user + "@" + domain;
    }
};