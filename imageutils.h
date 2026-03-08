#ifndef IMAGEUTILS_H
#define IMAGEUTILS_H

#include <QString>
#include <QImage>
#include <QPixmap>
#include <QRect>

/**
 * @brief 图像处理工具类
 *
 * 提供图像加载、裁剪、保存等功能
 */
class ImageUtils
{
public:
    /**
     * @brief 支持的图像格式列表
     */
    static QStringList supportedFormats();

    /**
     * @brief 从文件加载图像
     * @param filePath 图像文件路径
     * @return 加载的QImage对象，如果失败则返回空QImage
     */
    static QImage loadImage(const QString& filePath);

    /**
     * @brief 裁剪图像
     * @param image 原始图像
     * @param cropRect 裁剪区域（相对于原图坐标）
     * @return 裁剪后的图像
     */
    static QImage cropImage(const QImage& image, const QRect& cropRect);

    /**
     * @brief 保存图像到文件
     * @param image 要保存的图像
     * @param filePath 目标文件路径
     * @return true表示保存成功，false表示失败
     */
    static bool saveImage(const QImage& image, const QString& filePath);

    /**
     * @brief 缩放图像（保持宽高比）
     * @param image 原始图像
     * @param width 目标宽度（如果为0则按高度比例计算）
     * @param height 目标高度（如果为0则按宽度比例计算）
     * @param mode 缩放模式
     * @return 缩放后的图像
     */
    static QImage scaleImage(const QImage& image, int width, int height,
                            Qt::AspectRatioMode mode = Qt::KeepAspectRatio);

    /**
     * @brief 将QImage转换为QPixmap
     * @param image 源图像
     * @return 转换后的QPixmap
     */
    static QPixmap imageToPixmap(const QImage& image);

    /**
     * @brief 获取图像文件的格式
     * @param filePath 图像文件路径
     * @return 图像格式（如"png", "jpg"等），如果无法确定则返回空字符串
     */
    static QString getImageFormat(const QString& filePath);
};

#endif // IMAGEUTILS_H
