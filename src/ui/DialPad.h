#pragma once

#include <QWidget>
#include <QLineEdit>

class DialPad : public QWidget {
    Q_OBJECT

public:
    explicit DialPad(QWidget *parent = nullptr);
    QString currentNumber() const;
    void clear();

signals:
    void digitPressed(const QString &digit);
    void callRequested(const QString &number);

private:
    void setupUi();
    QLineEdit *m_numberEdit;
};
