#include <QApplication>
#include "LoginWindow.h"
#include "WeatherWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    WeatherWindow::applyGlobalTheme();

    LoginWindow login;
    login.show();

    return app.exec();
}