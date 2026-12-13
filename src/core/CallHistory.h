#pragma once

#include <QObject>
#include <QString>
#include <QList>
#include <QDateTime>
#include <QSqlDatabase>

struct CallRecord {
    int id = 0;
    QString remoteUri;
    QString remoteName;
    QString accountId;
    QString direction;   // "incoming" or "outgoing"
    QString result;      // "answered", "missed", "declined"
    int durationSecs = 0;
    QDateTime timestamp;
};

class CallHistory : public QObject {
    Q_OBJECT

public:
    explicit CallHistory(QObject *parent = nullptr);

    void addRecord(const CallRecord &record);
    QList<CallRecord> records(const QString &accountId, int limit = 50) const;
    void deleteRecord(int id);
    void clearAll(const QString &accountId);

private:
    void initDb();
    QSqlDatabase m_db;
};