#pragma once

#include <QWidget>
#include <QListWidget>
#include <QPushButton>

class CallHistory;

class CallHistoryWidget : public QWidget {
    Q_OBJECT

public:
    explicit CallHistoryWidget(CallHistory *history, QWidget *parent = nullptr);

    void setAccountId(const QString &accountId);
    void refresh();

signals:
    void callRequested(const QString &uri);

private:
    void setupUi();

    CallHistory *m_history;
    QString m_accountId;
    QListWidget *m_list;
    QPushButton *m_clearBtn;
};