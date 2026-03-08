#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QImage>
#include <QStringList>
#include <QHash>
#include "appsettings.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class QAction;

class CropWidget; // 前向声明

/**
 * @brief 主窗口类
 *
 * 实现图像分类应用的主界面和核心功能
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    /**
     * @brief 键盘事件处理
     * @param event 键盘事件
     */
    void keyPressEvent(QKeyEvent *event) override;

    /**
     * @brief 事件过滤器，用于调试
     * @param obj 目标对象
     * @param event 事件
     * @return 是否处理了事件
     */
    bool eventFilter(QObject *obj, QEvent *event) override;

    /**
     * @brief 窗口大小改变事件处理
     * @param event 大小改变事件
     */
    void resizeEvent(QResizeEvent *event) override;

    /**
     * @brief 窗口显示事件处理
     * @param event 显示事件
     */
    void showEvent(QShowEvent *event) override;

private slots:
    // 文件操作槽函数
    void on_btnOpenImage_clicked();
    void on_btnOpenFolder_clicked();
    void on_actionOpenImage_triggered();
    void on_actionOpenFolder_triggered();
    void on_actionExit_triggered();

    // 导航槽函数
    void on_btnPrevious_clicked();
    void on_btnNext_clicked();
    void on_actionPrevious_triggered();
    void on_actionNext_triggered();

    // 功能槽函数
    void on_btnCrop_clicked(bool checked);
    void on_actionCrop_triggered(bool checked);
    void on_btnCopyToClipboard_clicked();
    void on_actionCopyToClipboard_triggered();
    void on_btnSettings_clicked();
    void on_actionSettings_triggered();
    void on_btnSystemOpen_clicked();
    void on_actionSystemOpen_triggered();
    void on_actionAbout_triggered();

    // 缩放槽函数
    void on_sliderZoom_valueChanged(int value);

private:
    /**
     * @brief 初始化UI
     */
    void initializeUI();

    /**
     * @brief 连接信号和槽
     */
    void connectSignals();

    /**
     * @brief 打开单张图片
     * @param filePath 图片文件路径
     */
    void openImage(const QString& filePath);

    /**
     * @brief 打开文件夹并加载图片
     * @param folderPath 文件夹路径
     */
    void openFolder(const QString& folderPath);

    /**
     * @brief 加载并显示当前图片
     */
    void loadImage();

    /**
     * @brief 显示上一张图片（历史记录回退）
     */
    void previousImage();

    /**
     * @brief 显示下一张图片（列表中的下一张）
     */
    void nextImage();

    /**
     * @brief 回退到历史记录中的上一个位置
     */
    void goBackInHistory();

    /**
     * @brief 前进到历史记录中的下一个位置
     */
    void goForwardInHistory();

    /**
     * @brief 检查是否可以回退
     * @return 如果可以回退返回true
     */
    bool canGoBack() const;

    /**
     * @brief 检查是否可以前进
     * @return 如果可以前进返回true
     */
    bool canGoForward() const;

    /**
     * @brief 更新窗口标题
     */
    void updateWindowTitle();

    /**
     * @brief 更新图片信息显示
     */
    void updateImageInfo();

    /**
     * @brief 更新缩放显示
     * @param scale 缩放比例
     */
    void updateZoomDisplay(double scale);

    /**
     * @brief 快捷键分类图片
     * @param keyIndex 数字键索引（0-9）
     */
    void classifyImage(int keyIndex);

    /**
     * @brief 缩放图片
     * @param scale 缩放比例
     */
    void scaleImage(double scale);

    /**
     * @brief 进入裁剪模式
     */
    void startCropMode();

    /**
     * @brief 确认裁剪
     */
    void confirmCrop();

    /**
     * @brief 取消裁剪
     */
    void cancelCrop();

    /**
     * @brief 退出裁剪模式
     */
    void exitCropMode();

    /**
     * @brief 设置快捷键
     */
    void setupShortcuts();

    /**
     * @brief 应用快捷键
     * @param actionId 功能ID
     * @param shortcut 快捷键
     */
    void applyShortcut(const QString& actionId, const QKeySequence& shortcut);

    /**
     * @brief 计算让图片适应窗口的基准缩放比例
     * @return 基准缩放比例（最大为 1.0，不放大图片）
     */
    double calculateBaseScaleFactor() const;

private:
    Ui::MainWindow *ui;

    // 成员变量
    QStringList m_imagePaths;          ///< 图片路径列表
    int m_currentImageIndex;           ///< 当前图片索引
    QString m_currentFolderPath;       ///< 当前文件夹路径
    QImage m_currentImage;             ///< 当前加载的图像
    double m_scaleFactor;              ///< 缩放因子
    double m_baseScaleFactor;          ///< 自适应基准缩放比例（让图片适应窗口）

    AppSettings* m_settings;           ///< 设置管理器

    // 快捷键管理
    QHash<QString, QAction*> m_actions;  ///< 功能ID到QAction的映射

    // 导航历史
    QList<QString> m_navigationHistory;    ///< 导航历史记录（存储图片路径）
    int m_historyPosition;                  ///< 当前在历史记录中的位置
    bool m_isNavigatingHistory;             ///< 是否正在历史导航中（避免重复记录）

    // 裁剪相关
    CropWidget* m_cropWidget;           ///< 裁剪控件
    bool m_isCropMode;                  ///< 是否处于裁剪模式
    QImage m_originalImage;             ///< 裁剪前的原始图片

    // 常量
    static constexpr double MIN_SCALE = 0.1;   ///< 最小缩放比例
    static constexpr double MAX_SCALE = 3.0;   ///< 最大缩放比例
    static constexpr double DEFAULT_SCALE = 1.0; ///< 默认缩放比例
};

#endif // MAINWINDOW_H
