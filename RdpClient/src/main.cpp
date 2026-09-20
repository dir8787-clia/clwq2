#include <QApplication>
#include <QStyleFactory>
#include "ui/MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    // Настройка стиля для нативного вида в Linux
    app.setStyle(QStyleFactory::create("Fusion"));
    
    // Настройка шрифта
    QFont defaultFont = QApplication::font();
    defaultFont.setPointSize(10);
    QApplication::setFont(defaultFont);

    MainWindow window;
    window.show();

    return app.exec();
}
