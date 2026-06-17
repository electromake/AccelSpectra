#include <QApplication>

#include "services/AppController.hpp"
#include "ui/MainWindow.hpp"

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    AppController controller;

    MainWindow window(controller);
    
    window.show();
    return app.exec();
}
