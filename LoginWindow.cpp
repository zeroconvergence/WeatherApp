#include "LoginWindow.h"
#include "WeatherWindow.h"
#include <QVBoxLayout>
#include <QFormLayout>

// Конструктор вікна авторизації LoginWindow
LoginWindow::LoginWindow(QWidget *parent) : QWidget(parent), mainWindow(nullptr) {
    setWindowTitle("Вхід у систему");
    resize(350, 200);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(15);

    QLabel *welcomeLabel = new QLabel("Вітаємо у WeatherApp!", this);
    welcomeLabel->setObjectName("titleLabel");
    QFont titleFont = welcomeLabel->font();
    titleFont.setPointSize(16);
    titleFont.setBold(true);
    welcomeLabel->setFont(titleFont);
    welcomeLabel->setAlignment(Qt::AlignCenter);

    QFormLayout *formLayout = new QFormLayout();
    usernameField = new QLineEdit(this);
    usernameField->setPlaceholderText("Введіть ваше ім'я...");
    formLayout->addRow("Користувач:", usernameField);

    loginButton = new QPushButton("Увійти", this);
    loginButton->setCursor(Qt::PointingHandCursor);

    errorLabel = new QLabel("", this);
    errorLabel->setStyleSheet("color: #e74c3c; font-weight: bold;");
    errorLabel->setAlignment(Qt::AlignCenter);

    mainLayout->addWidget(welcomeLabel);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(errorLabel);
    mainLayout->addWidget(loginButton);

    connect(loginButton, &QPushButton::clicked, this, &LoginWindow::onLoginPressed);
}

// Слот обробки натискання кнопки входу та валідації імені користувача
void LoginWindow::onLoginPressed() {
    QString username = usernameField->text().trimmed();

    if (username.isEmpty()) {
        errorLabel->setText("Ім'я не може бути порожнім!");
    } else {
        mainWindow = new WeatherWindow(this, username);
        mainWindow->show();

        usernameField->clear();
        errorLabel->clear();
        this->hide();
    }
}