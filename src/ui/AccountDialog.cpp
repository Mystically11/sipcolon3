#include "AccountDialog.h"

#include <qt6keychain/keychain.h>

#include <QVBoxLayout>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QLabel>
#include <QSettings>

AccountDialog::AccountDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("SIP Account Settings");
    setMinimumWidth(380);
    setupUi();
}

void AccountDialog::setupUi() {
    auto *layout = new QVBoxLayout(this);

    auto *form = new QFormLayout();

    m_displayName = new QLineEdit(this);
    form->addRow("Display name:", m_displayName);

    m_user = new QLineEdit(this);
    form->addRow("Username:", m_user);

    m_pass = new QLineEdit(this);
    m_pass->setEchoMode(QLineEdit::Password);
    form->addRow("Password:", m_pass);

    m_domain = new QLineEdit(this);
    m_domain->setPlaceholderText("sip.example.com");
    form->addRow("Server:", m_domain);

    m_transport = new QComboBox(this);
    m_transport->addItems({"UDP", "TCP", "TLS"});
    form->addRow("Transport:", m_transport);

    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

void AccountDialog::loadFromSettings() {
    QSettings s;
    m_user->setText(s.value("sip/username").toString());
    m_domain->setText(s.value("sip/domain").toString());
    m_transport->setCurrentText(s.value("sip/transport", "UDP").toString());

    auto *readJob = new QKeychain::ReadPasswordJob("sipcolon3", this);
    readJob->setKey("sip/password");
    connect(readJob, &QKeychain::ReadPasswordJob::finished, this, [=]() {
        m_pass->setText(readJob->textData());
        readJob->deleteLater();
    });
    readJob->start();
}

void AccountDialog::setCredentials(const QString &displayName, const QString &user, const QString &domain, const QString &transport) {
    m_displayName->setText(displayName);
    m_pass->setPlaceholderText("Leave blank to keep current password");
    m_user->setText(user);
    m_domain->setText(domain);
    m_transport->setCurrentText(transport.toUpper());
}

QString AccountDialog::displayName() const { return m_displayName->text().trimmed(); }
QString AccountDialog::username() const { return m_user->text().trimmed(); }
QString AccountDialog::password() const { return m_pass->text(); }
QString AccountDialog::domain() const { return m_domain->text().trimmed(); }
QString AccountDialog::transport() const { return m_transport->currentText(); }
