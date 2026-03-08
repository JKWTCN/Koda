#ifndef FILEUTILS_H
#define FILEUTILS_H

#include <QString>
#include <QStringList>
#include <QFileInfo>

/**
 * @brief 文件排序方式枚举
 */
enum class FileOrderMode {
    CreationTimeDesc = 0,    ///< 创建时间降序
    CreationTimeAsc = 1,     ///< 创建时间升序
    NameDesc = 2,            ///< 文件名降序
    NameAsc = 3,             ///< 文件名升序
    SizeDesc = 4,            ///< 文件大小降序
    SizeAsc = 5,             ///< 文件大小升序
    ModifiedTimeDesc = 6,    ///< 修改时间降序
    ModifiedTimeAsc = 7      ///< 修改时间升序
};

/**
 * @brief 文件操作工具类
 *
 * 提供文件列表获取、排序、移动等功能
 */
class FileUtils
{
public:
    /**
     * @brief 获取文件夹中的所有图像文件
     * @param folderPath 文件夹路径
     * @param orderMode 排序方式
     * @return 图像文件路径列表
     */
    static QStringList getImagesInFolder(const QString& folderPath,
                                        FileOrderMode orderMode = FileOrderMode::CreationTimeDesc);

    /**
     * @brief 移动文件到目标文件夹
     * @param sourcePath 源文件路径
     * @param targetFolder 目标文件夹路径
     * @return true表示移动成功，false表示失败
     */
    static bool moveFile(const QString& sourcePath, const QString& targetFolder);

    /**
     * @brief 检查文件是否为支持的图像格式
     * @param filePath 文件路径
     * @return true表示是支持的图像格式，false表示不是
     */
    static bool isImageFile(const QString& filePath);

    /**
     * @brief 格式化文件大小显示
     * @param size 文件大小（字节）
     * @return 格式化后的字符串（如"1.5 MB"）
     */
    static QString formatFileSize(qint64 size);

    /**
     * @brief 格式化分辨率显示
     * @param width 图像宽度
     * @param height 图像高度
     * @return 格式化后的字符串（如"1920x1080"）
     */
    static QString formatResolution(int width, int height);

private:
    /**
     * @brief 根据排序模式排序文件列表
     * @param files 文件信息列表
     * @param orderMode 排序方式
     * @return 排序后的文件路径列表
     */
    static QStringList sortFiles(const QList<QFileInfo>& files, FileOrderMode orderMode);
};

#endif // FILEUTILS_H
