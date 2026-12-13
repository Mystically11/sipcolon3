#include "CallHistoryWidget.h"
#include "../core/CallHistory.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QMessageBox>

CallHistoryWidget::CallHistoryWidget(CallHistory *history, QWidget *parent)
    : QWidget(parent)
    , m_history(history)
{
    setupUi();
}

void CallHistoryWidget::setupUi() {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);

    m_list = new QListWidget(this);
    m_list->setAlternatingRowColors(true);
    layout->addWidget(m_list);

    connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        QString uri = item->data(Qt::UserRole).toString();
        if (!uri.isEmpty()) {
            emit callRequested(uri);
        }
    });

    auto *bottomRow = new QHBoxLayout();
    bottomRow->addStretch();

    m_clearBtn = new QPushButton("Clear History", this);
    connect(m_clearBtn, &QPushButton::clicked, this, [this]() {
        auto result = QMessageBox::question(this, "Clear History",
            QString("Delete all call history for %1?").arg(m_accountId));
        if (result == QMessageBox::Yes) {
            m_history->clearAll(m_accountId);
            refresh();
        }
    });
    bottomRow->addWidget(m_clearBtn);

    layout->addLayout(bottomRow);
}

void CallHistoryWidget::setAccountId(const QString &accountId) {
    m_accountId = accountId;
    refresh();
}

void CallHistoryWidget::refresh() {
    m_list->clear();

    auto records = m_history->records(m_accountId, 100);
    for (const auto &r : records) {
        QString name = r.remoteName.isEmpty() ? r.remoteUri : r.remoteName;
        QString dirIcon = (r.direction == "incoming") ? "↓" : "↑";
        QString resultText;

        if (r.result == "missed") {
            resultText = "Missed";
        } else if (r.result == "declined") {
            resultText = "Declined";
        } else if (r.result == "failed") {
            resultText = "Failed";
        } else {
            int m = r.durationSecs / 60;
            int s = r.durationSecs % 60;
            resultText = QString("%1:%2")
                .arg(m, 2, 10, QChar('0'))
                .arg(s, 2, 10, QChar('0'));
        }

        QString timeStr = r.timestamp.toString("dd MMM hh:mm");
        QString text = QString("%1 %2  -  %3  (%4)").arg(dirIcon, name, resultText, timeStr);

        auto *item = new QListWidgetItem(text, m_list);
        item->setData(Qt::UserRole, r.remoteUri);
        item->setToolTip(r.remoteUri + " via " + r.accountId);

        if (r.result == "missed") {
            item->setForeground(Qt::red);
        }

        if (r.direction == "incoming") {
            item->setIcon(QIcon::fromTheme(r.result == "missed" ? "call-missed" : "call-start"));
        } else {
            item->setIcon(QIcon::fromTheme("call-outgoing"));
        }
    }
}