#include "DialPad.h"

#include <QVBoxLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFont>
#include <QSizePolicy>

DialPad::DialPad(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

QString DialPad::currentNumber() const {
    return m_numberEdit->text();
}

void DialPad::clear() {
    m_numberEdit->clear();
}

void DialPad::setupUi() {
    auto *layout = new QVBoxLayout(this);

    m_numberEdit = new QLineEdit(this);
    m_numberEdit->setPlaceholderText("Enter number or SIP URI...");
    m_numberEdit->setAlignment(Qt::AlignCenter);
    auto numFont = m_numberEdit->font();
    numFont.setPointSize(18);
    m_numberEdit->setFont(numFont);
    m_numberEdit->setMinimumHeight(48);
    layout->addWidget(m_numberEdit);

    auto *grid = new QGridLayout();
    grid->setSpacing(4);

    struct Key { const char *label; const char *sub; };
    const Key keys[12] = {
        {"1", ""},    {"2", "ABC"},  {"3", "DEF"},
        {"4", "GHI"}, {"5", "JKL"},  {"6", "MNO"},
        {"7", "PQRS"},{"8", "TUV"},  {"9", "WXYZ"},
        {"*", ""},    {"0", "+"},    {"#", ""},
    };

    for (int i = 0; i < 12; ++i) {
        auto *btn = new QPushButton(this);
        btn->setMinimumSize(72, 52);
        btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        QString text = QString(keys[i].label);
        if (keys[i].sub[0]) {
            text += "\n" + QString("<small>%1</small>").arg(keys[i].sub);
        }
        btn->setText(keys[i].label);
        btn->setToolTip(keys[i].sub);

        auto f = btn->font();
        f.setPointSize(16);
        btn->setFont(f);

        QString digit = keys[i].label;
        connect(btn, &QPushButton::clicked, this, [this, digit]() {
            m_numberEdit->insert(digit);
            emit digitPressed(digit);
        });

        grid->addWidget(btn, i / 3, i % 3);
    }

    layout->addLayout(grid);

    auto *bottomRow = new QHBoxLayout();

    auto *backspace = new QPushButton(this);
    backspace->setMinimumHeight(48);
    backspace->setToolTip("Backspace");
    backspace->setAccessibleName("Backspace");
    backspace->setIcon(QIcon::fromTheme("edit-clear"));
    connect(backspace, &QPushButton::clicked, this, [this]() {
        m_numberEdit->backspace();
    });

    auto *callBtn = new QPushButton(this);
    callBtn->setMinimumHeight(48);
    auto cbFont = callBtn->font();
    cbFont.setBold(true);
    callBtn->setFont(cbFont);
    callBtn->setIcon(QIcon::fromTheme("call-start"));
    callBtn->setToolTip("Call");
    callBtn->setAccessibleName("Call");
    callBtn->setDefault(true);

    connect(callBtn, &QPushButton::clicked, this, [this]() {
        auto num = m_numberEdit->text().trimmed();
        if (!num.isEmpty()) emit callRequested(num);
    });

    bottomRow->addWidget(backspace, 1);
    bottomRow->addWidget(callBtn, 3);

    layout->addLayout(bottomRow);

    connect(m_numberEdit, &QLineEdit::returnPressed, this, [this]() {
        auto num = m_numberEdit->text().trimmed();
        if (!num.isEmpty()) emit callRequested(num);
    });
}
