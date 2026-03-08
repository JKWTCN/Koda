#ifndef APPSETTINGS_H
#define APPSETTINGS_H

#include <QString>
#include <QSettings>
#include <QVariant>

/**
 * @brief 应用程序设置管理类（单例模式）
 *
 * 该类封装了 QSettings，提供类型安全的接口来管理应用程序配置。
 * 所有设置项都会自动持久化到系统配置文件中。
 */
class AppSettings
{
public:
    /**
     * @brief 获取单例实例
     * @return AppSettings单例对象的引用
     */
    static AppSettings& instance();

    // 禁止拷贝和赋值
    AppSettings(const AppSettings&) = delete;
    AppSettings& operator=(const AppSettings&) = delete;

    // ==================== 分类路径设置 ====================

    /**
     * @brief 获取数字键对应的分类路径
     * @param index 数字键索引（0-9）
     * @return 对应的分类路径，如果未设置则返回空字符串
     */
    QString getKeyPath(int index) const;

    /**
     * @brief 设置数字键对应的分类路径
     * @param index 数字键索引（0-9）
     * @param path 要设置的路径
     */
    void setKeyPath(int index, const QString& path);

    // ==================== 行为设置 ====================

    /**
     * @brief 获取自动切换到下一张图片的设置
     * @return true表示分类后自动切换，false表示不自动切换
     */
    bool getAutoNextCheck() const;

    /**
     * @brief 设置自动切换到下一张图片
     * @param checked true表示自动切换，false表示不自动切换
     */
    void setAutoNextCheck(bool checked);

    /**
     * @brief 获取多种类分类模式设置
     * @return true表示启用多种类模式，false表示不启用
     */
    bool getMutKindCheck() const;

    /**
     * @brief 设置多种类分类模式
     * @param checked true表示启用，false表示不启用
     */
    void setMutKindCheck(bool checked);

    /**
     * @brief 获取设置窗口模式
     * @return true表示非模态窗口，false表示模态窗口
     */
    bool getControlMainSettingWindowsCheck() const;

    /**
     * @brief 设置设置窗口模式
     * @param checked true表示非模态，false表示模态
     */
    void setControlMainSettingWindowsCheck(bool checked);

    // ==================== 默认路径设置 ====================

    /**
     * @brief 获取默认路径自动移动设置
     * @return true表示启用默认路径自动移动，false表示不启用
     */
    bool getDefaultPathCheck() const;

    /**
     * @brief 设置默认路径自动移动
     * @param checked true表示启用，false表示不启用
     */
    void setDefaultPathCheck(bool checked);

    /**
     * @brief 获取默认移动路径
     * @return 默认移动路径，如果未设置则返回空字符串
     */
    QString getDefaultPath() const;

    /**
     * @brief 设置默认移动路径
     * @param path 默认移动路径
     */
    void setDefaultPath(const QString& path);

    // ==================== 文件排序设置 ====================

    /**
     * @brief 获取文件排序方式
     * @return 排序方式索引（0-7）
     *         0=创建时间降序, 1=创建时间升序
     *         2=文件名降序, 3=文件名升序
     *         4=文件大小降序, 5=文件大小升序
     *         6=修改时间降序, 7=修改时间升序
     */
    int getFileOrderCombo() const;

    /**
     * @brief 设置文件排序方式
     * @param index 排序方式索引（0-7）
     */
    void setFileOrderCombo(int index);

    // ==================== 快捷键设置 ====================

    /**
     * @brief 获取功能对应的快捷键
     * @param actionId 功能ID（如 "OpenImage", "PreviousImage" 等）
     * @return 快捷键字符串，如果未设置则返回空字符串
     */
    QString getShortcut(const QString& actionId) const;

    /**
     * @brief 设置功能对应的快捷键
     * @param actionId 功能ID
     * @param shortcut 快捷键字符串（如 "Ctrl+O"）
     */
    void setShortcut(const QString& actionId, const QString& shortcut);

    /**
     * @brief 重置单个快捷键为默认值
     * @param actionId 功能ID
     */
    void resetShortcut(const QString& actionId);

    /**
     * @brief 重置所有快捷键为默认值
     */
    void resetAllShortcuts();

    /**
     * @brief 立即同步设置到磁盘
     */
    void sync();

private:
    /**
     * @brief 私有构造函数（单例模式）
     */
    AppSettings();

    /**
     * @brief 析构函数
     */
    ~AppSettings();

    /**
     * @brief 获取功能ID对应的默认快捷键
     * @param actionId 功能ID
     * @return 默认快捷键字符串
     */
    QString getActionIdDefaultShortcut(const QString& actionId) const;

    QSettings* m_settings;  ///< QSettings对象指针
};

#endif // APPSETTINGS_H
