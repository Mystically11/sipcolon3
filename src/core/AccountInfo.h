#pragma once

#include <QString>

/**
 * holds everything needed to identify and connect a sip account
 * everything is stored in qsettings, other than the password which goes in the keychain yay #secure
 */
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