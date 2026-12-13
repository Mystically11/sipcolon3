#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QElapsedTimer>

class QGridLayout;
class CallWidget : public QWidget {
    Q_OBJECT

public:
    explicit CallWidget(QWidget *parent = nullptr);
    int elapsed() const { return m_elapsed.isValid() ? m_elapsed.elapsed() / 1000 : 0; }

    void setCallerInfo(const QString &name, const QString &uri);
    void setStateText(const QString &text);
    void startDurationTimer();
    void stopDurationTimer();
    void showIncomingControls(bool incoming);
    void resetMuteHold();
    void toggleMute();
    void toggleHold();

signals:
    void hangupClicked();
    void muteClicked();
    void holdClicked();
    void acceptClicked();
    void declineClicked();
    void dtmfPressed(const QString &digit);
    void callerChanged(const QString &displayName);
    void statusChanged(const QString &text);
    void muteChanged(bool muted);
    void holdChanged(bool held);

private:
    void setupUi();

    QLabel *m_nameLabel;
    QLabel *m_uriLabel;
    QLabel *m_stateLabel;
    QLabel *m_durationLabel;

    QPushButton *m_muteBtn;
    QPushButton *m_holdBtn;
    QPushButton *m_hangupBtn;

    QWidget *m_activeControls;
    QWidget *m_incomingControls;

    QTimer m_tick;
    QElapsedTimer m_elapsed;

    QWidget *m_dtmfPad;
    QPushButton *m_dtmfToggle;
    void buildDtmfPad();
};

