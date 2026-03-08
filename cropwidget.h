#ifndef CROPWIDGET_H
#define CROPWIDGET_H

#include <QWidget>
#include <QImage>
#include <QRect>
#include <QPoint>

/**
 * @brief 图片裁剪控件
 *
 * 实现交互式图片裁剪功能，支持8个控制点（四角+四边中点）
 */
class CropWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CropWidget(QWidget *parent = nullptr);
    ~CropWidget();

    /**
     * @brief 设置要裁剪的图片
     * @param image 图片
     * @param displaySize 可选的显示尺寸，如果不提供则使用当前控件大小
     */
    void setImage(const QImage& image, const QSize& displaySize = QSize());

    /**
     * @brief 获取裁剪区域（相对于原图坐标）
     * @return 裁剪矩形
     */
    QRect getCropRect() const;

    /**
     * @brief 重置裁剪区域到完全覆盖图片
     */
    void resetCropRect();

    /**
     * @brief 清空图片
     */
    void clearImage();

signals:
    /**
     * @brief 裁剪区域改变信号
     */
    void cropRectChanged(const QRect& rect);

protected:
    /**
     * @brief 绘制事件
     */
    void paintEvent(QPaintEvent *event) override;

    /**
     * @brief 大小改变事件
     */
    void resizeEvent(QResizeEvent *event) override;

    /**
     * @brief 鼠标按下事件
     */
    void mousePressEvent(QMouseEvent *event) override;

    /**
     * @brief 鼠标移动事件
     */
    void mouseMoveEvent(QMouseEvent *event) override;

    /**
     * @brief 鼠标释放事件
     */
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    /**
     * @brief 控制点类型枚举
     */
    enum class HandleType {
        None,           ///< 无控制点
        TopLeft,        ///< 左上角
        TopRight,       ///< 右上角
        BottomLeft,     ///< 左下角
        BottomRight,    ///< 右下角
        Top,            ///< 顶部边
        Bottom,         ///< 底部边
        Left,           ///< 左侧边
        Right           ///< 右侧边
    };

    /**
     * @brief 裁剪状态枚举
     */
    enum class CropState {
        NoCrop,      ///< 无裁剪框
        Creating,    ///< 正在创建裁剪框
        Editing      ///< 编辑裁剪框
    };

    /**
     * @brief 控制点视觉状态枚举
     */
    enum class HandleVisualState {
        Normal,     ///< 默认状态：白色背景
        Hover,      ///< 悬停状态：浅蓝色背景(QColor(100, 180, 255))
        Active      ///< 激活状态：绿色背景(QColor(100, 200, 100))
    };

    /**
     * @brief 绘制裁剪框和控制点
     * @param painter 绘制器引用
     */
    void drawCropRectAndHandles(QPainter& painter);

    /**
     * @brief 获取控制点矩形
     * @param handle 控制点类型
     * @return 控制点的矩形区域
     */
    QRect getHandleRect(HandleType handle) const;

    /**
     * @brief 检测鼠标位置是否在控制点上
     * @param pos 鼠标位置
     * @return 控制点类型
     */
    HandleType hitTest(const QPoint& pos) const;

    /**
     * @brief 更新鼠标光标样式
     */
    void updateCursor();

    /**
     * @brief 获取控制点颜色
     * @param state 视觉状态
     * @return 对应状态的颜色
     */
    QColor getHandleColor(HandleVisualState state) const;

    /**
     * @brief 获取控制点大小
     * @param state 视觉状态
     * @return 对应状态的大小
     */
    int getHandleSize(HandleVisualState state) const;

    /**
     * @brief 将显示坐标映射到原图坐标
     * @param displayRect 显示坐标矩形
     * @return 原图坐标矩形
     */
    QRect mapToSourceRect(const QRect& displayRect) const;

    /**
     * @brief 将原图坐标映射到显示坐标
     * @param sourceRect 原图坐标矩形
     * @return 显示坐标矩形
     */
    QRect mapToDisplayRect(const QRect& sourceRect) const;

    /**
     * @brief 限制矩形在图片范围内
     * @param rect 要限制的矩形
     * @return 限制后的矩形
     */
    QRect constrainRect(const QRect& rect) const;

    /**
     * @brief 约束矩形在图片范围内（不考虑最小尺寸）
     * @param rect 要限制的矩形
     * @return 限制后的矩形
     */
    QRect constrainRectToImage(const QRect& rect) const;

private:
    QImage m_sourceImage;           ///< 原始图片
    QRect m_cropRect;               ///< 裁剪区域（显示坐标）
    QRect m_imageDisplayRect;       ///< 图片显示区域
    double m_scaleFactor;           ///< 缩放因子

    // 交互状态
    bool m_isDragging;              ///< 是否正在拖动
    bool m_isResizing;              ///< 是否正在调整大小
    HandleType m_activeHandle;      ///< 当前活动的控制点
    QPoint m_dragStartPos;          ///< 拖动起始位置
    QRect m_dragStartRect;          ///< 拖动起始时的裁剪矩形

    // 裁剪状态
    CropState m_cropState;          ///< 当前裁剪状态
    QPoint m_creationStartPos;      ///< 创建框的起始位置
    QRect m_tempCreationRect;       ///< 创建过程中的临时矩形

    // 视觉反馈
    HandleVisualState m_handleVisualState;  ///< 控制点视觉状态
    HandleType m_hoverHandle;               ///< 当前悬停的控制点
    QPoint m_mousePos;                      ///< 当前鼠标位置

    // 常量
    static constexpr int HANDLE_SIZE = 20;        ///< 控制点大小（增大到20像素）
    static constexpr int HANDLE_HIT_SIZE = 26;    ///< 控制点点击检测区域（增大到26像素）
    static constexpr int HANDLE_HOVER_SIZE = 24;  ///< 悬停时控制点大小（24x24）
    static constexpr int MIN_CROP_SIZE = 50;      ///< 最小裁剪尺寸
};

#endif // CROPWIDGET_H
