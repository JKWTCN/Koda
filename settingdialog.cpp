#include "settingdialog.h"
#include "ui_settingdialog.h"
#include "shortcuteditdialog.h"
#include <QFileDialog>
#include <QMessageBox>

SettingDialog::SettingDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::SettingDialog)
    , m_settings(&AppSettings::instance())
{
    ui->setupUi(this);
    initializeUI();
    initializeShortcutTable();
    loadSettings();
    loadShortcuts();
}

SettingDialog::~SettingDialog()
{
    delete ui;
}

void SettingDialog::initializeUI()
{
    // 初始化路径输入框数组
    m_pathEdits[0] = ui->editPath0;
    m_pathEdits[1] = ui->editPath1;
    m_pathEdits[2] = ui->editPath2;
    m_pathEdits[3] = ui->editPath3;
    m_pathEdits[4] = ui->editPath4;
    m_pathEdits[5] = ui->editPath5;
    m_pathEdits[6] = ui->editPath6;
    m_pathEdits[7] = ui->editPath7;
    m_pathEdits[8] = ui->editPath8;
    m_pathEdits[9] = ui->editPath9;

    // 初始化路径按钮数组
    m_pathButtons[0] = ui->btnPath0;
    m_pathButtons[1] = ui->btnPath1;
    m_pathButtons[2] = ui->btnPath2;
    m_pathButtons[3] = ui->btnPath3;
    m_pathButtons[4] = ui->btnPath4;
    m_pathButtons[5] = ui->btnPath5;
    m_pathButtons[6] = ui->btnPath6;
    m_pathButtons[7] = ui->btnPath7;
    m_pathButtons[8] = ui->btnPath8;
    m_pathButtons[9] = ui->btnPath9;

    // 连接路径选择按钮的信号
    connect(m_pathButtons[0], &QPushButton::clicked, this, &SettingDialog::choosePath0);
    connect(m_pathButtons[1], &QPushButton::clicked, this, &SettingDialog::choosePath1);
    connect(m_pathButtons[2], &QPushButton::clicked, this, &SettingDialog::choosePath2);
    connect(m_pathButtons[3], &QPushButton::clicked, this, &SettingDialog::choosePath3);
    connect(m_pathButtons[4], &QPushButton::clicked, this, &SettingDialog::choosePath4);
    connect(m_pathButtons[5], &QPushButton::clicked, this, &SettingDialog::choosePath5);
    connect(m_pathButtons[6], &QPushButton::clicked, this, &SettingDialog::choosePath6);
    connect(m_pathButtons[7], &QPushButton::clicked, this, &SettingDialog::choosePath7);
    connect(m_pathButtons[8], &QPushButton::clicked, this, &SettingDialog::choosePath8);
    connect(m_pathButtons[9], &QPushButton::clicked, this, &SettingDialog::choosePath9);

    // 连接默认路径选择按钮的信号
    connect(ui->btnDefaultPath, &QPushButton::clicked, this, &SettingDialog::chooseDefaultPath);

    // 注意：快捷键管理按钮的信号会通过Qt自动连接机制连接，不需要手动连接
    // 因为槽函数命名遵循 on_<objectName>_<signal>() 的命名规则

    // 连接 QDialogButtonBox 的信号
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &SettingDialog::accept);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &SettingDialog::reject);

    // 连接重置按钮
    QPushButton* resetButton = ui->buttonBox->button(QDialogButtonBox::Reset);
    if (resetButton) {
        connect(resetButton, &QPushButton::clicked, this, &SettingDialog::on_btnReset_clicked);
    }

    // 设置对话框属性
    setWindowTitle(tr("设置"));
    setModal(true);
}

void SettingDialog::loadSettings()
{
    // 加载分类路径设置
    for (int i = 0; i < 10; i++) {
        m_pathEdits[i]->setText(m_settings->getKeyPath(i));
    }

    // 加载行为设置
    ui->checkAutoNext->setChecked(m_settings->getAutoNextCheck());
    ui->checkMutKind->setChecked(m_settings->getMutKindCheck());
    ui->checkControlMainWindow->setChecked(m_settings->getControlMainSettingWindowsCheck());

    // 加载默认路径设置
    ui->checkDefaultPath->setChecked(m_settings->getDefaultPathCheck());
    ui->editDefaultPath->setText(m_settings->getDefaultPath());

    // 加载文件排序设置
    ui->comboFileOrder->setCurrentIndex(m_settings->getFileOrderCombo());
}

void SettingDialog::saveSettings()
{
    // 保存分类路径设置
    for (int i = 0; i < 10; i++) {
        m_settings->setKeyPath(i, m_pathEdits[i]->text());
    }

    // 保存行为设置
    m_settings->setAutoNextCheck(ui->checkAutoNext->isChecked());
    m_settings->setMutKindCheck(ui->checkMutKind->isChecked());
    m_settings->setControlMainSettingWindowsCheck(ui->checkControlMainWindow->isChecked());

    // 保存默认路径设置
    m_settings->setDefaultPathCheck(ui->checkDefaultPath->isChecked());
    m_settings->setDefaultPath(ui->editDefaultPath->text());

    // 保存文件排序设置
    m_settings->setFileOrderCombo(ui->comboFileOrder->currentIndex());
}

void SettingDialog::choosePath(int index)
{
    if (index < 0 || index > 9) {
        return;
    }

    QString currentPath = m_pathEdits[index]->text();
    QString folderPath = QFileDialog::getExistingDirectory(
        this,
        tr("选择分类路径"),
        currentPath
    );

    if (!folderPath.isEmpty()) {
        m_pathEdits[index]->setText(folderPath);
    }
}

// ==================== 路径选择槽函数 ====================

void SettingDialog::choosePath0() { choosePath(0); }
void SettingDialog::choosePath1() { choosePath(1); }
void SettingDialog::choosePath2() { choosePath(2); }
void SettingDialog::choosePath3() { choosePath(3); }
void SettingDialog::choosePath4() { choosePath(4); }
void SettingDialog::choosePath5() { choosePath(5); }
void SettingDialog::choosePath6() { choosePath(6); }
void SettingDialog::choosePath7() { choosePath(7); }
void SettingDialog::choosePath8() { choosePath(8); }
void SettingDialog::choosePath9() { choosePath(9); }

void SettingDialog::chooseDefaultPath()
{
    QString currentPath = ui->editDefaultPath->text();
    QString folderPath = QFileDialog::getExistingDirectory(
        this,
        tr("选择默认路径"),
        currentPath
    );

    if (!folderPath.isEmpty()) {
        ui->editDefaultPath->setText(folderPath);
    }
}

// ==================== 按钮槽函数 ====================

void SettingDialog::on_btnSave_clicked()
{
    saveSettings();
    accept();
}

void SettingDialog::on_btnCancel_clicked()
{
    reject();
}

void SettingDialog::on_btnReset_clicked()
{
    // 确认重置
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        tr("确认重置"),
        tr("确定要重置所有设置为默认值吗？"),
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply == QMessageBox::Yes) {
        // 清空所有路径
        for (int i = 0; i < 10; i++) {
            m_pathEdits[i]->clear();
        }

        // 重置为默认值
        ui->checkAutoNext->setChecked(true);
        ui->checkMutKind->setChecked(false);
        ui->checkControlMainWindow->setChecked(false);
        ui->checkDefaultPath->setChecked(false);
        ui->editDefaultPath->clear();
        ui->comboFileOrder->setCurrentIndex(0);
    }
}

// 添加 QDialogButtonBox 的信号连接
void SettingDialog::accept()
{
    saveSettings();
    QDialog::accept();
}

void SettingDialog::reject()
{
    QDialog::reject();
}

// ==================== 快捷键管理实现 ====================

void SettingDialog::initializeShortcutTable()
{
    // 定义所有可配置快捷键的功能
    m_actions = {
        {"OpenImage", "打开图片", tr("打开图片"), QKeySequence(Qt::CTRL + Qt::Key_O)},
        {"OpenFolder", "打开文件夹", tr("打开文件夹"), QKeySequence(Qt::CTRL + Qt::Key_F)},
        {"PreviousImage", "上一张", tr("上一张"), QKeySequence(Qt::Key_Left)},
        {"NextImage", "下一张", tr("下一张"), QKeySequence(Qt::Key_Right)},
        {"Crop", "裁剪", tr("裁剪"), QKeySequence(Qt::CTRL + Qt::Key_C)},
        {"CopyToClipboard", "复制图片到剪切板", tr("复制图片到剪切板"), QKeySequence(Qt::CTRL + Qt::SHIFT + Qt::Key_C)},
        {"Settings", "设置", tr("设置"), QKeySequence(Qt::CTRL + Qt::Key_S)},
        {"SystemOpen", "系统默认打开", tr("系统默认打开"), QKeySequence()},
        {"Exit", "退出", tr("退出"), QKeySequence(Qt::CTRL + Qt::Key_Q)}
    };

    // 设置表格
    ui->tableShortcuts->setRowCount(m_actions.size());
    ui->tableShortcuts->setColumnCount(2);
    ui->tableShortcuts->setHorizontalHeaderLabels({tr("功能名称"), tr("快捷键")});

    for (int i = 0; i < m_actions.size(); ++i) {
        // 功能名称
        QTableWidgetItem* nameItem = new QTableWidgetItem(m_actions[i].displayName);
        nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);
        ui->tableShortcuts->setItem(i, 0, nameItem);

        // 快捷键
        QString shortcutStr = m_settings->getShortcut(m_actions[i].id);
        QKeySequence shortcut(shortcutStr);
        QTableWidgetItem* shortcutItem = new QTableWidgetItem(shortcut.toString(QKeySequence::NativeText));
        shortcutItem->setFlags(shortcutItem->flags() & ~Qt::ItemIsEditable);
        ui->tableShortcuts->setItem(i, 1, shortcutItem);
    }

    ui->tableShortcuts->resizeColumnsToContents();
}

void SettingDialog::loadShortcuts()
{
    // 重新加载所有快捷键
    for (int i = 0; i < m_actions.size(); ++i) {
        QString shortcutStr = m_settings->getShortcut(m_actions[i].id);
        QKeySequence shortcut(shortcutStr);
        ui->tableShortcuts->item(i, 1)->setText(shortcut.toString(QKeySequence::NativeText));
    }
}

void SettingDialog::saveShortcuts()
{
    // 快捷键已经在编辑时直接保存到设置中，这里不需要额外操作
    // 保留此接口以备将来需要
}

void SettingDialog::on_btnEditShortcut_clicked()
{
    int row = ui->tableShortcuts->currentRow();
    if (row < 0 || row >= m_actions.size()) {
        QMessageBox::information(this, tr("提示"), tr("请先选择一行"));
        return;
    }

    const auto& action = m_actions[row];
    QString currentShortcutStr = m_settings->getShortcut(action.id);
    QKeySequence currentShortcut(currentShortcutStr);

    ShortcutEditDialog dlg(action.displayName, currentShortcut, this);
    if (dlg.exec() == QDialog::Accepted) {
        QKeySequence newShortcut = dlg.getShortcut();
        // 使用 PortableText 格式保存，确保跨平台一致性
        QString shortcutStr = newShortcut.toString(QKeySequence::PortableText);

        // 保存到设置
        m_settings->setShortcut(action.id, shortcutStr);

        // 更新表格显示（使用NativeText显示给用户）
        ui->tableShortcuts->item(row, 1)->setText(newShortcut.toString(QKeySequence::NativeText));

        // 立即同步设置到磁盘
        m_settings->sync();
    }
}

void SettingDialog::on_btnClearShortcut_clicked()
{
    int row = ui->tableShortcuts->currentRow();
    if (row < 0 || row >= m_actions.size()) {
        QMessageBox::information(this, tr("提示"), tr("请先选择一行"));
        return;
    }

    const auto& action = m_actions[row];
    m_settings->setShortcut(action.id, QString());
    ui->tableShortcuts->item(row, 1)->setText(QString());
}

void SettingDialog::on_btnResetAllShortcuts_clicked()
{
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        tr("确认重置"),
        tr("确定要重置所有快捷键为默认值吗？"),
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply == QMessageBox::Yes) {
        m_settings->resetAllShortcuts();
        loadShortcuts();
        QMessageBox::information(this, tr("完成"), tr("所有快捷键已重置为默认值"));
    }
}
