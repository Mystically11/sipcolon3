#include "CallHistory.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>

CallHistory::CallHistory(QObject *parent)
    : QObject(parent)
{
    initDb();
}

void CallHistory::initDb() {
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    QString dbPath = dataDir + "/callhistory.db";

    m_db = QSqlDatabase::addDatabase("QSQLITE", "callhistory");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        qWarning() << "[CallHistory] Failed to open database:" << m_db.lastError().text();
        return;
    }

    QSqlQuery q(m_db);
    q.exec(
        "CREATE TABLE IF NOT EXISTS calls ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  remote_uri TEXT NOT NULL,"
        "  remote_name TEXT,"
        "  account_id TEXT,"
        "  direction TEXT NOT NULL,"
        "  result TEXT NOT NULL,"
        "  duration_secs INTEGER DEFAULT 0,"
        "  timestamp DATETIME DEFAULT CURRENT_TIMESTAMP"
        ")"
    );
}

void CallHistory::addRecord(const CallRecord &record) {
    QSqlQuery q(m_db);
    q.prepare(
        "INSERT INTO calls (remote_uri, remote_name, account_id, direction, result, duration_secs, timestamp) "
        "VALUES (:uri, :name, :account, :direction, :result, :duration, :timestamp)"
    );
    q.bindValue(":uri", record.remoteUri);
    q.bindValue(":name", record.remoteName);
    q.bindValue(":account", record.accountId);
    q.bindValue(":direction", record.direction);
    q.bindValue(":result", record.result);
    q.bindValue(":duration", record.durationSecs);
    q.bindValue(":timestamp", record.timestamp.isValid() ? record.timestamp : QDateTime::currentDateTime());

    if (!q.exec()) {
        qWarning() << "[CallHistory] Insert failed:" << q.lastError().text();
    }
}

QList<CallRecord> CallHistory::records(const QString &accountId, int limit) const {
    QList<CallRecord> list;
    QSqlQuery q(m_db);
    q.prepare("SELECT id, remote_uri, remote_name, account_id, direction, result, duration_secs, timestamp "
              "FROM calls WHERE account_id = :account ORDER BY timestamp DESC LIMIT :limit");
    q.bindValue(":account", accountId);
    q.bindValue(":limit", limit);

    if (!q.exec()) {
        qWarning() << "[CallHistory] Query failed:" << q.lastError().text();
        return list;
    }

    while (q.next()) {
        CallRecord r;
        r.id = q.value(0).toInt();
        r.remoteUri = q.value(1).toString();
        r.remoteName = q.value(2).toString();
        r.accountId = q.value(3).toString();
        r.direction = q.value(4).toString();
        r.result = q.value(5).toString();
        r.durationSecs = q.value(6).toInt();
        r.timestamp = q.value(7).toDateTime();
        list.append(r);
    }
    return list;
}

void CallHistory::deleteRecord(int id) {
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM calls WHERE id = :id");
    q.bindValue(":id", id);
    q.exec();
}

void CallHistory::clearAll(const QString &accountId) {
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM calls WHERE account_id = :account");
    q.bindValue(":account", accountId);
    q.exec();
}