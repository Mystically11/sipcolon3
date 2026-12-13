#include "CallBanner.h"

#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMouseEvent>
#include <QToolButton>
#include <QVBoxLayout>

CallBanner::CallBanner(QWidget *parent)
    : QFrame(parent)
{
    setObjectName("CallBanner");
    setStyleSheet(
        "#CallBanner {"
        "  background: rgba(39, 174, 96, 0.15);"
        "  border: none;"
        "  border-bottom: 1px solid rgba(39, 174, 96, 0.45);"
        "}");
    setCursor(Qt::PointingHandCursor);
    setToolTip("Return to call");

    auto *icon = new QLabel(this);
    icon->setPixmap(QIcon::fromTheme("call-start").pixmap(22, 22));

    m_caller = new QLabel(this);
    QFont callerFont = m_caller->font();
    callerFont.setBold(true);
    m_caller->setFont(callerFont);

    m_status = new QLabel(this);
    QFont statusFont = m_status->font();
    statusFont.setPointSizeF(statusFont.pointSizeF() * 0.9);
    m_status->setFont(statusFont);
    m_status->setForegroundRole(QPalette::PlaceholderText);

    auto *text = new QVBoxLayout;
    text->setSpacing(2);
    text->addWidget(m_caller);
    text->addWidget(m_status);

    m_muteBtn = makeButton("microphone-sensitivity-muted", "Mute", true);
    connect(m_muteBtn, &QToolButton::clicked, this, &CallBanner::muteClicked);

    m_holdBtn = makeButton("media-playback-pause", "Hold", true);
    connect(m_holdBtn, &QToolButton::clicked, this, &CallBanner::holdClicked);

    auto *hangupBtn = makeButton("call-stop", "Hangup", false);
    connect(hangupBtn, &QToolButton::clicked, this, &CallBanner::hangupClicked);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 8, 8, 8);
    layout->setSpacing(10);
    layout->addWidget(icon);
    layout->addLayout(text, 1);
    layout->addWidget(m_muteBtn);
    layout->addWidget(m_holdBtn);
    layout->addWidget(hangupBtn);

    hide();
}

QToolButton *CallBanner::makeButton(const QString &icon, const QString &label, bool checkable) {
    auto *btn = new QToolButton(this);
    btn->setIcon(QIcon::fromTheme(icon));
    btn->setToolTip(label);
    btn->setAccessibleName(label);
    btn->setCheckable(checkable);
    btn->setAutoRaise(true);
    btn->setCursor(Qt::ArrowCursor);
    return btn;
}

void CallBanner::setCaller(const QString &displayName) {
    m_caller->setText(displayName);
}

void CallBanner::setStatus(const QString &text) {
    m_status->setText(text);
}

void CallBanner::setMuted(bool muted) {
    m_muteBtn->setChecked(muted);
}

void CallBanner::setHeld(bool held) {
    m_holdBtn->setChecked(held);
}

void CallBanner::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && rect().contains(event->position().toPoint()))
        emit returnClicked();
    QFrame::mouseReleaseEvent(event);
}
