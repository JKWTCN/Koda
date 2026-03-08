#include "imageutils.h"
#include <QFileInfo>
#include <QDebug>

QStringList ImageUtils::supportedFormats()
{
    // 返回支持的图像格式列表
    return QStringList() << "jpg" << "jpeg" << "png" << "bmp" << "jfif";
}

QImage ImageUtils::loadImage(const QString& filePath)
{
    QImage image(filePath);
    if (image.isNull()) {
        qWarning() << "Failed to load image:" << filePath;
    }
    return image;
}

QImage ImageUtils::cropImage(const QImage& image, const QRect& cropRect)
{
    // 确保裁剪区域在图像范围内
    QRect validRect = cropRect.intersected(image.rect());

    if (validRect.isEmpty()) {
        qWarning() << "Invalid crop rectangle";
        return QImage();
    }

    return image.copy(validRect);
}

bool ImageUtils::saveImage(const QImage& image, const QString& filePath)
{
    if (image.isNull()) {
        qWarning() << "Cannot save null image";
        return false;
    }

    // 根据文件扩展名确定格式
    QString format = getImageFormat(filePath);
    if (format.isEmpty()) {
        format = "png"; // 默认使用PNG格式
    }

    return image.save(filePath, format.toUtf8().constData());
}

QImage ImageUtils::scaleImage(const QImage& image, int width, int height,
                             Qt::AspectRatioMode mode)
{
    if (image.isNull()) {
        return QImage();
    }

    // 如果宽高都为0，返回原图
    if (width <= 0 && height <= 0) {
        return image;
    }

    // 计算缩放后的尺寸
    QSize newSize;
    if (width > 0 && height > 0) {
        newSize = QSize(width, height);
    } else if (width > 0) {
        double ratio = static_cast<double>(width) / image.width();
        newSize = QSize(width, static_cast<int>(image.height() * ratio));
    } else {
        double ratio = static_cast<double>(height) / image.height();
        newSize = QSize(static_cast<int>(image.width() * ratio), height);
    }

    // 确保新尺寸有效（至少1x1像素）
    if (newSize.width() <= 0 || newSize.height() <= 0) {
        qWarning() << "Invalid scaled size:" << newSize;
        return image; // 返回原图
    }

    QImage scaled = image.scaled(newSize, mode, Qt::SmoothTransformation);

    // 检查缩放结果
    if (scaled.isNull()) {
        qWarning() << "Image scaling failed, returning original";
        return image;
    }

    return scaled;
}

QPixmap ImageUtils::imageToPixmap(const QImage& image)
{
    return QPixmap::fromImage(image);
}

QString ImageUtils::getImageFormat(const QString& filePath)
{
    QFileInfo fileInfo(filePath);
    QString suffix = fileInfo.suffix().toLower();

    // 检查是否为支持的格式
    if (supportedFormats().contains(suffix)) {
        return suffix;
    }

    return QString();
}
