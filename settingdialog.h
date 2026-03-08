#ifndef SETTINGDIALOG_H
#define SETTINGDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QCheckBox>
#include <QComboBox>
#include <QTableWidget>
#include <QKeySequence>
#include "appsettings.h"

QT_BEGIN_NAMESPACE
namespace Ui { class SettingDialog; }
QT_END_NAMESPACE

/**
 * @brief 设置对话框类
 *
 * 管理应用程序的所有设置项
 */
class SettingDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingDialog(QWidget *parent = nullptr);
    ~SettingDialog();

private slots:
    // 路径选择槽函数
    void choosePath0();
    void choosePath1();
    void choosePath2();
    void choosePath3();
    void choosePath4();
    void choosePath5();
    void choosePath6();
    void choosePath7();
    void choosePath8();
    void choosePath9();
    void chooseDefaultPath();

    // 按钮槽函数
    void on_btnSave_clicked();
    void on_btnCancel_clicked();
    void on_btnReset_clicked();

    // 对话框接受/拒绝
    void accept() override;
    void reject() override;

    // 快捷键管理槽函数
    void on_btnEditShortcut_clicked();
    void on_btnClearShortcut_clicked();
    void on_btnResetAllShortcuts_clicked();

private:
    /**
     * @brief 初始化UI
     */
    void initializeUI();

    /**
     * @brief 从设置加载值
     */
    void loadSettings();

    /**
     * @brief 保存设置
     */
    void saveSettings();

    /**
     * @brief 选择路径
     * @param index 路径索引（0-9）
     */
    void choosePath(int index);

    /**
     * @brief 获取路径输入框
     * @param index 索引（0-9）
     * @return 对应的输入框
     */
    QLineEdit* getPathEdit(int index);

    /**
     * @brief 获取路径选择按钮
     * @param index 索引（0-9）
     * @return 对应的按钮
     */
    QPushButton* getPathButton(int index);

    /**
     * @brief 初始化快捷键表格
     */
    void initializeShortcutTable();

    /**
     * @brief 加载快捷键设置
     */
    void loadShortcuts();

    /**
     * @brief 保存快捷键设置
     */
    void saveShortcuts();

private:
    /**
     * @brief 快捷键动作结构
     */
    struct ShortcutAction {
        QString id;                ///< 功能ID
        QString name;              ///< 功能名称（英文）
        QString displayName;       ///< 显示名称（可翻译）
        QKeySequence defaultShortcut;  ///< 默认快捷键
    };

    Ui::SettingDialog *ui;
    AppSettings* m_settings;

    // 路径输入框数组
    QLineEdit* m_pathEdits[10];
    QPushButton* m_pathButtons[10];

    // 快捷键管理
    QList<ShortcutAction> m_actions;
};

#endif // SETTINGDIALOG_H
