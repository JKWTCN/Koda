#include "appsettings.h"
#include <QHash>

AppSettings::AppSettings()
{
    // 使用 INI 格式存储配置文件
    // 组织名和应用程序名用于确定配置文件位置
    m_settings = new QSettings("ClassifyImage", "ClassifyImage");
}

AppSettings::~AppSettings()
{
    delete m_settings;
}

AppSettings& AppSettings::instance()
{
    static AppSettings instance;
    return instance;
}

// ==================== 分类路径设置 ====================

QString AppSettings::getKeyPath(int index) const
{
    if (index < 0 || index > 9) {
        return QString();
    }
    return m_settings->value(QString("KeyPath%1").arg(index), QString()).toString();
}

void AppSettings::setKeyPath(int index, const QString& path)
{
    if (index >= 0 && index <= 9) {
        m_settings->setValue(QString("KeyPath%1").arg(index), path);
    }
}

// ==================== 行为设置 ====================

bool AppSettings::getAutoNextCheck() const
{
    return m_settings->value("auto_next_check", true).toBool();
}

void AppSettings::setAutoNextCheck(bool checked)
{
    m_settings->setValue("auto_next_check", checked);
}

bool AppSettings::getMutKindCheck() const
{
    return m_settings->value("mut_kind_check", false).toBool();
}

void AppSettings::setMutKindCheck(bool checked)
{
    m_settings->setValue("mut_kind_check", checked);
}

bool AppSettings::getControlMainSettingWindowsCheck() const
{
    return m_settings->value("control_main_setting_windows_check", false).toBool();
}

void AppSettings::setControlMainSettingWindowsCheck(bool checked)
{
    m_settings->setValue("control_main_setting_windows_check", checked);
}

// ==================== 默认路径设置 ====================

bool AppSettings::getDefaultPathCheck() const
{
    return m_settings->value("default_path_check", false).toBool();
}

void AppSettings::setDefaultPathCheck(bool checked)
{
    m_settings->setValue("default_path_check", checked);
}

QString AppSettings::getDefaultPath() const
{
    return m_settings->value("default_path", QString()).toString();
}

void AppSettings::setDefaultPath(const QString& path)
{
    m_settings->setValue("default_path", path);
}

// ==================== 文件排序设置 ====================

int AppSettings::getFileOrderCombo() const
{
    return m_settings->value("file_order_combo", 0).toInt();
}

void AppSettings::setFileOrderCombo(int index)
{
    m_settings->setValue("file_order_combo", index);
}

// ==================== 快捷键设置 ====================

QString AppSettings::getShortcut(const QString& actionId) const
{
    if (actionId.isEmpty()) {
        return QString();
    }
    return m_settings->value("Shortcuts/" + actionId, getActionIdDefaultShortcut(actionId)).toString();
}

void AppSettings::setShortcut(const QString& actionId, const QString& shortcut)
{
    if (actionId.isEmpty()) {
        return;
    }
    m_settings->setValue("Shortcuts/" + actionId, shortcut);
}

void AppSettings::resetShortcut(const QString& actionId)
{
    if (actionId.isEmpty()) {
        return;
    }
    // 移除自定义快捷键，下次读取时会使用默认值
    m_settings->remove("Shortcuts/" + actionId);
}

void AppSettings::resetAllShortcuts()
{
    // 移除所有快捷键设置
    m_settings->remove("Shortcuts");
}

QString AppSettings::getActionIdDefaultShortcut(const QString& actionId) const
{
    // 返回各个功能的默认快捷键
    static const QHash<QString, QString> defaultShortcuts = {
        {"OpenImage", "Ctrl+O"},
        {"OpenFolder", "Ctrl+F"},
        {"PreviousImage", "Left"},
        {"NextImage", "Right"},
        {"Crop", "Ctrl+C"},
        {"CopyToClipboard", "Ctrl+Shift+C"},
        {"Settings", "Ctrl+S"},
        {"SystemOpen", ""},
        {"Exit", "Ctrl+Q"}
    };

    return defaultShortcuts.value(actionId, QString());
}

void AppSettings::sync()
{
    m_settings->sync();
}
