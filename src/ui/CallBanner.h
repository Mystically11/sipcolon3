#pragma once

#include <QFrame>

class QLabel;
class QToolButton;

class CallBanner : public QFrame {
    Q_OBJECT

public:
    explicit CallBanner(QWidget *parent = nullptr);

    void setCaller(const QString &displayName);
    void setStatus(const QString &text);
    void setMuted(bool muted);
    void setHeld(bool held);

signals:
    void returnClicked();
    void muteClicked();
    void holdClicked();
    void hangupClicked();

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QToolButton *makeButton(const QString &icon, const QString &label, bool checkable);

    QLabel *m_caller;
    QLabel *m_status;
    QToolButton *m_muteBtn;
    QToolButton *m_holdBtn;
};
