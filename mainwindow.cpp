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
#include <QApplication>
#include <QClipboard>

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
    , m_historyPosition(-1)
    , m_isNavigatingHistory(false)
{
    ui->setupUi(this);
    initializeUI();
    connectSignals();
    setupShortcuts();
}

MainWindow::~MainWindow()
{
    if (m_cropWidget) {
        delete m_cropWidget;
        m_cropWidget = nullptr;
    }
    delete ui;
}

void MainWindow::setupShortcuts()
{
    // 注册所有可以绑定快捷键的 action
    m_actions["OpenImage"] = ui->actionOpenImage;
    m_actions["OpenFolder"] = ui->actionOpenFolder;
    m_actions["PreviousImage"] = ui->actionPrevious;
    m_actions["NextImage"] = ui->actionNext;
    m_actions["Crop"] = ui->actionCrop;
    m_actions["CopyToClipboard"] = ui->actionCopyToClipboard;
    m_actions["Settings"] = ui->actionSettings;
    m_actions["SystemOpen"] = ui->actionSystemOpen;
    m_actions["Exit"] = ui->actionExit;

    // 从设置加载并应用快捷键
    for (auto it = m_actions.begin(); it != m_actions.end(); ++it) {
        QString shortcutStr = m_settings->getShortcut(it.key());
        if (!shortcutStr.isEmpty() && it.value() != nullptr) {
            QKeySequence shortcut(shortcutStr);
            it.value()->setShortcut(shortcut);
        }
    }
}

void MainWindow::applyShortcut(const QString& actionId, const QKeySequence& shortcut)
{
    if (m_actions.contains(actionId) && m_actions[actionId] != nullptr) {
        m_actions[actionId]->setShortcut(shortcut);
    }
}

void MainWindow::initializeUI()
{
    // 设置窗口初始大小
    resize(1200, 800);

    // 设置焦点策略，确保主窗口能接收键盘事件
    setFocusPolicy(Qt::StrongFocus);
    setFocus();

    // 防止子控件抢占焦点
    ui->imageLabel->setFocusPolicy(Qt::NoFocus);
    ui->sliderZoom->setFocusPolicy(Qt::NoFocus);
    ui->lblResolution->setFocusPolicy(Qt::NoFocus);
    ui->lblFileSize->setFocusPolicy(Qt::NoFocus);
    ui->lblZoom->setFocusPolicy(Qt::NoFocus);
    ui->lblZoomValue->setFocusPolicy(Qt::NoFocus);

    // 防止按钮抢占焦点
    ui->btnPrevious->setFocusPolicy(Qt::NoFocus);
    ui->btnNext->setFocusPolicy(Qt::NoFocus);
    ui->btnCrop->setFocusPolicy(Qt::NoFocus);
    ui->btnCopyToClipboard->setFocusPolicy(Qt::NoFocus);
    ui->btnSettings->setFocusPolicy(Qt::NoFocus);
    ui->btnOpenImage->setFocusPolicy(Qt::NoFocus);
    ui->btnOpenFolder->setFocusPolicy(Qt::NoFocus);
    ui->btnSystemOpen->setFocusPolicy(Qt::NoFocus);

    // 初始化缩放滑块
    ui->sliderZoom->setValue(100);
    updateZoomDisplay(DEFAULT_SCALE);

    // 更新状态栏
    ui->statusbar->showMessage(tr("就绪"));
}

void MainWindow::connectSignals()
{
    // 信号和槽的连接已在 .ui 文件中通过命名约定自动连接

    // 为应用程序安装事件过滤器，监控所有键盘事件
    qApp->installEventFilter(this);
}

// ==================== 键盘事件处理 ====================

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (!event) return;

    // 裁剪模式快捷键
    if (m_isCropMode) {
        if (event->key() == Qt::Key_Escape) {
            cancelCrop();
            return;
        } else if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
            confirmCrop();
            return;
        }
    }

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

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);

        // 构建正确的快捷键序列
        int keyInt = keyEvent->key();
        if (keyEvent->modifiers() & Qt::ControlModifier) {
            keyInt |= Qt::CTRL;
        }
        if (keyEvent->modifiers() & Qt::ShiftModifier) {
            keyInt |= Qt::SHIFT;
        }
        if (keyEvent->modifiers() & Qt::AltModifier) {
            keyInt |= Qt::ALT;
        }

        QKeySequence keySeq(keyInt);

        // 检查是否匹配任何已设置的action快捷键
        for (auto it = m_actions.begin(); it != m_actions.end(); ++it) {
            if (it.value() != nullptr) {
                QKeySequence actionShortcut = it.value()->shortcut();
                if (!actionShortcut.isEmpty()) {
                    // 如果完全匹配，触发action并阻止事件继续传递
                    if (actionShortcut.matches(keySeq) == QKeySequence::ExactMatch) {
                        it.value()->trigger();
                        return true; // 阻止事件继续传递
                    }
                }
            }
        }
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    // 窗口显示时确保获得焦点
    QTimer::singleShot(0, this, [this]() {
        activateWindow();
        setFocus();
    });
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

void MainWindow::on_actionPrevious_triggered()
{
    previousImage();
}

void MainWindow::on_actionNext_triggered()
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

void MainWindow::on_btnCopyToClipboard_clicked()
{
    on_actionCopyToClipboard_triggered();
}

void MainWindow::on_actionCopyToClipboard_triggered()
{
    if (m_currentImage.isNull()) {
        QMessageBox::information(this, tr("提示"), tr("请先打开一张图片"));
        return;
    }

    QClipboard* clipboard = QApplication::clipboard();
    if (clipboard) {
        clipboard->setImage(m_currentImage);
        ui->statusbar->showMessage(tr("图片已复制到剪切板"), 2000);
    } else {
        QMessageBox::warning(this, tr("错误"), tr("无法访问系统剪切板"));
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

    // 重新应用快捷键
    setupShortcuts();

    // 确保主窗口重新获得焦点
    activateWindow();
    setFocus();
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

void MainWindow::on_actionSystemOpen_triggered()
{
    on_btnSystemOpen_clicked();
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

    // 重置历史记录
    m_navigationHistory.clear();
    m_historyPosition = -1;
    m_isNavigatingHistory = false;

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

    // 重置历史记录
    m_navigationHistory.clear();
    m_historyPosition = -1;
    m_isNavigatingHistory = false;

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

    // 设置焦点到主窗口，确保快捷键可用
    activateWindow();
    setFocus();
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

    // 如果有历史记录，回退到历史记录中的上一张
    if (canGoBack()) {
        goBackInHistory();
        return;
    }

    // 否则，在列表中循环到上一张（不移动文件）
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

    // 如果有前进历史，清除它
    while (m_historyPosition < m_navigationHistory.size() - 1) {
        m_navigationHistory.removeLast();
    }

    // 记录当前图片路径到历史（在移动文件之前）
    if (m_currentImageIndex >= 0 && m_currentImageIndex < m_imagePaths.size()) {
        QString currentPath = m_imagePaths.at(m_currentImageIndex);
        // 只记录当前文件夹中的图片（不记录已在默认路径的图片）
        QFileInfo fileInfo(currentPath);
        if (fileInfo.absolutePath() == m_currentFolderPath) {
            if (m_navigationHistory.isEmpty() || m_navigationHistory.last() != currentPath) {
                m_navigationHistory.append(currentPath);
                m_historyPosition++;
            }
        }
    }

    // 处理默认路径自动移动（与原C#项目逻辑一致）
    if (m_settings->getDefaultPathCheck()) {
        QString defaultPath = m_settings->getDefaultPath();
        if (!defaultPath.isEmpty()) {
            if (m_currentImageIndex >= 0 && m_currentImageIndex < m_imagePaths.size()) {
                QString sourcePath = m_imagePaths.at(m_currentImageIndex);
                QFileInfo sourceInfo(sourcePath);

                // 只有当文件在当前文件夹时才移动（避免重复移动）
                if (sourceInfo.absolutePath() == m_currentFolderPath) {
                    QString fileName = sourceInfo.fileName();
                    QString targetPath = QDir(defaultPath).absoluteFilePath(fileName);

                    // 只有当目标文件不存在时才移动
                    if (!QFileInfo::exists(targetPath)) {
                        if (QFile::rename(sourcePath, targetPath)) {
                            // 更新列表中的路径（不移除）
                            m_imagePaths[m_currentImageIndex] = targetPath;
                            ui->statusbar->showMessage(tr("已移动到：") + targetPath, 2000);
                        }
                    }
                }
            }
        }
    }

    // 移动到列表中的下一张
    if (m_currentImageIndex < m_imagePaths.size() - 1) {
        m_currentImageIndex++;
    } else {
        // 循环到第一张
        m_currentImageIndex = 0;
    }

    loadImage();
}

void MainWindow::goBackInHistory()
{
    if (!canGoBack()) {
        return;
    }

    // 移动到历史记录中的上一个位置
    m_historyPosition--;
    QString targetPath = m_navigationHistory.at(m_historyPosition);

    // 在当前列表中查找目标图片
    int targetIndex = m_imagePaths.indexOf(targetPath);

    if (targetIndex >= 0) {
        // 找到了，直接加载
        m_currentImageIndex = targetIndex;
        loadImage();
    } else {
        // 没找到，可能已经被移动或删除，从历史中移除
        m_navigationHistory.removeAt(m_historyPosition);
        // 递归尝试再上一个
        if (canGoBack()) {
            goBackInHistory();
        }
    }
}

void MainWindow::goForwardInHistory()
{
    if (!canGoForward()) {
        return;
    }

    // 移动到历史记录中的下一个位置
    m_historyPosition++;
    QString targetPath = m_navigationHistory.at(m_historyPosition);

    // 在当前列表中查找目标图片
    int targetIndex = m_imagePaths.indexOf(targetPath);

    if (targetIndex >= 0) {
        // 找到了，直接加载
        m_currentImageIndex = targetIndex;
        loadImage();
    } else {
        // 没找到，从历史中移除
        m_navigationHistory.removeAt(m_historyPosition);
        m_historyPosition--;
        // 递归尝试再下一个
        if (canGoForward()) {
            goForwardInHistory();
        }
    }
}

bool MainWindow::canGoBack() const
{
    return m_historyPosition > 0 && !m_navigationHistory.isEmpty();
}

bool MainWindow::canGoForward() const
{
    return m_historyPosition >= 0 && m_historyPosition < m_navigationHistory.size() - 1;
}

void MainWindow::updateWindowTitle()
{
    if (m_currentImageIndex >= 0 && m_currentImageIndex < m_imagePaths.size()) {
        QString filePath = m_imagePaths.at(m_currentImageIndex);
        QFileInfo fileInfo(filePath);
        setWindowTitle(QString("(%1/%2) %3 - 图像分类工具")
                      .arg(m_currentImageIndex + 1)
                      .arg(m_imagePaths.size())
                      .arg(fileInfo.absoluteFilePath()));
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

    int oldIndex = m_currentImageIndex;

    // 自动切换到下一张
    if (m_settings->getAutoNextCheck()) {
        // 先切换到下一张（nextImage会处理默认路径移动）
        nextImage();

        // 此时m_currentImageIndex已经指向下一张，oldIndex指向上一张
        // 移动oldIndex的文件到分类路径
        QString sourcePath = m_imagePaths.at(oldIndex);
        QFileInfo sourceInfo(sourcePath);
        QString finalTargetPath = QDir(targetPath).absoluteFilePath(sourceInfo.fileName());

        // 只有当目标文件不存在时才移动
        if (!QFileInfo::exists(finalTargetPath)) {
            if (QFile::rename(sourcePath, finalTargetPath)) {
                // 更新列表中的路径
                m_imagePaths[oldIndex] = finalTargetPath;
                ui->statusbar->showMessage(tr("已移动到：") + finalTargetPath, 2000);
            }
        }
    } else {
        // 不自动切换，只移动当前文件
        QString sourcePath = m_imagePaths.at(m_currentImageIndex);
        QFileInfo sourceInfo(sourcePath);
        QString finalTargetPath = QDir(targetPath).absoluteFilePath(sourceInfo.fileName());

        // 只有当目标文件不存在时才移动
        if (!QFileInfo::exists(finalTargetPath)) {
            if (QFile::rename(sourcePath, finalTargetPath)) {
                // 更新列表中的路径
                m_imagePaths[m_currentImageIndex] = finalTargetPath;
                ui->statusbar->showMessage(tr("已移动到：") + finalTargetPath, 2000);

                // 刷新显示
                loadImage();
            }
        }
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

        // 设置sizePolicy，让它像imageLabel一样扩展
        m_cropWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        connect(m_cropWidget, &CropWidget::cropRectChanged,
                this, [this](const QRect& rect) {
                    ui->statusbar->showMessage(
                        tr("裁剪区域: ") + FileUtils::formatResolution(rect.width(), rect.height()),
                        2000
                    );
                });
    }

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

    // 添加确认/取消按钮（在设置图片之前添加，以确保获取正确的最终尺寸）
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

    // 强制布局更新，确保 cropWidget 获得正确的最终尺寸（按钮已添加）
    qApp->processEvents();

    // 获取 cropWidget 的最终完整大小（按钮添加后的实际空间）
    QSize displaySize = m_cropWidget->size();

    // 传递完整大小给 cropWidget
    m_cropWidget->setImage(m_currentImage, displaySize);

    ui->statusbar->showMessage(
        tr("裁剪模式：拖动白色控制点调整 | 拖动边框移动 | ESC取消 | Enter确认")
    );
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
