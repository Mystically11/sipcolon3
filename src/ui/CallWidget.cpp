#include "CallWidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFont>

CallWidget::CallWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    connect(&m_tick, &QTimer::timeout, this, [this]() {
        qint64 s = m_elapsed.elapsed() / 1000;
        m_durationLabel->setText(
            QString("%1:%2").arg(s / 60, 2, 10, QChar('0'))
                            .arg(s % 60, 2, 10, QChar('0')));
        emit statusChanged(m_durationLabel->text());
    });
}

void CallWidget::setupUi() {
    auto *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(16);

    layout->addStretch();

    // caller info
    m_nameLabel = new QLabel("-", this);
    auto nf = m_nameLabel->font();
    nf.setPointSize(22);
    nf.setBold(true);
    m_nameLabel->setFont(nf);
    m_nameLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_nameLabel);

    m_uriLabel = new QLabel(this);
    m_uriLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_uriLabel);

    m_stateLabel = new QLabel("Idle", this);
    m_stateLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_stateLabel);

    m_durationLabel = new QLabel("00:00", this);
    auto df = m_durationLabel->font();
    df.setPointSize(28);
    m_durationLabel->setFont(df);
    m_durationLabel->setAlignment(Qt::AlignCenter);
    m_durationLabel->hide();
    layout->addWidget(m_durationLabel);

    buildDtmfPad();
    layout->addWidget(m_dtmfPad);

    layout->addStretch();

    // active call controls
    const int activeControlsWidth = 80;
    m_activeControls = new QWidget(this);
    auto *acLayout = new QHBoxLayout(m_activeControls);

    m_dtmfToggle = new QPushButton(this);
    m_dtmfToggle->setCheckable(true);
    m_dtmfToggle->setMinimumWidth(activeControlsWidth);
    m_dtmfToggle->setMinimumHeight(44);
    m_dtmfToggle->setToolTip("Keypad");
    m_dtmfToggle->setAccessibleName("Keypad");
    m_dtmfToggle->setIcon(QIcon::fromTheme("input-dialpad"));
    connect(m_dtmfToggle, &QPushButton::clicked, this, [this](bool checked) {
        m_dtmfPad->setVisible(checked);
    });

    m_muteBtn = new QPushButton(this);
    m_muteBtn->setCheckable(true);
    m_muteBtn->setMinimumWidth(activeControlsWidth);
    m_muteBtn->setMinimumHeight(44);
    m_muteBtn->setToolTip("Mute");
    m_muteBtn->setAccessibleName("Mute");
    m_muteBtn->setIcon(QIcon::fromTheme("microphone-sensitivity-muted"));
    connect(m_muteBtn, &QPushButton::clicked, this, &CallWidget::muteClicked);
    connect(m_muteBtn, &QPushButton::toggled, this, &CallWidget::muteChanged);

    m_holdBtn = new QPushButton(this);
    m_holdBtn->setCheckable(true);
    m_holdBtn->setMinimumWidth(activeControlsWidth);
    m_holdBtn->setMinimumHeight(44);
    m_holdBtn->setToolTip("Hold");
    m_holdBtn->setAccessibleName("Hold");
    m_holdBtn->setIcon(QIcon::fromTheme("media-playback-pause"));
    connect(m_holdBtn, &QPushButton::clicked, this, &CallWidget::holdClicked);
    connect(m_holdBtn, &QPushButton::toggled, this, &CallWidget::holdChanged);

    m_hangupBtn = new QPushButton(this);
    m_hangupBtn->setMinimumWidth(activeControlsWidth);
    m_hangupBtn->setMinimumHeight(44);
    m_hangupBtn->setToolTip("Hangup");
    m_hangupBtn->setAccessibleName("Hangup");
    m_hangupBtn->setIcon(QIcon::fromTheme("call-stop"));
    connect(m_hangupBtn, &QPushButton::clicked, this, &CallWidget::hangupClicked);

    acLayout->addWidget(m_dtmfToggle);
    acLayout->addWidget(m_muteBtn);
    acLayout->addWidget(m_holdBtn);
    acLayout->addWidget(m_hangupBtn);
    layout->addWidget(m_activeControls);

    // incoming call controls
    m_incomingControls = new QWidget(this);
    auto *icLayout = new QHBoxLayout(m_incomingControls);

    auto *acceptBtn = new QPushButton(this);
    acceptBtn->setMinimumHeight(52);
    acceptBtn->setToolTip("Accept");
    acceptBtn->setAccessibleName("Accept");
    acceptBtn->setIcon(QIcon::fromTheme("call-start"));
    connect(acceptBtn, &QPushButton::clicked, this, &CallWidget::acceptClicked);

    auto *declineBtn = new QPushButton(this);
    declineBtn->setMinimumHeight(52);
    declineBtn->setToolTip("Decline");
    declineBtn->setAccessibleName("Decline");
    declineBtn->setIcon(QIcon::fromTheme("call-stop"));
    connect(declineBtn, &QPushButton::clicked, this, &CallWidget::declineClicked);

    icLayout->addWidget(acceptBtn);
    icLayout->addWidget(declineBtn);
    layout->addWidget(m_incomingControls);

    m_incomingControls->hide();
}

void CallWidget::setCallerInfo(const QString &name, const QString &uri) {
    m_nameLabel->setText(name.isEmpty() ? uri : name);
    m_uriLabel->setText(uri);
    emit callerChanged(m_nameLabel->text());
}

void CallWidget::setStateText(const QString &text) {
    m_stateLabel->setText(text);
    if (!m_tick.isActive())
        emit statusChanged(text);
}

void CallWidget::startDurationTimer() {
    m_elapsed.start();
    m_tick.start(500);
    m_durationLabel->setText("00:00");
    m_durationLabel->show();
    emit statusChanged(m_durationLabel->text());
}

void CallWidget::stopDurationTimer() {
    m_tick.stop();
    m_durationLabel->hide();
    m_durationLabel->setText("00:00");
}

void CallWidget::showIncomingControls(bool incoming) {
    m_incomingControls->setVisible(incoming);
    m_activeControls->setVisible(!incoming);
}

void CallWidget::resetMuteHold() {
    m_muteBtn->setChecked(false);
    m_holdBtn->setChecked(false);
    m_dtmfToggle->setChecked(false);
    m_dtmfPad->hide();
}

void CallWidget::toggleMute() {
    m_muteBtn->click();
}

void CallWidget::toggleHold() {
    m_holdBtn->click();
}

void CallWidget::buildDtmfPad() {
    m_dtmfPad = new QWidget(this);
    auto *grid = new QGridLayout(m_dtmfPad);
    grid->setSpacing(4);

    const char keys[12] = {'1','2','3','4','5','6','7','8','9','*','0','#'};

    for (int i = 0; i < 12; ++i) {
        auto *btn = new QPushButton(QString(QChar(keys[i])), this);
        btn->setMinimumSize(56, 40);
        btn->setAccessibleName(QString("DTMF %1").arg(QChar(keys[i])));

        QString digit(keys[i]);
        connect(btn, &QPushButton::clicked, this, [this, digit]() {
            emit dtmfPressed(digit);
        });

        grid->addWidget(btn, i / 3, i % 3);
    }

    m_dtmfPad->hide();
}
