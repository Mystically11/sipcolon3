#pragma once

#include <QFrame>

class QLabel;
class QPropertyAnimation;
class QTimer;

class ErrorBanner : public QFrame {
    Q_OBJECT

public:
    explicit ErrorBanner(QWidget *parent = nullptr);

    void showMessage(const QString &title, const QString &detail = QString());
    void dismiss();

private:
    void animateTo(int height);

    QLabel *m_title;
    QLabel *m_detail;
    QPropertyAnimation *m_anim;
    QTimer *m_hideTimer;
};
