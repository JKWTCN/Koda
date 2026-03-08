#include "fileutils.h"
#include <QDir>
#include <QFile>
#include <QDateTime>
#include <QDebug>
#include <algorithm>

QStringList FileUtils::getImagesInFolder(const QString& folderPath, FileOrderMode orderMode)
{
    QStringList imageFiles;

    QDir dir(folderPath);
    if (!dir.exists()) {
        qWarning() << "Folder does not exist:" << folderPath;
        return imageFiles;
    }

    // 获取所有文件，不过滤（因为QDir::Files可能不包含所有类型）
    dir.setFilter(QDir::Files | QDir::NoDotAndDotDot);
    QFileInfoList fileList = dir.entryInfoList();

    // 筛选出图像文件
    QList<QFileInfo> imageFileList;
    for (const QFileInfo& fileInfo : fileList) {
        if (isImageFile(fileInfo.absoluteFilePath())) {
            imageFileList.append(fileInfo);
        }
    }

    // 排序文件列表
    imageFiles = sortFiles(imageFileList, orderMode);

    return imageFiles;
}

bool FileUtils::moveFile(const QString& sourcePath, const QString& targetFolder)
{
    QFileInfo fileInfo(sourcePath);

    // 检查源文件是否存在
    if (!fileInfo.exists()) {
        qWarning() << "Source file does not exist:" << sourcePath;
        return false;
    }

    QDir targetDir(targetFolder);

    // 检查目标文件夹是否存在，不存在则创建
    if (!targetDir.exists()) {
        if (!targetDir.mkpath(targetFolder)) {
            qWarning() << "Failed to create target folder:" << targetFolder;
            return false;
        }
    }

    // 构建目标文件路径
    QString targetPath = targetDir.filePath(fileInfo.fileName());

    // 如果目标文件已存在，则覆盖
    if (QFile::exists(targetPath)) {
        QFile::remove(targetPath);
    }

    // 移动文件
    if (QFile::rename(sourcePath, targetPath)) {
        qDebug() << "File moved successfully:" << sourcePath << "->" << targetPath;
        return true;
    } else {
        qWarning() << "Failed to move file:" << sourcePath << "->" << targetPath;
        return false;
    }
}

bool FileUtils::isImageFile(const QString& filePath)
{
    QFileInfo fileInfo(filePath);
    QString suffix = fileInfo.suffix().toLower();

    // 支持的图像格式
    QStringList supportedFormats;
    supportedFormats << "jpg" << "jpeg" << "png" << "bmp" << "jfif";

    return supportedFormats.contains(suffix);
}

QString FileUtils::formatFileSize(qint64 size)
{
    const qint64 KB = 1024;
    const qint64 MB = KB * 1024;
    const qint64 GB = MB * 1024;

    if (size >= GB) {
        return QString::number(size / (double)GB, 'f', 2) + " GB";
    } else if (size >= MB) {
        return QString::number(size / (double)MB, 'f', 2) + " MB";
    } else if (size >= KB) {
        return QString::number(size / (double)KB, 'f', 2) + " KB";
    } else {
        return QString::number(size) + " B";
    }
}

QString FileUtils::formatResolution(int width, int height)
{
    return QString("%1x%2").arg(width).arg(height);
}

QStringList FileUtils::sortFiles(const QList<QFileInfo>& files, FileOrderMode orderMode)
{
    QList<QFileInfo> fileList = files;

    // 根据不同的排序模式进行排序
    switch (orderMode) {
        case FileOrderMode::CreationTimeDesc:
            std::sort(fileList.begin(), fileList.end(),
                     [](const QFileInfo& a, const QFileInfo& b) {
                         // 使用 lastModified 作为创建时间（birthTime在某些系统上不可用）
                         return a.lastModified().secsTo(b.lastModified()) < 0;
                     });
            break;

        case FileOrderMode::CreationTimeAsc:
            std::sort(fileList.begin(), fileList.end(),
                     [](const QFileInfo& a, const QFileInfo& b) {
                         return a.lastModified().secsTo(b.lastModified()) > 0;
                     });
            break;

        case FileOrderMode::NameDesc:
            std::sort(fileList.begin(), fileList.end(),
                     [](const QFileInfo& a, const QFileInfo& b) {
                         return a.fileName().compare(b.fileName(), Qt::CaseInsensitive) > 0;
                     });
            break;

        case FileOrderMode::NameAsc:
            std::sort(fileList.begin(), fileList.end(),
                     [](const QFileInfo& a, const QFileInfo& b) {
                         return a.fileName().compare(b.fileName(), Qt::CaseInsensitive) < 0;
                     });
            break;

        case FileOrderMode::SizeDesc:
            std::sort(fileList.begin(), fileList.end(),
                     [](const QFileInfo& a, const QFileInfo& b) {
                         return a.size() > b.size();
                     });
            break;

        case FileOrderMode::SizeAsc:
            std::sort(fileList.begin(), fileList.end(),
                     [](const QFileInfo& a, const QFileInfo& b) {
                         return a.size() < b.size();
                     });
            break;

        case FileOrderMode::ModifiedTimeDesc:
            std::sort(fileList.begin(), fileList.end(),
                     [](const QFileInfo& a, const QFileInfo& b) {
                         return a.lastModified().secsTo(b.lastModified()) < 0;
                     });
            break;

        case FileOrderMode::ModifiedTimeAsc:
            std::sort(fileList.begin(), fileList.end(),
                     [](const QFileInfo& a, const QFileInfo& b) {
                         return a.lastModified().secsTo(b.lastModified()) > 0;
                     });
            break;
    }

    // 转换为字符串列表
    QStringList result;
    for (const QFileInfo& fileInfo : fileList) {
        result.append(fileInfo.absoluteFilePath());
    }

    return result;
}
