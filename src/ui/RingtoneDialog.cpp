#include "RingtoneDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include <QSettings>
#include <QDialogButtonBox>

RingtoneDialog::RingtoneDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Ringtone");
    setMinimumSize(400, 300);
    m_preview = new QSoundEffect(this);
    m_preview->setLoopCount(1);
    setupUi();
    loadRingtones();
    selectCurrent();
}

void RingtoneDialog::setupUi() {
    auto *layout = new QVBoxLayout(this);

    m_currentLabel = new QLabel(this);
    layout->addWidget(m_currentLabel);

    auto *mid = new QHBoxLayout();

    m_list = new QListWidget(this);
    mid->addWidget(m_list, 1);

    auto *btnLayout = new QVBoxLayout();

    m_browseBtn = new QPushButton("Add...", this);
    connect(m_browseBtn, &QPushButton::clicked, this, &RingtoneDialog::onBrowse);

    m_removeBtn = new QPushButton("Remove", this);
    connect(m_removeBtn, &QPushButton::clicked, this, &RingtoneDialog::onRemove);

    m_previewBtn = new QPushButton("Preview", this);
    connect(m_previewBtn, &QPushButton::clicked, this, &RingtoneDialog::onPreview);

    m_defaultBtn = new QPushButton("Use Default", this);
    connect(m_defaultBtn, &QPushButton::clicked, this, &RingtoneDialog::onRestoreDefault);

    btnLayout->addWidget(m_browseBtn);
    btnLayout->addWidget(m_removeBtn);
    btnLayout->addWidget(m_previewBtn);
    btnLayout->addWidget(m_defaultBtn);
    btnLayout->addStretch();

    mid->addLayout(btnLayout);
    layout->addLayout(mid);

    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        onStopPreview();
        saveRingtones();
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, [this]() {
        onStopPreview();
        reject();
    });
    layout->addWidget(buttons);
}

void RingtoneDialog::loadRingtones() {
    m_list->clear();

    auto *defaultItem = new QListWidgetItem("Default ringtone", m_list);
    defaultItem->setData(Qt::UserRole, "");

    QSettings s;
    int count = s.beginReadArray("ringtones");
    for (int i = 0; i < count; ++i) {
        s.setArrayIndex(i);
        QString path = s.value("path").toString();
        QString name = QFileInfo(path).fileName();
        auto *item = new QListWidgetItem(name, m_list);
        item->setData(Qt::UserRole, path);
        item->setToolTip(path);
    }
    s.endArray();
}

void RingtoneDialog::selectCurrent() {
    QSettings s;
    QString current = s.value("ringtone/path").toString();

    for (int i = 0; i < m_list->count(); ++i) {
        if (m_list->item(i)->data(Qt::UserRole).toString() == current) {
            m_list->setCurrentRow(i);
            break;
        }
    }

    if (current.isEmpty()) {
        m_currentLabel->setText("Current: Default ringtone");
    } else {
        m_currentLabel->setText("Current: " + QFileInfo(current).fileName());
    }
}

void RingtoneDialog::saveRingtones() {
    auto *item = m_list->currentItem();
    if (!item) return;

    QString path = item->data(Qt::UserRole).toString();

    QSettings s;
    s.setValue("ringtone/path", path);

    s.beginWriteArray("ringtones");
    int idx = 0;
    for (int i = 1; i < m_list->count(); ++i) {
        s.setArrayIndex(idx++);
        s.setValue("path", m_list->item(i)->data(Qt::UserRole).toString());
    }
    s.endArray();
}

void RingtoneDialog::onBrowse() {
    QString path = QFileDialog::getOpenFileName(this,
        "Select Ringtone", QDir::homePath(),
        "Audio Files (*.wav)");

    if (path.isEmpty()) return;

    for (int i = 0; i < m_list->count(); ++i) {
        if (m_list->item(i)->data(Qt::UserRole).toString() == path) {
            m_list->setCurrentRow(i);
            return;
        }
    }

    QString name = QFileInfo(path).fileName();
    auto *item = new QListWidgetItem(name, m_list);
    item->setData(Qt::UserRole, path);
    item->setToolTip(path);
    m_list->setCurrentItem(item);
}

void RingtoneDialog::onRemove() {
    int row = m_list->currentRow();
    if (row <= 0) return;

    delete m_list->takeItem(row);
}

void RingtoneDialog::onPreview() {
    auto *item = m_list->currentItem();
    if (!item) return;

    onStopPreview();

    QString path = item->data(Qt::UserRole).toString();
    if (path.isEmpty()) {
        m_preview->setSource(QUrl("qrc:/sounds/ringtone.wav"));
    } else {
        m_preview->setSource(QUrl::fromLocalFile(path));
    }
    m_preview->play();
}

void RingtoneDialog::onStopPreview() {
    m_preview->stop();
}

void RingtoneDialog::onRestoreDefault() {
    m_list->setCurrentRow(0);
}

QString RingtoneDialog::selectedPath() const {
    auto *item = m_list->currentItem();
    if (!item) return "";
    return item->data(Qt::UserRole).toString();
}