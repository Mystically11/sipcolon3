#pragma once

#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include "../core/AccountInfo.h"


class SipManager;
class AccountListDialog : public QDialog {
    Q_OBJECT

public:
    explicit AccountListDialog(SipManager *sip, QWidget *parent = nullptr);

    void loadAccounts();

signals:
    void accountAdded(const AccountInfo &info, const QString &password);
    void accountRemoved(const QString &id);

private slots:
    void onAdd();
    void onEdit();
    void onRemove();

private:
    void setupUi();
    void setRegistrationIcon(QListWidgetItem *item, bool registered);

    SipManager *m_sip;

    QListWidget *m_list;
    QPushButton *m_addBtn;
    QPushButton *m_editBtn;
    QPushButton *m_removeBtn;
};