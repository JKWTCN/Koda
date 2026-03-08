#include "mainwindow.h"

#include <QApplication>
#include <QFile>
#include <QDebug>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Load modern stylesheet
    QFile styleFile(":/resources/styles/modern.qss");
    if (styleFile.open(QFile::ReadOnly)) {
        QString styleSheet = QLatin1String(styleFile.readAll());
        a.setStyleSheet(styleSheet);
        qDebug() << "Modern stylesheet loaded successfully";
        qDebug() << "Style size:" << styleSheet.length() << "bytes";
    } else {
        qWarning() << "Failed to load stylesheet:" << styleFile.errorString();
    }

    MainWindow w;
    w.show();
    return a.exec();
}
