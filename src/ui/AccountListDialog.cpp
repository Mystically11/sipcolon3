#include "AccountListDialog.h"
#include "AccountDialog.h"
#include "../core/SipManager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSettings>
#include <QMessageBox>
#include <QEventLoop>
#include <qt6keychain/keychain.h>

AccountListDialog::AccountListDialog(SipManager *sip, QWidget *parent)
    : QDialog(parent)
    , m_sip(sip)
{
    setWindowTitle("SIP Accounts");
    setMinimumSize(400, 300);
    setupUi();

    connect(m_sip, &SipManager::registrationState,
            this, [this](const QString &accountId, bool registered) {
        for (int i = 0; i < m_list->count(); ++i) {
            auto *item = m_list->item(i);
            if (item->data(Qt::UserRole).toString() == accountId)
                setRegistrationIcon(item, registered);
        }
    }, Qt::QueuedConnection);
}

void AccountListDialog::setRegistrationIcon(QListWidgetItem *item, bool registered) {
    item->setIcon(QIcon::fromTheme(registered ? "dialog-ok" : "dialog-warning"));
}

void AccountListDialog::setupUi() {
    auto *layout = new QHBoxLayout(this);

    m_list = new QListWidget(this);
    layout->addWidget(m_list, 1);

    auto *btnLayout = new QVBoxLayout();

    m_addBtn = new QPushButton("Add", this);
    m_editBtn = new QPushButton("Edit", this);
    m_removeBtn = new QPushButton("Remove", this);

    connect(m_addBtn, &QPushButton::clicked, this, &AccountListDialog::onAdd);
    connect(m_editBtn, &QPushButton::clicked, this, &AccountListDialog::onEdit);
    connect(m_removeBtn, &QPushButton::clicked, this, &AccountListDialog::onRemove);

    // double click to edit
    connect(m_list, &QListWidget::itemDoubleClicked, this, &AccountListDialog::onEdit);

    btnLayout->addWidget(m_addBtn);
    btnLayout->addWidget(m_editBtn);
    btnLayout->addWidget(m_removeBtn);
    btnLayout->addStretch();

    layout->addLayout(btnLayout);
}

void AccountListDialog::loadAccounts() {
    m_list->clear();

    QSettings s;
    int count = s.beginReadArray("accounts");
    for (int i = 0; i < count; ++i) {
        s.setArrayIndex(i);
        QString id = s.value("id").toString();
        QString name = s.value("displayName").toString();
        auto *item = new QListWidgetItem(name.isEmpty() ? id : name, m_list);
        item->setData(Qt::UserRole, id);
        item->setToolTip(id);

        setRegistrationIcon(item, m_sip->isRegistered(id));
    }
    s.endArray();
}

void AccountListDialog::onAdd() {
    AccountDialog dlg(this);

    if (dlg.exec() == QDialog::Accepted) {
        AccountInfo info;
        info.username = dlg.username();
        info.domain = dlg.domain();
        info.transport = dlg.transport();
        info.displayName = dlg.displayName();
        info.id = AccountInfo::makeId(info.username, info.domain);

        QSettings s;
        int count = s.beginReadArray("accounts");
        s.endArray();

        s.beginWriteArray("accounts");
        s.setArrayIndex(count);
        s.setValue("id", info.id);
        s.setValue("username", info.username);
        s.setValue("domain", info.domain);
        s.setValue("transport", info.transport);
        s.setValue("displayName", info.displayName);
        s.endArray();

        // save password to keychain
        auto *writeJob = new QKeychain::WritePasswordJob("sipcolon3", this);
        writeJob->setKey("password/" + info.id);
        writeJob->setTextData(dlg.password());
        writeJob->start();

        emit accountAdded(info, dlg.password());
        loadAccounts();
    }
}

static QString readStoredPassword(const QString &id) {
    QKeychain::ReadPasswordJob job("sipcolon3");
    job.setAutoDelete(false);
    job.setKey("password/" + id);
    QEventLoop loop;
    QObject::connect(&job, &QKeychain::Job::finished, &loop, &QEventLoop::quit);
    job.start();
    loop.exec();
    return job.textData();
}

void AccountListDialog::onEdit() {
    auto *item = m_list->currentItem();
    if (!item) return;

    QString id = item->data(Qt::UserRole).toString();

    QSettings s;
    int count = s.beginReadArray("accounts");
    int idx = -1;
    AccountInfo info;
    for (int i = 0; i < count; ++i) {
        s.setArrayIndex(i);
        if (s.value("id").toString() == id) {
            idx = i;
            info.id = id;
            info.username = s.value("username").toString();
            info.domain = s.value("domain").toString();
            info.transport = s.value("transport").toString();
            info.displayName = s.value("displayName").toString();
            break;
        }
    }
    s.endArray();

    if (idx < 0) return;

    AccountDialog dlg(this);
    dlg.setCredentials(info.displayName, info.username, info.domain, info.transport);

    if (dlg.exec() == QDialog::Accepted) {
        QString oldId = info.id;

        info.username = dlg.username();
        info.domain = dlg.domain();
        info.transport = dlg.transport();
        info.displayName = dlg.displayName();
        info.id = AccountInfo::makeId(info.username, info.domain);

        s.beginWriteArray("accounts");
        s.setArrayIndex(idx);
        s.setValue("id", info.id);
        s.setValue("username", info.username);
        s.setValue("domain", info.domain);
        s.setValue("transport", info.transport);
        s.setValue("displayName", info.displayName);
        s.endArray();

        QString password = dlg.password();
        if (password.isEmpty())
            password = readStoredPassword(oldId);

        if (!dlg.password().isEmpty() || oldId != info.id) {
            auto *writeJob = new QKeychain::WritePasswordJob("sipcolon3", this);
            writeJob->setKey("password/" + info.id);
            writeJob->setTextData(password);
            writeJob->start();
        }

        if (oldId != info.id) {
            auto *deleteJob = new QKeychain::DeletePasswordJob("sipcolon3", this);
            deleteJob->setKey("password/" + oldId);
            deleteJob->start();
            emit accountRemoved(oldId);
        }
        emit accountAdded(info, password);
        loadAccounts();
    }
}

void AccountListDialog::onRemove() {
    auto *item = m_list->currentItem();
    if (!item) return;

    QString id = item->data(Qt::UserRole).toString();

    auto result = QMessageBox::question(this, "Remove Account",
        QString("Remove account %1?").arg(item->text()));
    if (result != QMessageBox::Yes) return;

    QSettings s;
    int count = s.beginReadArray("accounts");
    QList<AccountInfo> remaining;
    for (int i = 0; i < count; ++i) {
        s.setArrayIndex(i);
        if (s.value("id").toString() != id) {
            AccountInfo a;
            a.id = s.value("id").toString();
            a.username = s.value("username").toString();
            a.domain = s.value("domain").toString();
            a.transport = s.value("transport").toString();
            a.displayName = s.value("displayName").toString();
            remaining.append(a);
        }
    }
    s.endArray();

    s.beginWriteArray("accounts");
    for (int i = 0; i < remaining.size(); ++i) {
        s.setArrayIndex(i);
        s.setValue("id", remaining[i].id);
        s.setValue("username", remaining[i].username);
        s.setValue("domain", remaining[i].domain);
        s.setValue("transport", remaining[i].transport);
        s.setValue("displayName", remaining[i].displayName);
    }
    s.endArray();

    auto *deleteJob = new QKeychain::DeletePasswordJob("sipcolon3", this);
    deleteJob->setKey("password/" + id);
    deleteJob->start();

    emit accountRemoved(id);
    loadAccounts();
}