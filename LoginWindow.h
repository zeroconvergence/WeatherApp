#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>

class WeatherWindow;

class LoginWindow : public QWidget {
    Q_OBJECT
public:
    LoginWindow(QWidget *parent = nullptr);
private slots:
    void onLoginPressed();
private:
    QLineEdit *usernameField;
    QPushButton *loginButton;
    QLabel *errorLabel;
    WeatherWindow *mainWindow;
};
#endif // LOGINWINDOW_H