#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "settingdialog.h"
#include "cropwidget.h"
#include "imageutils.h"
#include "fileutils.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QKeyEvent>
#include <QDesktopServices>
#include <QUrl>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QResizeEvent>
#include <QTimer>

// 定义静态常量成员
constexpr double MainWindow::MIN_SCALE;
constexpr double MainWindow::MAX_SCALE;
constexpr double MainWindow::DEFAULT_SCALE;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_currentImageIndex(-1)
    , m_scaleFactor(DEFAULT_SCALE)
    , m_settings(&AppSettings::instance())
    , m_cropWidget(nullptr)
    , m_isCropMode(false)
    , m_imageLabelBackup(nullptr)
{
    ui->setupUi(this);
    initializeUI();
    connectSignals();
}

MainWindow::~MainWindow()
{
    if (m_cropWidget) {
        delete m_cropWidget;
        m_cropWidget = nullptr;
    }
    delete ui;
}

void MainWindow::initializeUI()
{
    // 设置窗口初始大小
    resize(1200, 800);

    // 初始化缩放滑块
    ui->sliderZoom->setValue(100);
    updateZoomDisplay(DEFAULT_SCALE);

    // 更新状态栏
    ui->statusbar->showMessage(tr("就绪"));
}

void MainWindow::connectSignals()
{
    // 信号和槽的连接已在 .ui 文件中通过命名约定自动连接
}

// ==================== 键盘事件处理 ====================

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (!event) return;

    switch (event->key()) {
        case Qt::Key_Left:
            previousImage();
            break;

        case Qt::Key_Right:
            nextImage();
            break;

        case Qt::Key_0:
        case Qt::Key_1:
        case Qt::Key_2:
        case Qt::Key_3:
        case Qt::Key_4:
        case Qt::Key_5:
        case Qt::Key_6:
        case Qt::Key_7:
        case Qt::Key_8:
        case Qt::Key_9:
            // 数字键分类
            classifyImage(event->key() - Qt::Key_0);
            break;

        default:
            QMainWindow::keyPressEvent(event);
            break;
    }
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);

    // 如果有图片加载，重新调整显示
    if (!m_currentImage.isNull()) {
        // 使用单次定时器延迟处理，避免频繁调整
        QTimer::singleShot(0, this, [this]() {
            int zoomValue = ui->sliderZoom->value();
            double scale = zoomValue / 100.0;
            scaleImage(scale);
        });
    }
}

// ==================== 文件操作槽函数 ====================

void MainWindow::on_btnOpenImage_clicked()
{
    on_actionOpenImage_triggered();
}

void MainWindow::on_actionOpenImage_triggered()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("打开图片"),
        m_currentFolderPath,
        tr("图片文件 (*.png *.jpg *.jpeg *.bmp *.jfif);;所有文件 (*.*)")
    );

    if (!filePath.isEmpty()) {
        openImage(filePath);
    }
}

void MainWindow::on_btnOpenFolder_clicked()
{
    on_actionOpenFolder_triggered();
}

void MainWindow::on_actionOpenFolder_triggered()
{
    QString folderPath = QFileDialog::getExistingDirectory(
        this,
        tr("选择文件夹"),
        m_currentFolderPath
    );

    if (!folderPath.isEmpty()) {
        openFolder(folderPath);
    }
}

void MainWindow::on_actionExit_triggered()
{
    close();
}

// ==================== 导航槽函数 ====================

void MainWindow::on_btnPrevious_clicked()
{
    previousImage();
}

void MainWindow::on_btnNext_clicked()
{
    nextImage();
}

// ==================== 功能槽函数 ====================

void MainWindow::on_btnCrop_clicked(bool checked)
{
    on_actionCrop_triggered(checked);
}

void MainWindow::on_actionCrop_triggered(bool checked)
{
    if (checked) {
        if (m_currentImage.isNull()) {
            QMessageBox::information(this, tr("提示"), tr("请先打开一张图片"));
            ui->btnCrop->setChecked(false);
            ui->actionCrop->setChecked(false);
            return;
        }
        startCropMode();
    } else {
        exitCropMode();
    }
}

void MainWindow::on_btnSettings_clicked()
{
    on_actionSettings_triggered();
}

void MainWindow::on_actionSettings_triggered()
{
    SettingDialog dialog(this);

    if (m_settings->getControlMainSettingWindowsCheck()) {
        // 非模态窗口
        dialog.setModal(false);
        dialog.show();
    } else {
        // 模态窗口
        dialog.exec();
    }
}

void MainWindow::on_btnSystemOpen_clicked()
{
    if (m_currentImageIndex >= 0 && m_currentImageIndex < m_imagePaths.size()) {
        QString currentPath = m_imagePaths.at(m_currentImageIndex);
        QDesktopServices::openUrl(QUrl::fromLocalFile(currentPath));
    } else {
        QMessageBox::information(this, tr("提示"), tr("没有打开的图片"));
    }
}

void MainWindow::on_actionAbout_triggered()
{
    QMessageBox::about(
        this,
        tr("关于图像分类工具"),
        tr("<h3>图像分类工具</h3>"
           "<p>版本 1.0</p>"
           "<p>一个简单易用的图像分类和浏览工具</p>"
           "<p>支持快捷键分类、图片裁剪、多种排序方式等功能</p>")
    );
}

// ==================== 缩放槽函数 ====================

void MainWindow::on_sliderZoom_valueChanged(int value)
{
    double scale = value / 100.0;
    scaleImage(scale);
}

// ==================== 核心功能实现 ====================

void MainWindow::openImage(const QString& filePath)
{
    if (filePath.isEmpty()) {
        return;
    }

    QFileInfo fileInfo(filePath);
    if (!fileInfo.exists()) {
        QMessageBox::warning(this, tr("错误"), tr("文件不存在：") + filePath);
        return;
    }

    if (!FileUtils::isImageFile(filePath)) {
        QMessageBox::warning(this, tr("错误"), tr("不支持的文件格式"));
        return;
    }

    // 清空列表，只加载单张图片
    m_imagePaths.clear();
    m_imagePaths.append(filePath);
    m_currentImageIndex = 0;
    m_currentFolderPath = fileInfo.absolutePath();

    loadImage();
}

void MainWindow::openFolder(const QString& folderPath)
{
    if (folderPath.isEmpty()) {
        return;
    }

    QDir dir(folderPath);
    if (!dir.exists()) {
        QMessageBox::warning(this, tr("错误"), tr("文件夹不存在：") + folderPath);
        return;
    }

    m_currentFolderPath = folderPath;

    // 获取排序方式并加载图片
    FileOrderMode orderMode = static_cast<FileOrderMode>(m_settings->getFileOrderCombo());
    m_imagePaths = FileUtils::getImagesInFolder(folderPath, orderMode);

    if (m_imagePaths.isEmpty()) {
        QMessageBox::information(this, tr("提示"), tr("文件夹中没有找到支持的图片文件"));
        return;
    }

    m_currentImageIndex = 0;
    loadImage();

    ui->statusbar->showMessage(tr("已加载 ") + QString::number(m_imagePaths.size()) + tr(" 张图片"));
}

void MainWindow::loadImage()
{
    if (m_currentImageIndex < 0 || m_currentImageIndex >= m_imagePaths.size()) {
        return;
    }

    QString filePath = m_imagePaths.at(m_currentImageIndex);

    // 确保 imageLabel 可见
    if (ui->imageLabel->isHidden()) {
        ui->imageLabel->show();
    }

    // 加载图像
    m_currentImage = ImageUtils::loadImage(filePath);
    if (m_currentImage.isNull()) {
        QMessageBox::warning(this, tr("错误"), tr("无法加载图片：") + filePath);

        // 清空图片显示，但不让UI消失
        ui->imageLabel->clear();
        ui->imageLabel->setText(tr("无法加载图片"));
        ui->imageLabel->setAlignment(Qt::AlignCenter);

        // 更新信息显示
        updateImageInfo();
        updateWindowTitle();
        return;
    }

    // 根据当前缩放设置显示图像
    // 重置缩放为100%，或者使用当前缩放滑块的值
    int zoomValue = ui->sliderZoom->value();
    double scale = zoomValue / 100.0;

    if (scale == 1.0) {
        // 如果缩放为100%，显示适配窗口大小的图像
        QPixmap pixmap = ImageUtils::imageToPixmap(m_currentImage);

        // 确保pixmap有效
        if (!pixmap.isNull()) {
            // 获取 imageLabel 的可用大小（减去一些边距）
            QSize availableSize = ui->imageLabel->size();
            if (availableSize.width() > 20 && availableSize.height() > 20) {
                availableSize -= QSize(20, 20); // 减去边距
            }

            // 如果图片太大，缩放到适应可用空间
            if (m_currentImage.width() > availableSize.width() ||
                m_currentImage.height() > availableSize.height()) {
                pixmap = pixmap.scaled(
                    availableSize,
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation
                );
            }

            ui->imageLabel->setPixmap(pixmap);
            ui->imageLabel->setAlignment(Qt::AlignCenter);
        } else {
            ui->imageLabel->setText(tr("图片显示错误"));
        }
    } else {
        // 否则应用缩放
        scaleImage(scale);
    }

    // 更新信息显示
    updateImageInfo();
    updateWindowTitle();
}

void MainWindow::previousImage()
{
    if (m_imagePaths.isEmpty()) {
        return;
    }

    // 如果在裁剪模式下，先退出裁剪模式
    if (m_isCropMode) {
        exitCropMode();
    }

    // 处理默认路径自动移动
    handleDefaultPath();

    if (m_currentImageIndex > 0) {
        m_currentImageIndex--;
    } else {
        // 循环到最后一张
        m_currentImageIndex = m_imagePaths.size() - 1;
    }

    loadImage();
}

void MainWindow::nextImage()
{
    if (m_imagePaths.isEmpty()) {
        return;
    }

    // 如果在裁剪模式下，先退出裁剪模式
    if (m_isCropMode) {
        exitCropMode();
    }

    // 处理默认路径自动移动
    handleDefaultPath();

    if (m_currentImageIndex < m_imagePaths.size() - 1) {
        m_currentImageIndex++;
    } else {
        // 循环到第一张
        m_currentImageIndex = 0;
    }

    loadImage();
}

void MainWindow::updateWindowTitle()
{
    if (m_currentImageIndex >= 0 && m_currentImageIndex < m_imagePaths.size()) {
        QString filePath = m_imagePaths.at(m_currentImageIndex);
        QFileInfo fileInfo(filePath);
        setWindowTitle(QString("(%1/%2) %3 - 图像分类工具")
                      .arg(m_currentImageIndex + 1)
                      .arg(m_imagePaths.size())
                      .arg(fileInfo.fileName()));
    } else {
        setWindowTitle(tr("图像分类工具"));
    }
}

void MainWindow::updateImageInfo()
{
    if (m_currentImage.isNull()) {
        ui->lblResolution->setText(tr("分辨率: -"));
        ui->lblFileSize->setText(tr("大小: -"));
        return;
    }

    // 显示分辨率
    QString resolution = FileUtils::formatResolution(m_currentImage.width(), m_currentImage.height());
    ui->lblResolution->setText(tr("分辨率: ") + resolution);

    // 显示文件大小
    if (m_currentImageIndex >= 0 && m_currentImageIndex < m_imagePaths.size()) {
        QString filePath = m_imagePaths.at(m_currentImageIndex);
        QFileInfo fileInfo(filePath);
        QString fileSize = FileUtils::formatFileSize(fileInfo.size());
        ui->lblFileSize->setText(tr("大小: ") + fileSize);
    }
}

void MainWindow::updateZoomDisplay(double scale)
{
    ui->lblZoomValue->setText(QString::number(static_cast<int>(scale * 100)) + "%");
}

void MainWindow::classifyImage(int keyIndex)
{
    if (m_currentImageIndex < 0 || m_currentImageIndex >= m_imagePaths.size()) {
        QMessageBox::information(this, tr("提示"), tr("请先打开图片"));
        return;
    }

    QString targetPath = m_settings->getKeyPath(keyIndex);
    if (targetPath.isEmpty()) {
        QMessageBox::information(
            this,
            tr("提示"),
            tr("数字键 %1 未设置分类路径").arg(keyIndex)
        );
        return;
    }

    QString sourcePath = m_imagePaths.at(m_currentImageIndex);

    if (FileUtils::moveFile(sourcePath, targetPath)) {
        ui->statusbar->showMessage(
            tr("已将图片移动到：") + targetPath,
            3000
        );

        // 从列表中移除当前图片
        m_imagePaths.removeAt(m_currentImageIndex);

        // 自动切换到下一张
        if (m_settings->getAutoNextCheck()) {
            if (m_currentImageIndex >= m_imagePaths.size()) {
                m_currentImageIndex = 0;
            }

            if (!m_imagePaths.isEmpty()) {
                loadImage();
            } else {
                // 没有更多图片
                m_currentImageIndex = -1;
                ui->imageLabel->clear();
                ui->imageLabel->setText(tr("没有更多图片"));
                updateWindowTitle();
                updateImageInfo();
            }
        }
    } else {
        QMessageBox::critical(
            this,
            tr("错误"),
            tr("移动文件失败")
        );
    }
}

void MainWindow::handleDefaultPath()
{
    if (!m_settings->getDefaultPathCheck()) {
        return;
    }

    QString defaultPath = m_settings->getDefaultPath();
    if (defaultPath.isEmpty()) {
        return;
    }

    // 如果没有当前图片，直接返回
    if (m_currentImageIndex < 0 || m_currentImageIndex >= m_imagePaths.size()) {
        return;
    }

    QString sourcePath = m_imagePaths.at(m_currentImageIndex);

    // 移动文件到默认路径
    if (FileUtils::moveFile(sourcePath, defaultPath)) {
        ui->statusbar->showMessage(
            tr("已将图片移动到默认路径：") + defaultPath,
            3000
        );

        // 从列表中移除当前图片
        m_imagePaths.removeAt(m_currentImageIndex);

        // 调整索引：如果移除的是最后一张图片，索引需要调整
        if (m_imagePaths.isEmpty()) {
            // 没有更多图片了
            m_currentImageIndex = -1;
        } else if (m_currentImageIndex >= m_imagePaths.size()) {
            // 如果索引超出范围，调整到最后一张
            m_currentImageIndex = m_imagePaths.size() - 1;
        }
        // 否则索引保持不变（会自动指向原来的下一张图片）
    } else {
        QMessageBox::critical(
            this,
            tr("错误"),
            tr("移动文件到默认路径失败")
        );
    }
}

void MainWindow::scaleImage(double scale)
{
    if (m_currentImage.isNull()) {
        return;
    }

    // 限制缩放范围
    scale = qBound(MIN_SCALE, scale, MAX_SCALE);
    m_scaleFactor = scale;

    // 计算目标尺寸
    int targetWidth = static_cast<int>(m_currentImage.width() * scale);
    int targetHeight = static_cast<int>(m_currentImage.height() * scale);

    // 获取 imageLabel 的可用大小（减去一些边距）
    QSize availableSize = ui->imageLabel->size();
    if (availableSize.width() > 20 && availableSize.height() > 20) {
        availableSize -= QSize(20, 20); // 减去边距

        // 如果缩放后的图片会超出可用空间，限制其大小
        if (targetWidth > availableSize.width() || targetHeight > availableSize.height()) {
            QSize scaledSize = QSize(targetWidth, targetHeight).scaled(
                availableSize,
                Qt::KeepAspectRatio
            );
            targetWidth = scaledSize.width();
            targetHeight = scaledSize.height();
        }
    }

    // 缩放图像
    QImage scaledImage = ImageUtils::scaleImage(
        m_currentImage,
        targetWidth,
        targetHeight
    );

    // 检查缩放后的图像是否有效
    if (scaledImage.isNull()) {
        // 如果缩放失败，显示原始图像
        QPixmap pixmap = ImageUtils::imageToPixmap(m_currentImage);
        if (!pixmap.isNull()) {
            ui->imageLabel->setPixmap(pixmap);
        }
        ui->statusbar->showMessage(tr("缩放失败，显示原始图像"), 2000);
        return;
    }

    // 显示缩放后的图像
    QPixmap pixmap = ImageUtils::imageToPixmap(scaledImage);
    if (!pixmap.isNull()) {
        ui->imageLabel->setPixmap(pixmap);
        ui->imageLabel->setAlignment(Qt::AlignCenter);
    }

    // 更新缩放显示
    updateZoomDisplay(scale);

    ui->statusbar->showMessage(
        tr("缩放: ") + QString::number(static_cast<int>(scale * 100)) + "%",
        2000
    );
}

// ==================== 裁剪功能实现 ====================

void MainWindow::startCropMode()
{
    if (m_currentImage.isNull()) {
        return;
    }

    m_isCropMode = true;
    m_originalImage = m_currentImage;

    // 备份当前图片显示区域
    m_imageLabelBackup = ui->imageLabel;

    // 创建裁剪控件
    if (!m_cropWidget) {
        m_cropWidget = new CropWidget(this);
        connect(m_cropWidget, &CropWidget::cropRectChanged,
                this, [this](const QRect& rect) {
                    ui->statusbar->showMessage(
                        tr("裁剪区域: ") + FileUtils::formatResolution(rect.width(), rect.height()),
                        2000
                    );
                });
    }

    m_cropWidget->setImage(m_currentImage);

    // 替换中央控件
    QWidget* centralWidget = ui->centralwidget;
    QVBoxLayout* layout = qobject_cast<QVBoxLayout*>(centralWidget->layout());
    int index = -1; // 在外层声明 index 变量

    if (layout) {
        // 找到图片标签在布局中的位置并替换
        index = layout->indexOf(ui->imageLabel);
        if (index >= 0) {
            layout->removeWidget(ui->imageLabel);
            ui->imageLabel->hide();
            layout->insertWidget(index, m_cropWidget);
            m_cropWidget->show();
        }
    }

    // 添加确认/取消按钮
    QHBoxLayout* buttonLayout = new QHBoxLayout();

    QPushButton* btnConfirm = new QPushButton(tr("确认"), this);
    QPushButton* btnCancel = new QPushButton(tr("取消"), this);

    connect(btnConfirm, &QPushButton::clicked, this, &MainWindow::confirmCrop);
    connect(btnCancel, &QPushButton::clicked, this, &MainWindow::cancelCrop);

    buttonLayout->addStretch();
    buttonLayout->addWidget(btnConfirm);
    buttonLayout->addWidget(btnCancel);
    buttonLayout->addStretch();

    if (layout && index >= 0) {
        layout->insertLayout(index + 1, buttonLayout);
    }

    ui->statusbar->showMessage(tr("裁剪模式：拖动控制点调整裁剪区域，点击确认完成裁剪"));
}

void MainWindow::confirmCrop()
{
    if (!m_cropWidget || !m_isCropMode) {
        return;
    }

    QRect cropRect = m_cropWidget->getCropRect();
    if (cropRect.isEmpty() || cropRect.width() < 10 || cropRect.height() < 10) {
        QMessageBox::information(this, tr("提示"), tr("裁剪区域太小"));
        return;
    }

    // 执行裁剪
    QImage croppedImage = ImageUtils::cropImage(m_originalImage, cropRect);
    if (!croppedImage.isNull()) {
        m_currentImage = croppedImage;

        // 更新显示
        QPixmap pixmap = ImageUtils::imageToPixmap(m_currentImage);
        ui->imageLabel->setPixmap(pixmap);
        ui->imageLabel->setAlignment(Qt::AlignCenter);

        // 保存裁剪后的图片
        QString currentPath = m_imagePaths.at(m_currentImageIndex);
        if (ImageUtils::saveImage(m_currentImage, currentPath)) {
            ui->statusbar->showMessage(tr("裁剪完成并已保存"), 3000);
        } else {
            QMessageBox::warning(this, tr("错误"), tr("保存裁剪图片失败"));
        }

        exitCropMode();
    }
}

void MainWindow::cancelCrop()
{
    exitCropMode();
}

void MainWindow::exitCropMode()
{
    if (!m_isCropMode) {
        return;
    }

    m_isCropMode = false;

    // 恢复原始图片显示区域
    QWidget* centralWidget = ui->centralwidget;
    QVBoxLayout* layout = qobject_cast<QVBoxLayout*>(centralWidget->layout());
    if (layout && m_cropWidget && m_imageLabelBackup) {
        // 移除裁剪控件
        layout->removeWidget(m_cropWidget);
        m_cropWidget->hide();

        // 移除按钮布局（倒数第二个）
        if (layout->count() > 0) {
            QLayoutItem* item = layout->takeAt(layout->count() - 2);
            if (item) {
                // 删除按钮布局中的所有控件
                while (QLayoutItem* child = item->layout()->takeAt(0)) {
                    delete child->widget();
                    delete child;
                }
                delete item;
            }
        }

        // 恢复图片标签
        int index = 1; // 图片标签在第二个位置
        layout->insertWidget(index, m_imageLabelBackup);
        m_imageLabelBackup->show();

        // 恢复当前图片
        QPixmap pixmap = ImageUtils::imageToPixmap(m_currentImage);
        ui->imageLabel->setPixmap(pixmap);
    }

    // 更新按钮状态
    ui->btnCrop->setChecked(false);
    ui->actionCrop->setChecked(false);

    ui->statusbar->showMessage(tr("已退出裁剪模式"), 2000);
}
