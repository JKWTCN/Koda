#include "settingdialog.h"
#include "ui_settingdialog.h"
#include <QFileDialog>
#include <QMessageBox>

SettingDialog::SettingDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::SettingDialog)
    , m_settings(&AppSettings::instance())
{
    ui->setupUi(this);
    initializeUI();
    loadSettings();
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
    ui->checkEasterEgg->setChecked(m_settings->getMyGOEasterEggCheck());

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
    m_settings->setMyGOEasterEggCheck(ui->checkEasterEgg->isChecked());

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
        ui->checkEasterEgg->setChecked(false);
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
