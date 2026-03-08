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
{
    setMouseTracking(true);
    setMinimumSize(200, 200);
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(240, 240, 240));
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
        m_scaleFactor = qMin(
            static_cast<double>(targetSize.width() - 20) / imageSize.width(),
            static_cast<double>(targetSize.height() - 20) / imageSize.height()
        );
        m_scaleFactor = qMin(m_scaleFactor, 1.0); // 不放大

        QSize scaledSize = imageSize * m_scaleFactor;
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
        drawImageAndCropRect();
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
        // 重新计算图片显示区域
        QSize targetSize = size();
        QSize imageSize = m_sourceImage.size();
        m_scaleFactor = qMin(
            static_cast<double>(targetSize.width() - 20) / imageSize.width(),
            static_cast<double>(targetSize.height() - 20) / imageSize.height()
        );
        m_scaleFactor = qMin(m_scaleFactor, 1.0); // 不放大

        QSize scaledSize = imageSize * m_scaleFactor;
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

void CropWidget::drawImageAndCropRect()
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // 绘制图片
    QImage scaledImage = m_sourceImage.scaled(
        m_imageDisplayRect.size(),
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
    );
    painter.drawImage(m_imageDisplayRect, scaledImage);

    // 绘制裁剪框和控制点
    drawCropRectAndHandles();
}

void CropWidget::drawCropRectAndHandles()
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    if (!m_cropRect.isValid()) {
        return;
    }

    // 绘制半透明遮罩（裁剪框外部）
    QRegion maskRegion = rect();
    maskRegion -= m_cropRect;
    painter.setClipRegion(maskRegion);
    painter.fillRect(rect(), QColor(0, 0, 0, 100));
    painter.setClipRegion(QRegion());

    // 绘制裁剪框边框
    QPen cropPen(QColor(255, 0, 0), 2);
    painter.setPen(cropPen);
    painter.drawRect(m_cropRect);

    // 绘制三分线（辅助线）
    QPen guidePen(QColor(255, 255, 255, 150), 1, Qt::DashLine);
    painter.setPen(guidePen);

    // 垂直线
    int x1 = m_cropRect.left() + m_cropRect.width() / 3;
    int x2 = m_cropRect.left() + 2 * m_cropRect.width() / 3;
    painter.drawLine(x1, m_cropRect.top(), x1, m_cropRect.bottom());
    painter.drawLine(x2, m_cropRect.top(), x2, m_cropRect.bottom());

    // 水平线
    int y1 = m_cropRect.top() + m_cropRect.height() / 3;
    int y2 = m_cropRect.top() + 2 * m_cropRect.height() / 3;
    painter.drawLine(m_cropRect.left(), y1, m_cropRect.right(), y1);
    painter.drawLine(m_cropRect.left(), y2, m_cropRect.right(), y2);

    // 绘制控制点（更大、更明显）
    for (int i = 0; i <= static_cast<int>(HandleType::Right); i++) {
        HandleType handle = static_cast<HandleType>(i);
        if (handle != HandleType::None) {
            QRect handleRect = getHandleRect(handle);

            // 绘制阴影（让控制点更立体）
            QRect shadowRect = handleRect.adjusted(2, 2, 2, 2);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(0, 0, 0, 100));
            painter.drawRect(shadowRect);

            // 绘制控制点背景（白色）
            painter.setBrush(Qt::white);
            painter.drawRect(handleRect);

            // 绘制控制点边框（红色，加粗）
            painter.setPen(QPen(QColor(255, 0, 0), 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRect(handleRect);
        }
    }

    // 实时显示尺寸（原图尺寸）
    QRect sourceRect = mapToSourceRect(m_cropRect);
    QString sizeText = tr("%1 x %2").arg(sourceRect.width()).arg(sourceRect.height());

    // 绘制尺寸背景框
    QFontMetrics fontMetrics(painter.font());
    QSize textSize = fontMetrics.size(0, sizeText);
    QRect textRect = QRect(m_cropRect.x(), m_cropRect.y() - 25,
                          textSize.width() + 10, textSize.height() + 6);

    painter.setPen(QPen(Qt::NoPen));
    painter.setBrush(QColor(0, 0, 0, 180));
    painter.drawRect(textRect);

    // 绘制尺寸文字
    painter.setPen(QPen(QColor(255, 255, 255), 2));
    painter.drawText(textRect, Qt::AlignCenter, sizeText);
}

QRect CropWidget::getHandleRect(HandleType handle) const
{
    QRect rect;
    int halfSize = HANDLE_SIZE / 2;

    switch (handle) {
        case HandleType::TopLeft:
            rect = QRect(m_cropRect.left() - halfSize, m_cropRect.top() - halfSize,
                        HANDLE_SIZE, HANDLE_SIZE);
            break;
        case HandleType::TopRight:
            rect = QRect(m_cropRect.right() - halfSize, m_cropRect.top() - halfSize,
                        HANDLE_SIZE, HANDLE_SIZE);
            break;
        case HandleType::BottomLeft:
            rect = QRect(m_cropRect.left() - halfSize, m_cropRect.bottom() - halfSize,
                        HANDLE_SIZE, HANDLE_SIZE);
            break;
        case HandleType::BottomRight:
            rect = QRect(m_cropRect.right() - halfSize, m_cropRect.bottom() - halfSize,
                        HANDLE_SIZE, HANDLE_SIZE);
            break;
        case HandleType::Top:
            rect = QRect(m_cropRect.center().x() - halfSize, m_cropRect.top() - halfSize,
                        HANDLE_SIZE, HANDLE_SIZE);
            break;
        case HandleType::Bottom:
            rect = QRect(m_cropRect.center().x() - halfSize, m_cropRect.bottom() - halfSize,
                        HANDLE_SIZE, HANDLE_SIZE);
            break;
        case HandleType::Left:
            rect = QRect(m_cropRect.left() - halfSize, m_cropRect.center().y() - halfSize,
                        HANDLE_SIZE, HANDLE_SIZE);
            break;
        case HandleType::Right:
            rect = QRect(m_cropRect.right() - halfSize, m_cropRect.center().y() - halfSize,
                        HANDLE_SIZE, HANDLE_SIZE);
            break;
        default:
            break;
    }

    return rect;
}

CropWidget::HandleType CropWidget::hitTest(const QPoint& pos) const
{
    // 检查控制点（使用更大的检测区域，更容易点击）
    int halfHitSize = HANDLE_HIT_SIZE / 2;

    for (int i = static_cast<int>(HandleType::TopLeft);
         i <= static_cast<int>(HandleType::Right); i++) {
        HandleType handle = static_cast<HandleType>(i);

        // 计算控制点中心位置
        QPoint center;
        switch (handle) {
            case HandleType::TopLeft:
                center = m_cropRect.topLeft();
                break;
            case HandleType::TopRight:
                center = m_cropRect.topRight();
                break;
            case HandleType::BottomLeft:
                center = m_cropRect.bottomLeft();
                break;
            case HandleType::BottomRight:
                center = m_cropRect.bottomRight();
                break;
            case HandleType::Top:
                center = QPoint(m_cropRect.center().x(), m_cropRect.top());
                break;
            case HandleType::Bottom:
                center = QPoint(m_cropRect.center().x(), m_cropRect.bottom());
                break;
            case HandleType::Left:
                center = QPoint(m_cropRect.left(), m_cropRect.center().y());
                break;
            case HandleType::Right:
                center = QPoint(m_cropRect.right(), m_cropRect.center().y());
                break;
            default:
                continue;
        }

        // 使用更大的区域进行检测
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
}

void CropWidget::mouseMoveEvent(QMouseEvent *event)
{
    QPoint pos = event->pos();

    if (!m_isDragging) {
        // 非拖拽状态：仅更新光标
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
        updateCursor();
        update();
    }
}
