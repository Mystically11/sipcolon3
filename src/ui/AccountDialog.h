#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>

class AccountDialog : public QDialog {
    Q_OBJECT

public:
    explicit AccountDialog(QWidget *parent = nullptr);

    QString username() const;
    QString password() const;
    QString domain() const;
    QString transport() const;

    void loadFromSettings();

private:
    void setupUi();

    QLineEdit *m_user;
    QLineEdit *m_pass;
    QLineEdit *m_domain;
    QComboBox *m_transport;
};
