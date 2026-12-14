#include "UpdateChecker.h"

#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QVersionNumber>

static const char *kRepo = "mystically11/sipcolon3";

UpdateChecker::UpdateChecker(QObject *parent)
    : QObject(parent), m_network(new QNetworkAccessManager(this)) {}

QUrl UpdateChecker::releasesPageUrl() {
    return QUrl(QString("https://github.com/%1/releases/latest").arg(kRepo));
}

void UpdateChecker::check() {
    QNetworkRequest request(QUrl(QString("https://api.github.com/repos/%1/releases/latest").arg(kRepo)));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QString("sipcolon3/%1").arg(QCoreApplication::applicationVersion()));
    request.setTransferTimeout(15000);

    auto *reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit checkFailed(reply->errorString());
            return;
        }

        const auto release = QJsonDocument::fromJson(reply->readAll()).object();
        QString tag = release.value("tag_name").toString();
        if (tag.startsWith('v') || tag.startsWith('V')) tag.remove(0, 1);

        const auto latest = QVersionNumber::fromString(tag);
        const auto current = QVersionNumber::fromString(QCoreApplication::applicationVersion());
        if (latest.isNull()) {
            emit checkFailed("Could not read the latest release version.");
            return;
        }

        if (latest > current) {
            QUrl url(release.value("html_url").toString());
            if (!url.isValid() || url.isEmpty()) url = releasesPageUrl();
            emit updateAvailable(latest.toString(), url);
        } else {
            emit upToDate();
        }
    });
}
