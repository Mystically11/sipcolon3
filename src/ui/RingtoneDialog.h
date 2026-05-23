#pragma once

#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include <QSoundEffect>
#include <QLabel>

class RingtoneDialog : public QDialog {
    Q_OBJECT

public:
    explicit RingtoneDialog(QWidget *parent = nullptr);

    QString selectedPath() const;

private slots:
    void onBrowse();
    void onRemove();
    void onPreview();
    void onStopPreview();
    void onRestoreDefault();

private:
    void setupUi();
    void loadRingtones();
    void saveRingtones();
    void selectCurrent();

    QListWidget *m_list;
    QPushButton *m_browseBtn;
    QPushButton *m_removeBtn;
    QPushButton *m_previewBtn;
    QPushButton *m_defaultBtn;
    QLabel *m_currentLabel;

    QSoundEffect *m_preview;
};