#include "shortcuteditdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>

ShortcutEditDialog::ShortcutEditDialog(const QString& actionName,
                                       const QKeySequence& currentShortcut,
                                       QWidget* parent)
    : QDialog(parent)
    , m_keyLineEdit(nullptr)
    , m_btnOK(nullptr)
    , m_btnClear(nullptr)
    , m_btnCancel(nullptr)
    , m_lblActionName(nullptr)
    , m_lblCurrentShortcut(nullptr)
    , m_shortcut(currentShortcut)
    , m_recordingKeys(true)
    , m_keyCount(0)
    , m_modifiers(Qt::NoModifier)
{
    setWindowTitle(tr("编辑快捷键"));
    setModal(true);
    initializeUI();

    // 设置功能名称
    if (m_lblActionName) {
        m_lblActionName->setText(tr("功能: ") + actionName);
    }

    // 设置当前快捷键
    updateShortcutDisplay();

    // 聚焦到输入框
    if (m_keyLineEdit) {
        m_keyLineEdit->setFocus();
    }
}

QKeySequence ShortcutEditDialog::getShortcut() const
{
    return m_shortcut;
}

void ShortcutEditDialog::initializeUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // 功能名称标签
    m_lblActionName = new QLabel(this);
    m_lblActionName->setWordWrap(true);
    m_lblActionName->setStyleSheet("font-weight: bold; font-size: 12px;");
    mainLayout->addWidget(m_lblActionName);

    // 当前快捷键标签
    m_lblCurrentShortcut = new QLabel(this);
    m_lblCurrentShortcut->setWordWrap(true);
    mainLayout->addWidget(m_lblCurrentShortcut);

    // 使用说明
    QLabel* lblInstruction = new QLabel(
        tr("使用方法：点击下方输入框，然后直接按下键盘上的快捷键组合\n"
           "例如：按住Ctrl键不放，再按C键，然后同时松开"),
        this
    );
    lblInstruction->setStyleSheet("color: #0066cc; background-color: #e6f3ff; padding: 8px; border-radius: 4px;");
    lblInstruction->setWordWrap(true);
    mainLayout->addWidget(lblInstruction);

    // 快捷键输入框（只读，用于显示捕获的快捷键）
    m_keyLineEdit = new QLineEdit(this);
    m_keyLineEdit->setReadOnly(true);
    m_keyLineEdit->setStyleSheet(
        "QLineEdit { "
        "  font-size: 14px; "
        "  padding: 8px; "
        "  border: 2px solid #4a90e2; "
        "  border-radius: 4px; "
        "  background-color: #f0f8ff; "
        "  font-weight: bold; "
        "}"
    );
    m_keyLineEdit->setFocusPolicy(Qt::StrongFocus);
    m_keyLineEdit->setPlaceholderText(tr("点击此处后按下快捷键..."));
    mainLayout->addWidget(m_keyLineEdit);

    // 提示标签
    QLabel* lblHint = new QLabel(
        tr("提示：输入框会自动捕获您按下的快捷键组合\n"
           "如果输入框显示了快捷键，点击确定即可保存"),
        this
    );
    lblHint->setStyleSheet("color: gray; font-style: italic; font-size: 10px;");
    lblHint->setWordWrap(true);
    mainLayout->addWidget(lblHint);

    // 按钮布局
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    m_btnClear = new QPushButton(tr("清除"), this);
    buttonLayout->addWidget(m_btnClear);

    m_btnOK = new QPushButton(tr("确定"), this);
    m_btnOK->setDefault(true);
    m_btnOK->setMinimumWidth(80);
    buttonLayout->addWidget(m_btnOK);

    m_btnCancel = new QPushButton(tr("取消"), this);
    m_btnCancel->setMinimumWidth(80);
    buttonLayout->addWidget(m_btnCancel);

    mainLayout->addLayout(buttonLayout);

    // 连接信号
    connect(m_btnOK, &QPushButton::clicked,
            this, &ShortcutEditDialog::on_btnOK_clicked);
    connect(m_btnClear, &QPushButton::clicked,
            this, &ShortcutEditDialog::on_btnClear_clicked);
    connect(m_btnCancel, &QPushButton::clicked,
            this, &ShortcutEditDialog::on_btnCancel_clicked);

    setLayout(mainLayout);
}

void ShortcutEditDialog::updateShortcutDisplay()
{
    if (m_keyLineEdit) {
        if (m_shortcut.isEmpty()) {
            m_keyLineEdit->clear();
            m_keyLineEdit->setPlaceholderText(tr("点击此处后按下快捷键..."));
        } else {
            m_keyLineEdit->setText(m_shortcut.toString(QKeySequence::NativeText));
        }
    }

    if (m_lblCurrentShortcut) {
        if (m_shortcut.isEmpty()) {
            m_lblCurrentShortcut->setText(tr("当前快捷键: 无"));
        } else {
            m_lblCurrentShortcut->setText(tr("当前快捷键: ") + m_shortcut.toString(QKeySequence::NativeText));
        }
    }
}

void ShortcutEditDialog::keyPressEvent(QKeyEvent* event)
{
    // 只有当输入框有焦点时才捕获快捷键
    if (!m_keyLineEdit || !m_keyLineEdit->hasFocus()) {
        QDialog::keyPressEvent(event);
        return;
    }

    int key = event->key();

    // 忽略修饰键本身
    if (key == Qt::Key_Control || key == Qt::Key_Shift ||
        key == Qt::Key_Alt || key == Qt::Key_Meta) {
        QDialog::keyPressEvent(event);
        return;
    }

    // 获取修饰键
    Qt::KeyboardModifiers modifiers = event->modifiers();
    int keyInt = key;

    // 组合修饰键
    if (modifiers & Qt::ControlModifier) {
        keyInt |= Qt::CTRL;
    }
    if (modifiers & Qt::ShiftModifier) {
        keyInt |= Qt::SHIFT;
    }
    if (modifiers & Qt::AltModifier) {
        keyInt |= Qt::ALT;
    }
    if (modifiers & Qt::MetaModifier) {
        keyInt |= Qt::META;
    }

    // 创建新的快捷键
    m_shortcut = QKeySequence(keyInt);

    // 更新显示
    updateShortcutDisplay();

    // 接受事件，不继续传递
    event->accept();
}

void ShortcutEditDialog::on_keySequenceEdit_shortcutChanged(const QKeySequence& shortcut)
{
    // 这个方法不再使用，保留是为了兼容接口
    Q_UNUSED(shortcut);
}

void ShortcutEditDialog::on_btnOK_clicked()
{
    accept();
}

void ShortcutEditDialog::on_btnClear_clicked()
{
    m_shortcut = QKeySequence();
    updateShortcutDisplay();
}

void ShortcutEditDialog::on_btnCancel_clicked()
{
    reject();
}
