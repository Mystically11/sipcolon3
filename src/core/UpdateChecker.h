#pragma once

#include <QObject>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;

class UpdateChecker : public QObject {
    Q_OBJECT

public:
    explicit UpdateChecker(QObject *parent = nullptr);

    void check();

    static QUrl releasesPageUrl();

signals:
    void updateAvailable(const QString &version, const QUrl &url);
    void upToDate();
    void checkFailed(const QString &reason);

private:
    QNetworkAccessManager *m_network;
};
