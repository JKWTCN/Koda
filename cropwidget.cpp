#include "cropwidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QCursor>
#include <QtMath>
#include <QResizeEvent>

CropWidget::CropWidget(QWidget *parent)
    : QWidget(parent)
    , m_scaleFactor(1.0)
    , m_isDragging(false)
    , m_isResizing(false)
    , m_activeHandle(HandleType::None)
    , m_cropState(CropState::NoCrop)
    , m_handleVisualState(HandleVisualState::Normal)
    , m_hoverHandle(HandleType::None)
    , m_mousePos(0, 0)
{
    setMouseTracking(true);
    setMinimumSize(200, 200);
    setAutoFillBackground(true);
    // Dark mode background
    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(10, 10, 10));  // Dark background for image area
    setPalette(pal);
}

CropWidget::~CropWidget()
{
}

void CropWidget::setImage(const QImage& image, const QSize& displaySize)
{
    m_sourceImage = image;

    if (!image.isNull()) {
        // 计算图片显示区域（居中显示）
        QSize targetSize = displaySize.isEmpty() ? size() : displaySize;
        QSize imageSize = image.size();

        // 计算可用大小（减去边距，与 displayImage 函数完全一致）
        QSize availableSize = targetSize;
        if (availableSize.width() > 20 && availableSize.height() > 20) {
            availableSize -= QSize(20, 20);
        }

        // 使用与 pixmap.scaled() 一致的缩放逻辑
        QSize scaledSize = imageSize;
        if (imageSize.width() > availableSize.width() || imageSize.height() > availableSize.height()) {
            // 图片太大，需要缩放
            scaledSize = imageSize.scaled(availableSize, Qt::KeepAspectRatio);
        }
        // 如果图片不超过可用空间，保持原尺寸（不放大）

        // 计算缩放因子（用于后续坐标转换）
        // 使用高度计算，避免宽度舍入误差
        m_scaleFactor = static_cast<double>(scaledSize.height()) / imageSize.height();

        // 计算居中显示的矩形（基于完整的 targetSize，不是 availableSize）
        m_imageDisplayRect = QRect(
            (targetSize.width() - scaledSize.width()) / 2,
            (targetSize.height() - scaledSize.height()) / 2,
            scaledSize.width(),
            scaledSize.height()
        );

        // 初始化裁剪区域（完全覆盖图片）
        m_cropRect = m_imageDisplayRect;
        m_cropState = CropState::Editing;
    } else {
        m_imageDisplayRect = QRect();
        m_cropRect = QRect();
        m_cropState = CropState::NoCrop;
    }

    update();
}

QRect CropWidget::getCropRect() const
{
    return mapToSourceRect(m_cropRect);
}

void CropWidget::resetCropRect()
{
    if (!m_sourceImage.isNull()) {
        // 重置为完全覆盖图片
        m_cropRect = m_imageDisplayRect;
        m_cropState = CropState::Editing;
        update();
        emit cropRectChanged(getCropRect());
    }
}

void CropWidget::clearImage()
{
    m_sourceImage = QImage();
    m_cropRect = QRect();
    m_imageDisplayRect = QRect();
    m_cropState = CropState::NoCrop;
    m_tempCreationRect = QRect();
    update();
}

void CropWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // 绘制背景
    painter.fillRect(rect(), palette().window());

    if (!m_sourceImage.isNull()) {
        // 绘制图片
        painter.drawImage(m_imageDisplayRect, m_sourceImage);

        // 绘制裁剪框和控制点（如果有效）
        if (m_cropRect.isValid()) {
            drawCropRectAndHandles(painter);
        }
    } else {
        // 显示提示文本
        painter.setPen(QPen(QColor(150, 150, 150), 2));
        painter.drawText(rect(), Qt::AlignCenter, tr("没有图片"));
    }
}

void CropWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);

    // 如果有图片，重新计算显示区域
    if (!m_sourceImage.isNull()) {
        // 重新计算图片显示区域（与 setImage 保持一致）
        QSize targetSize = size();
        QSize imageSize = m_sourceImage.size();

        // 计算可用大小（减去边距）
        QSize availableSize = targetSize;
        if (availableSize.width() > 20 && availableSize.height() > 20) {
            availableSize -= QSize(20, 20);
        }

        // 使用与 pixmap.scaled() 一致的缩放逻辑
        QSize scaledSize = imageSize;
        if (imageSize.width() > availableSize.width() || imageSize.height() > availableSize.height()) {
            scaledSize = imageSize.scaled(availableSize, Qt::KeepAspectRatio);
        }

        // 计算缩放因子（用于后续坐标转换）
        // 使用高度计算，避免宽度舍入误差
        m_scaleFactor = static_cast<double>(scaledSize.height()) / imageSize.height();

        m_imageDisplayRect = QRect(
            (targetSize.width() - scaledSize.width()) / 2,
            (targetSize.height() - scaledSize.height()) / 2,
            scaledSize.width(),
            scaledSize.height()
        );

        // 重新映射裁剪框
        if (m_cropRect.isValid()) {
            // 将旧的裁剪框（基于旧的显示坐标）转换为原图坐标
            QRect oldSourceRect = mapToSourceRect(m_cropRect);
            // 再转换回新的显示坐标
            m_cropRect = mapToDisplayRect(oldSourceRect);
            // 确保裁剪框在新的图片范围内
            if (m_cropState == CropState::Editing) {
                m_cropRect = constrainRect(m_cropRect);
            }
        }

        update();
    }
}

void CropWidget::drawCropRectAndHandles(QPainter& painter)
{
    if (!m_cropRect.isValid()) {
        return;
    }

    // 绘制半透明遮罩（裁剪框外部）
    painter.save();  // 保存状态
    QRegion maskRegion = rect();
    maskRegion -= m_cropRect;
    painter.setClipRegion(maskRegion);
    painter.fillRect(rect(), QColor(0, 0, 0, 100));
    painter.restore();  // 恢复状态，完全清除clip状态

    // 简单的白色边框（2像素）
    painter.setPen(QPen(QColor(255, 255, 255), 2));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(m_cropRect);

    // 绘制8个明显的控制点
    int handleSize = HANDLE_SIZE;  // 20像素
    int halfSize = handleSize / 2;

    // 绘制四个角的控制点
    // 左上角
    painter.fillRect(QRect(m_cropRect.left() - halfSize, m_cropRect.top() - halfSize, handleSize, handleSize), QColor(255, 255, 255));
    painter.setPen(QPen(QColor(0, 0, 0), 3));
    painter.drawRect(QRect(m_cropRect.left() - halfSize, m_cropRect.top() - halfSize, handleSize, handleSize));

    // 右上角
    painter.fillRect(QRect(m_cropRect.right() - halfSize, m_cropRect.top() - halfSize, handleSize, handleSize), QColor(255, 255, 255));
    painter.setPen(QPen(QColor(0, 0, 0), 3));
    painter.drawRect(QRect(m_cropRect.right() - halfSize, m_cropRect.top() - halfSize, handleSize, handleSize));

    // 左下角
    painter.fillRect(QRect(m_cropRect.left() - halfSize, m_cropRect.bottom() - halfSize, handleSize, handleSize), QColor(255, 255, 255));
    painter.setPen(QPen(QColor(0, 0, 0), 3));
    painter.drawRect(QRect(m_cropRect.left() - halfSize, m_cropRect.bottom() - halfSize, handleSize, handleSize));

    // 右下角
    painter.fillRect(QRect(m_cropRect.right() - halfSize, m_cropRect.bottom() - halfSize, handleSize, handleSize), QColor(255, 255, 255));
    painter.setPen(QPen(QColor(0, 0, 0), 3));
    painter.drawRect(QRect(m_cropRect.right() - halfSize, m_cropRect.bottom() - halfSize, handleSize, handleSize));

    // 绘制四边中点的控制点
    // 顶部中点
    painter.fillRect(QRect(m_cropRect.center().x() - halfSize, m_cropRect.top() - halfSize, handleSize, handleSize), QColor(255, 255, 255));
    painter.setPen(QPen(QColor(0, 0, 0), 3));
    painter.drawRect(QRect(m_cropRect.center().x() - halfSize, m_cropRect.top() - halfSize, handleSize, handleSize));

    // 底部中点
    painter.fillRect(QRect(m_cropRect.center().x() - halfSize, m_cropRect.bottom() - halfSize, handleSize, handleSize), QColor(255, 255, 255));
    painter.setPen(QPen(QColor(0, 0, 0), 3));
    painter.drawRect(QRect(m_cropRect.center().x() - halfSize, m_cropRect.bottom() - halfSize, handleSize, handleSize));

    // 左侧中点
    painter.fillRect(QRect(m_cropRect.left() - halfSize, m_cropRect.center().y() - halfSize, handleSize, handleSize), QColor(255, 255, 255));
    painter.setPen(QPen(QColor(0, 0, 0), 3));
    painter.drawRect(QRect(m_cropRect.left() - halfSize, m_cropRect.center().y() - halfSize, handleSize, handleSize));

    // 右侧中点
    painter.fillRect(QRect(m_cropRect.right() - halfSize, m_cropRect.center().y() - halfSize, handleSize, handleSize), QColor(255, 255, 255));
    painter.setPen(QPen(QColor(0, 0, 0), 3));
    painter.drawRect(QRect(m_cropRect.right() - halfSize, m_cropRect.center().y() - halfSize, handleSize, handleSize));

    // 显示裁剪尺寸
    QRect sourceRect = mapToSourceRect(m_cropRect);
    QString sizeText = tr("%1 x %2").arg(sourceRect.width()).arg(sourceRect.height());

    QFontMetrics fontMetrics(painter.font());
    QSize textSize = fontMetrics.size(0, sizeText);
    QRect textRect(m_cropRect.x(), m_cropRect.y() - 25,
                   textSize.width() + 10, textSize.height() + 6);

    painter.setPen(QPen(Qt::NoPen));
    painter.setBrush(QColor(0, 0, 0, 180));
    painter.drawRect(textRect);

    painter.setPen(QColor(255, 255, 255));
    painter.drawText(textRect, Qt::AlignCenter, sizeText);
}

QRect CropWidget::getHandleRect(HandleType handle) const
{
    QRect rect;
    // 根据当前状态获取控制点大小
    int handleSize = getHandleSize(m_handleVisualState);
    int halfSize = handleSize / 2;

    switch (handle) {
        case HandleType::TopLeft:
            rect = QRect(m_cropRect.left() - halfSize, m_cropRect.top() - halfSize,
                        handleSize, handleSize);
            break;
        case HandleType::TopRight:
            rect = QRect(m_cropRect.right() - halfSize, m_cropRect.top() - halfSize,
                        handleSize, handleSize);
            break;
        case HandleType::BottomLeft:
            rect = QRect(m_cropRect.left() - halfSize, m_cropRect.bottom() - halfSize,
                        handleSize, handleSize);
            break;
        case HandleType::BottomRight:
            rect = QRect(m_cropRect.right() - halfSize, m_cropRect.bottom() - halfSize,
                        handleSize, handleSize);
            break;
        case HandleType::Top:
            rect = QRect(m_cropRect.center().x() - halfSize, m_cropRect.top() - halfSize,
                        handleSize, handleSize);
            break;
        case HandleType::Bottom:
            rect = QRect(m_cropRect.center().x() - halfSize, m_cropRect.bottom() - halfSize,
                        handleSize, handleSize);
            break;
        case HandleType::Left:
            rect = QRect(m_cropRect.left() - halfSize, m_cropRect.center().y() - halfSize,
                        handleSize, handleSize);
            break;
        case HandleType::Right:
            rect = QRect(m_cropRect.right() - halfSize, m_cropRect.center().y() - halfSize,
                        handleSize, handleSize);
            break;
        default:
            break;
    }

    return rect;
}

CropWidget::HandleType CropWidget::hitTest(const QPoint& pos) const
{
    if (!m_cropRect.isValid()) {
        return HandleType::None;
    }

    // 检查8个控制点（使用更大的检测区域，更容易点击）
    int halfHitSize = HANDLE_HIT_SIZE / 2;

    // 控制点中心位置和类型映射
    QList<QPair<QPoint, HandleType>> handleCenters;
    handleCenters.append(qMakePair(m_cropRect.topLeft(), HandleType::TopLeft));
    handleCenters.append(qMakePair(m_cropRect.topRight(), HandleType::TopRight));
    handleCenters.append(qMakePair(m_cropRect.bottomLeft(), HandleType::BottomLeft));
    handleCenters.append(qMakePair(m_cropRect.bottomRight(), HandleType::BottomRight));
    handleCenters.append(qMakePair(QPoint(m_cropRect.center().x(), m_cropRect.top()), HandleType::Top));
    handleCenters.append(qMakePair(QPoint(m_cropRect.center().x(), m_cropRect.bottom()), HandleType::Bottom));
    handleCenters.append(qMakePair(QPoint(m_cropRect.left(), m_cropRect.center().y()), HandleType::Left));
    handleCenters.append(qMakePair(QPoint(m_cropRect.right(), m_cropRect.center().y()), HandleType::Right));

    // 检查每个控制点
    for (const auto& handlePair : handleCenters) {
        QPoint center = handlePair.first;
        HandleType handle = handlePair.second;

        QRect hitRect(center.x() - halfHitSize, center.y() - halfHitSize,
                     HANDLE_HIT_SIZE, HANDLE_HIT_SIZE);
        if (hitRect.contains(pos)) {
            return handle;
        }
    }

    // 检查是否在裁剪框内部
    if (m_cropRect.contains(pos)) {
        return HandleType::None;
    }

    return HandleType::None;
}

void CropWidget::updateCursor()
{
    switch (m_activeHandle) {
        case HandleType::TopLeft:
        case HandleType::BottomRight:
            setCursor(Qt::SizeFDiagCursor);
            break;
        case HandleType::TopRight:
        case HandleType::BottomLeft:
            setCursor(Qt::SizeBDiagCursor);
            break;
        case HandleType::Top:
        case HandleType::Bottom:
            setCursor(Qt::SizeVerCursor);
            break;
        case HandleType::Left:
        case HandleType::Right:
            setCursor(Qt::SizeHorCursor);
            break;
        default:
            if (m_cropRect.contains(mapFromGlobal(cursor().pos()))) {
                setCursor(Qt::SizeAllCursor);
            } else {
                setCursor(Qt::ArrowCursor);
            }
            break;
    }
}

QColor CropWidget::getHandleColor(HandleVisualState state) const
{
    switch (state) {
        case HandleVisualState::Normal: return QColor(255, 255, 255);  // 白色
        case HandleVisualState::Hover: return QColor(100, 180, 255);   // 浅蓝色
        case HandleVisualState::Active: return QColor(100, 200, 100);  // 绿色
        default: return QColor(255, 255, 255);
    }
}

int CropWidget::getHandleSize(HandleVisualState state) const
{
    switch (state) {
        case HandleVisualState::Hover: return HANDLE_HOVER_SIZE;
        default: return HANDLE_SIZE;
    }
}

QRect CropWidget::mapToSourceRect(const QRect& displayRect) const
{
    if (m_sourceImage.isNull() || m_scaleFactor <= 0) {
        return QRect();
    }

    double scaleX = m_sourceImage.width() / static_cast<double>(m_imageDisplayRect.width());
    double scaleY = m_sourceImage.height() / static_cast<double>(m_imageDisplayRect.height());

    int x = static_cast<int>((displayRect.x() - m_imageDisplayRect.x()) * scaleX);
    int y = static_cast<int>((displayRect.y() - m_imageDisplayRect.y()) * scaleY);
    int width = static_cast<int>(displayRect.width() * scaleX);
    int height = static_cast<int>(displayRect.height() * scaleY);

    return QRect(x, y, width, height).intersected(m_sourceImage.rect());
}

QRect CropWidget::mapToDisplayRect(const QRect& sourceRect) const
{
    if (m_sourceImage.isNull() || m_scaleFactor <= 0) {
        return QRect();
    }

    double scaleX = m_imageDisplayRect.width() / static_cast<double>(m_sourceImage.width());
    double scaleY = m_imageDisplayRect.height() / static_cast<double>(m_sourceImage.height());

    int x = static_cast<int>(sourceRect.x() * scaleX) + m_imageDisplayRect.x();
    int y = static_cast<int>(sourceRect.y() * scaleY) + m_imageDisplayRect.y();
    int width = static_cast<int>(sourceRect.width() * scaleX);
    int height = static_cast<int>(sourceRect.height() * scaleY);

    return QRect(x, y, width, height);
}

QRect CropWidget::constrainRect(const QRect& rect) const
{
    QRect constrained = rect;

    // 限制最小尺寸
    if (constrained.width() < MIN_CROP_SIZE) {
        constrained.setWidth(MIN_CROP_SIZE);
    }
    if (constrained.height() < MIN_CROP_SIZE) {
        constrained.setHeight(MIN_CROP_SIZE);
    }

    // 限制在图片范围内
    if (constrained.left() < m_imageDisplayRect.left()) {
        constrained.setLeft(m_imageDisplayRect.left());
    }
    if (constrained.top() < m_imageDisplayRect.top()) {
        constrained.setTop(m_imageDisplayRect.top());
    }
    if (constrained.right() > m_imageDisplayRect.right()) {
        constrained.setRight(m_imageDisplayRect.right());
    }
    if (constrained.bottom() > m_imageDisplayRect.bottom()) {
        constrained.setBottom(m_imageDisplayRect.bottom());
    }

    return constrained;
}

QRect CropWidget::constrainRectToImage(const QRect& rect) const
{
    QRect constrained = rect;

    // 仅限制边界，不限制最小尺寸（创建时允许临时小于MIN_CROP_SIZE）
    constrained.setLeft(qMax(constrained.left(), m_imageDisplayRect.left()));
    constrained.setTop(qMax(constrained.top(), m_imageDisplayRect.top()));
    constrained.setRight(qMin(constrained.right(), m_imageDisplayRect.right()));
    constrained.setBottom(qMin(constrained.bottom(), m_imageDisplayRect.bottom()));

    return constrained;
}

void CropWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || m_sourceImage.isNull()) {
        return;
    }

    QPoint pos = event->pos();

    // 检查是否点击在裁剪框的控制点上
    HandleType handle = hitTest(pos);

    if (handle != HandleType::None) {
        // 点击了控制点 -> 进入调整大小模式
        m_activeHandle = handle;
        m_isResizing = true;
        m_isDragging = true;
        m_handleVisualState = HandleVisualState::Active;  // 设置为激活状态
        m_dragStartPos = pos;
        m_dragStartRect = m_cropRect;
    }
    else if (m_cropRect.isValid() && m_cropRect.contains(pos)) {
        // 点击在裁剪框内部 -> 移动整个框
        m_activeHandle = HandleType::None;
        m_isResizing = false;
        m_isDragging = true;
        m_dragStartPos = pos;
        m_dragStartRect = m_cropRect;
    }

    updateCursor();
    update();
}

void CropWidget::mouseMoveEvent(QMouseEvent *event)
{
    QPoint pos = event->pos();

    if (!m_isDragging) {
        // 非拖拽状态：更新悬停状态
        HandleType newHoverHandle = hitTest(pos);
        if (newHoverHandle != m_hoverHandle) {
            m_hoverHandle = newHoverHandle;
            m_handleVisualState = (m_hoverHandle != HandleType::None)
                ? HandleVisualState::Hover
                : HandleVisualState::Normal;
            update();  // 触发重绘以显示悬停效果
        }
        m_mousePos = pos;
        updateCursor();
        return;
    }

    // 拖拽状态处理
    QPoint delta = pos - m_dragStartPos;
    QRect newRect = m_dragStartRect;

    if (m_isResizing) {
        // 调整大小
        switch (m_activeHandle) {
            case HandleType::TopLeft:
                newRect.setTopLeft(m_dragStartRect.topLeft() + delta);
                break;
            case HandleType::TopRight:
                newRect.setTopRight(m_dragStartRect.topRight() + delta);
                break;
            case HandleType::BottomLeft:
                newRect.setBottomLeft(m_dragStartRect.bottomLeft() + delta);
                break;
            case HandleType::BottomRight:
                newRect.setBottomRight(m_dragStartRect.bottomRight() + delta);
                break;
            case HandleType::Top:
                newRect.setTop(m_dragStartRect.top() + delta.y());
                break;
            case HandleType::Bottom:
                newRect.setBottom(m_dragStartRect.bottom() + delta.y());
                break;
            case HandleType::Left:
                newRect.setLeft(m_dragStartRect.left() + delta.x());
                break;
            case HandleType::Right:
                newRect.setRight(m_dragStartRect.right() + delta.x());
                break;
            default:
                break;
        }
    } else {
        // 移动整个框
        newRect.translate(delta);
    }

    m_cropRect = constrainRect(newRect.normalized());
    emit cropRectChanged(getCropRect());
    update();
}

void CropWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_isDragging) {
        // 重置拖拽状态
        m_isDragging = false;
        m_isResizing = false;
        m_activeHandle = HandleType::None;
        m_handleVisualState = HandleVisualState::Normal;  // 恢复为默认状态
        updateCursor();
        update();
    }
}
