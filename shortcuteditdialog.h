#ifndef SHORTCUTEDITDIALOG_H
#define SHORTCUTEDITDIALOG_H

#include <QDialog>
#include <QKeySequence>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QKeyEvent>

/**
 * @brief 快捷键编辑对话框
 *
 * 用于捕获和编辑单个功能的快捷键
 */
class ShortcutEditDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param actionName 功能名称
     * @param currentShortcut 当前快捷键
     * @param parent 父窗口
     */
    explicit ShortcutEditDialog(const QString& actionName,
                               const QKeySequence& currentShortcut,
                               QWidget* parent = nullptr);

    /**
     * @brief 获取设置的快捷键
     * @return 快捷键
     */
    QKeySequence getShortcut() const;

protected:
    /**
     * @brief 键盘事件处理，用于捕获快捷键
     * @param event 键盘事件
     */
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    /**
     * @brief 快捷键改变时的处理
     * @param shortcut 新的快捷键
     */
    void on_keySequenceEdit_shortcutChanged(const QKeySequence& shortcut);

    /**
     * @brief 确定按钮点击
     */
    void on_btnOK_clicked();

    /**
     * @brief 清除按钮点击
     */
    void on_btnClear_clicked();

    /**
     * @brief 取消按钮点击
     */
    void on_btnCancel_clicked();

private:
    /**
     * @brief 初始化UI
     */
    void initializeUI();

    /**
     * @brief 更新快捷键显示
     */
    void updateShortcutDisplay();

    QLineEdit* m_keyLineEdit;  ///< 快捷键输入框
    QPushButton* m_btnOK;
    QPushButton* m_btnClear;
    QPushButton* m_btnCancel;
    QLabel* m_lblActionName;
    QLabel* m_lblCurrentShortcut;
    QKeySequence m_shortcut;

    bool m_recordingKeys;  ///< 是否正在录制按键
    int m_keyCount;        ///< 按键计数
    Qt::KeyboardModifiers m_modifiers;  ///< 修饰键（Ctrl, Shift, Alt等）
};

#endif // SHORTCUTEDITDIALOG_H
