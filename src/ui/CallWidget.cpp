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
    layout->addWidget(m_durationLabel);

    layout->addStretch();

    // active call controls
    m_activeControls = new QWidget(this);
    auto *acLayout = new QHBoxLayout(m_activeControls);

    m_muteBtn = new QPushButton("Mute", this);
    m_muteBtn->setCheckable(true);
    m_muteBtn->setMinimumHeight(44);
    connect(m_muteBtn, &QPushButton::clicked, this, &CallWidget::muteClicked);

    m_holdBtn = new QPushButton("Hold", this);
    m_holdBtn->setCheckable(true);
    m_holdBtn->setMinimumHeight(44);
    connect(m_holdBtn, &QPushButton::clicked, this, &CallWidget::holdClicked);

    m_hangupBtn = new QPushButton("Hang Up", this);
    m_hangupBtn->setMinimumHeight(44);
    connect(m_hangupBtn, &QPushButton::clicked, this, &CallWidget::hangupClicked);

    acLayout->addWidget(m_muteBtn);
    acLayout->addWidget(m_holdBtn);
    acLayout->addWidget(m_hangupBtn);
    layout->addWidget(m_activeControls);

    // incoming call controls
    m_incomingControls = new QWidget(this);
    auto *icLayout = new QHBoxLayout(m_incomingControls);

    auto *acceptBtn = new QPushButton("Accept", this);
    acceptBtn->setMinimumHeight(52);
    connect(acceptBtn, &QPushButton::clicked, this, &CallWidget::acceptClicked);

    auto *declineBtn = new QPushButton("Decline", this);
    declineBtn->setMinimumHeight(52);
    connect(declineBtn, &QPushButton::clicked, this, &CallWidget::declineClicked);

    icLayout->addWidget(acceptBtn);
    icLayout->addWidget(declineBtn);
    layout->addWidget(m_incomingControls);

    m_incomingControls->hide();
}

void CallWidget::setCallerInfo(const QString &name, const QString &uri) {
    m_nameLabel->setText(name.isEmpty() ? uri : name);
    m_uriLabel->setText(uri);
}

void CallWidget::setStateText(const QString &text) {
    m_stateLabel->setText(text);
}

void CallWidget::startDurationTimer() {
    m_elapsed.start();
    m_tick.start(500);
    m_durationLabel->setText("00:00");
}

void CallWidget::stopDurationTimer() {
    m_tick.stop();
}

void CallWidget::showIncomingControls(bool incoming) {
    m_incomingControls->setVisible(incoming);
    m_activeControls->setVisible(!incoming);
}

void CallWidget::resetMuteHold() {
    m_muteBtn->setChecked(false);
    m_holdBtn->setChecked(false);
    m_durationLabel->setText("00:00");
}
