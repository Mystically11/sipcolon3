#include "ErrorBanner.h"

#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPropertyAnimation>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

ErrorBanner::ErrorBanner(QWidget *parent)
    : QFrame(parent)
{
    setObjectName("ErrorBanner");
    setStyleSheet(
        "#ErrorBanner {"
        "  background: rgba(218, 68, 83, 0.15);"
        "  border: none;"
        "  border-bottom: 1px solid rgba(218, 68, 83, 0.45);"
        "}");

    auto *icon = new QLabel(this);
    icon->setPixmap(QIcon::fromTheme("dialog-warning").pixmap(22, 22));
    icon->setAlignment(Qt::AlignTop);

    m_title = new QLabel(this);
    QFont titleFont = m_title->font();
    titleFont.setBold(true);
    m_title->setFont(titleFont);
    m_title->setWordWrap(true);

    m_detail = new QLabel(this);
    QFont detailFont = m_detail->font();
    detailFont.setPointSizeF(detailFont.pointSizeF() * 0.9);
    m_detail->setFont(detailFont);
    m_detail->setForegroundRole(QPalette::PlaceholderText);
    m_detail->setWordWrap(true);
    m_detail->setTextInteractionFlags(Qt::TextSelectableByMouse);

    auto *text = new QVBoxLayout;
    text->setSpacing(2);
    text->addWidget(m_title);
    text->addWidget(m_detail);

    auto *close = new QToolButton(this);
    close->setIcon(QIcon::fromTheme("window-close"));
    close->setAutoRaise(true);
    close->setToolTip("Dismiss");
    connect(close, &QToolButton::clicked, this, &ErrorBanner::dismiss);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 10, 6, 10);
    layout->setSpacing(10);
    layout->addWidget(icon);
    layout->addLayout(text, 1);
    layout->addWidget(close, 0, Qt::AlignTop);

    m_anim = new QPropertyAnimation(this, "maximumHeight", this);
    m_anim->setDuration(180);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QPropertyAnimation::finished, this, [this]() {
        if (maximumHeight() == 0) {
            hide();
        } else {
            setMaximumHeight(QWIDGETSIZE_MAX);
        }
    });

    m_hideTimer = new QTimer(this);
    m_hideTimer->setSingleShot(true);
    m_hideTimer->setInterval(8000);
    connect(m_hideTimer, &QTimer::timeout, this, &ErrorBanner::dismiss);

    setMaximumHeight(0);
    hide();
}

void ErrorBanner::showMessage(const QString &title, const QString &detail) {
    m_title->setText(title);
    m_detail->setText(detail);
    m_detail->setVisible(!detail.isEmpty());

    if (isHidden()) setMaximumHeight(0);
    show();
    int target = layout()->hasHeightForWidth() ? layout()->heightForWidth(width()) : sizeHint().height();
    animateTo(target);
    m_hideTimer->start();
}

void ErrorBanner::dismiss() {
    m_hideTimer->stop();
    if (isHidden()) return;
    animateTo(0);
}

void ErrorBanner::animateTo(int height) {
    m_anim->stop();
    m_anim->setStartValue(isHidden() ? 0 : this->height());
    m_anim->setEndValue(height);
    m_anim->start();
}
