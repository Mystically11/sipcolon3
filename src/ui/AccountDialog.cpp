#include "AccountDialog.h"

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

    m_user = new QLineEdit(this);
    m_user->setPlaceholderText("username");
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

    auto *note = new QLabel(
        "<small>Credentials are saved locally via QSettings.</small>", this);
    note->setWordWrap(true);
    layout->addWidget(note);

    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

void AccountDialog::loadFromSettings() {
    QSettings s;
    m_user->setText(s.value("sip/username").toString());

    // TODO put this in a keyring bro storing passwords in plaintext in the big 26 is crazy :skull:
    m_pass->setText(s.value("sip/password").toString());
    m_domain->setText(s.value("sip/domain").toString());
    m_transport->setCurrentText(s.value("sip/transport", "UDP").toString());
}

QString AccountDialog::username() const { return m_user->text().trimmed(); }
QString AccountDialog::password() const { return m_pass->text(); }
QString AccountDialog::domain() const { return m_domain->text().trimmed(); }
QString AccountDialog::transport() const { return m_transport->currentText(); }
