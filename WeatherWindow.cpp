#include "WeatherWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QPainter>
#include <QMessageBox>
#include <QLinearGradient>
#include <QRandomGenerator>
#include <QPainterPath>
#include <QApplication>
#include <QGroupBox>

bool WeatherWindow::isDarkTheme = false;

// Функція малювання кастомного аналітичного графіка прогнозу погоди
void WeatherGraph::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QColor bgColor = WeatherWindow::isDarkTheme ? QColor("#2d3436") : Qt::white;
    QColor borderColor = WeatherWindow::isDarkTheme ? QColor("#4b5563") : QColor("#e0e0e0");
    QColor textColor = WeatherWindow::isDarkTheme ? QColor("#f5f6fa") : QColor("#2c3e50");
    QColor lineColor = WeatherWindow::isDarkTheme ? QColor("#00a8ff") : QColor("#4a90e2");

    painter.setBrush(bgColor);
    painter.setPen(QPen(borderColor, 1));
    painter.drawRoundedRect(0, 0, width() - 1, height() - 1, 8, 8);

    if (forecastData.isEmpty()) return;

    int points = forecastData.size();
    double xStep = static_cast<double>(width()) / (points + 1);
    double maxVal = 40.0;

    QPainterPath linePath;
    QVector<QPointF> graphPoints;

    for (int i = 0; i < points; ++i) {
        double x = (i + 1) * xStep;
        double y = height() - (forecastData[i] / maxVal * (height() - 30)) - 15;
        QPointF p(x, y);
        graphPoints.append(p);

        if (i == 0) linePath.moveTo(p);
        else linePath.lineTo(p);
    }

    QPainterPath fillPath = linePath;
    fillPath.lineTo(graphPoints.last().x(), height() - 1);
    fillPath.lineTo(graphPoints.first().x(), height() - 1);
    fillPath.closeSubpath();

    QLinearGradient gradient(0, 0, 0, height());
    if (WeatherWindow::isDarkTheme) {
        gradient.setColorAt(0, QColor(0, 168, 255, 80));
        gradient.setColorAt(1, QColor(0, 168, 255, 0));
    } else {
        gradient.setColorAt(0, QColor(74, 144, 226, 80));
        gradient.setColorAt(1, QColor(74, 144, 226, 0));
    }
    painter.fillPath(fillPath, gradient);

    painter.setPen(QPen(lineColor, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPath(linePath);

    for (const auto& currentPoint : graphPoints) {
        painter.setPen(QPen(Qt::white, 2));
        painter.setBrush(QColor("#e74c3c"));
        painter.drawEllipse(currentPoint, 5, 5);

        painter.setPen(textColor);
        QFont textFont = painter.font();
        textFont.setBold(true);
        painter.setFont(textFont);

        int idx = graphPoints.indexOf(currentPoint);
        painter.drawText(currentPoint.x() - 12, currentPoint.y() - 10, QString::number(forecastData[idx], 'f', 1) + "°");
    }
}

// Конструктор головного робочого вікна WeatherWindow
WeatherWindow::WeatherWindow(QWidget *loginWindow, const QString &username, QWidget *parent)
    : QMainWindow(parent), m_loginWindow(loginWindow) {
    initUI();

    setWindowTitle("Ласкаво просимо, " + username + "!");

    loadDataFromJSON();
    applyGlobalTheme();
}

// Функція побудови, структурування та конфігурації елементів графічного інтерфейсу вікна
void WeatherWindow::initUI() {
    setWindowTitle("Робочий простір: Моніторинг погоди");
    resize(480, 620);

    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(15, 15, 15, 15);
    mainLayout->setSpacing(10);

    QHBoxLayout *topPanel = new QHBoxLayout();
    backButton = new QPushButton("← Вийти з профілю", this);
    backButton->setObjectName("btnBack");
    backButton->setCursor(Qt::PointingHandCursor);

    themeButton = new QPushButton(isDarkTheme ? "☀️ Світла тема" : "🌙 Темна тема", this);
    themeButton->setObjectName("btnTheme");
    themeButton->setCursor(Qt::PointingHandCursor);

    topPanel->addWidget(backButton);
    topPanel->addStretch();
    topPanel->addWidget(themeButton);
    mainLayout->addLayout(topPanel);

    QHBoxLayout *cityLayout = new QHBoxLayout();
    QLabel *cityLabel = new QLabel("Поточний регіон:", this);
    cityLabel->setObjectName("boldLabel");
    cityComboBox = new QComboBox(this);
    cityLayout->addWidget(cityLabel);
    cityLayout->addWidget(cityComboBox, 1);
    mainLayout->addLayout(cityLayout);

    QGroupBox *addCityGroup = new QGroupBox(" Додати нову локацію в список ", this);
    QHBoxLayout *addGroupLayout = new QHBoxLayout(addCityGroup);
    newCityField = new QLineEdit(this);
    newCityField->setPlaceholderText("Введіть назву міста...");
    addCityButton = new QPushButton("Додати", this);
    addCityButton->setObjectName("btnAdd");
    addCityButton->setCursor(Qt::PointingHandCursor);
    addGroupLayout->addWidget(newCityField, 1);
    addGroupLayout->addWidget(addCityButton);
    mainLayout->addWidget(addCityGroup);

    QGroupBox *mainCard = new QGroupBox(" Стан атмосфери ", this);
    QVBoxLayout *cardLayout = new QVBoxLayout(mainCard);
    tempLabel = new QLabel("0°C", this);
    tempLabel->setObjectName("tempLabel");
    tempLabel->setAlignment(Qt::AlignCenter);
    conditionLabel = new QLabel("⚡ -", this);
    conditionLabel->setObjectName("condLabel");
    conditionLabel->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(tempLabel);
    cardLayout->addWidget(conditionLabel);
    mainLayout->addWidget(mainCard);

    QGroupBox *detailsCard = new QGroupBox(" Деталі ", this);
    QVBoxLayout *detailsLayout = new QVBoxLayout(detailsCard);
    humidityLabel = new QLabel("💧 Відносна вологість повітря: -", this);
    humidityLabel->setObjectName("detLabel");
    detailsLayout->addWidget(humidityLabel);
    mainLayout->addWidget(detailsCard);

    graphWidget = new WeatherGraph(this);
    QLabel *graphTitle = new QLabel("<b>Аналітичний прогноз зміни температури:</b>", this);
    graphTitle->setObjectName("titleLabel");
    mainLayout->addWidget(graphTitle);
    mainLayout->addWidget(graphWidget, 1);

    refreshButton = new QPushButton("Синхронізувати з конфігом", this);
    refreshButton->setCursor(Qt::PointingHandCursor);
    mainLayout->addWidget(refreshButton);

    connect(cityComboBox, &QComboBox::currentTextChanged, this, &WeatherWindow::onCityChanged);
    connect(refreshButton, &QPushButton::clicked, this, &WeatherWindow::loadDataFromJSON);
    connect(backButton, &QPushButton::clicked, this, &WeatherWindow::onBackToLoginPressed);
    connect(addCityButton, &QPushButton::clicked, this, &WeatherWindow::onAddNewCityPressed);
    connect(themeButton, &QPushButton::clicked, this, &WeatherWindow::onToggleThemePressed);
}

// Статична функція централізованого оновлення QSS-стилів оформлення додатка
void WeatherWindow::applyGlobalTheme() {
    if (isDarkTheme) {
        qApp->setStyleSheet(
            "QMainWindow, QWidget { background-color: #1e272e; font-family: 'Segoe UI', sans-serif; color: #f5f6fa; }"
            "QComboBox { background-color: #2f3640; border: 1px solid #718093; border-radius: 6px; padding: 6px 12px; color: white; outline: none; }"
            "QComboBox:focus { border: 1px solid #00a8ff; }"

            "QGroupBox { background-color: #2f3640; border: none; border-radius: 8px; margin-top: 15px; padding-top: 35px; font-weight: bold; color: #00a8ff; }"
            "QGroupBox::title { subcontrol-origin: padding; subcontrol-position: top left; left: 15px; top: 10px; }"
            "QGroupBox QLabel { background-color: transparent; border: none; background: none; }"

            "WeatherGraph { background-color: transparent; background: none; border: none; }"

            "QLineEdit { background-color: #2f3640; border: 1px solid #718093; border-radius: 6px; padding: 6px; color: white; outline: none; }"
            "QLineEdit:focus { border: 1px solid #00a8ff; }"

            "QPushButton { background-color: #4cd137; color: white; border: none; border-radius: 6px; padding: 8px 15px; font-weight: bold; outline: none; }"
            "QPushButton:hover { background-color: #44bd32; }"
            "QPushButton#btnBack { background-color: #718093; outline: none; }"
            "QPushButton#btnBack:hover { background-color: #636e72; }"
            "QPushButton#btnAdd { background-color: #00a8ff; outline: none; }"
            "QPushButton#btnAdd:hover { background-color: #0097e6; }"
            "QPushButton#btnTheme { background-color: #fbc531; color: #1e272e; outline: none; }"
            "QPushButton#btnTheme:hover { background-color: #e1b12c; }"

            "QLabel { color: #dcdde1; font-size: 13px; }"
            "QLabel#tempLabel { color: #00a8ff; font-size: 42px; font-weight: bold; }"
            "QLabel#condLabel { font-size: 15px; font-weight: 500; color: #ffffff; }"
            "QLabel#boldLabel, QLabel#titleLabel { color: #ffffff; }"
        );
    } else {
        qApp->setStyleSheet(
            "QMainWindow, QWidget { background-color: #f4f6f9; font-family: 'Segoe UI', sans-serif; color: #333333; }"
            "QComboBox { background-color: white; border: 1px solid #dcdde1; border-radius: 6px; padding: 6px 12px; color: #2c3e50; outline: none; }"
            "QComboBox:focus { border: 1px solid #4a90e2; }"

            "QGroupBox { background-color: white; border: none; border-radius: 8px; margin-top: 15px; padding-top: 35px; font-weight: bold; color: #2c3e50; }"
            "QGroupBox::title { subcontrol-origin: padding; subcontrol-position: top left; left: 15px; top: 10px; }"
            "QGroupBox QLabel { background-color: transparent; border: none; background: none; }"

            "WeatherGraph { background-color: transparent; background: none; border: none; }"

            "QLineEdit { background-color: white; border: 1px solid #ccd1d9; border-radius: 6px; padding: 6px; color: black; outline: none; }"
            "QLineEdit:focus { border: 1px solid #4a90e2; }"

            "QPushButton { background-color: #2ecc71; color: white; border: none; border-radius: 6px; padding: 8px 15px; font-weight: bold; outline: none; }"
            "QPushButton:hover { background-color: #27ae60; }"
            "QPushButton#btnBack { background-color: #95a5a6; outline: none; }"
            "QPushButton#btnBack:hover { background-color: #7f8c8d; }"
            "QPushButton#btnAdd { background-color: #4a90e2; outline: none; }"
            "QPushButton#btnAdd:hover { background-color: #357abd; }"
            "QPushButton#btnTheme { background-color: #34495e; color: white; outline: none; }"
            "QPushButton#btnTheme:hover { background-color: #2c3e50; }"

            "QLabel { color: #57606f; font-size: 13px; }"
            "QLabel#tempLabel { color: #4a90e2; font-size: 42px; font-weight: bold; }"
            "QLabel#condLabel { font-size: 15px; font-weight: 500; color: #2c3e50; }"
            "QLabel#boldLabel, QLabel#titleLabel { color: #2c3e50; }"
        );
    }
}

// Слот обробки кліку на кнопку перемикання кольорової теми інтерфейсу
void WeatherWindow::onToggleThemePressed() {
    isDarkTheme = !isDarkTheme;
    applyGlobalTheme();

    if (themeButton) {
        themeButton->setText(isDarkTheme ? "☀️ Світла тема" : "🌙 Темна тема");
    }

    if (graphWidget) {
        graphWidget->update();
    }
}

// Слот для закриття поточного вікна та повернення до попереднього вікна авторизації LoginWindow
void WeatherWindow::onBackToLoginPressed() {
    if (m_loginWindow) {
        this->close();
        m_loginWindow->show();
    }
}

// Слот генерації випадкових метеорологічних характеристик нового міста та їх збереження у JSON
void WeatherWindow::onAddNewCityPressed() {
    QString cityName = newCityField->text().trimmed();
    if (cityName.isEmpty()) {
        QMessageBox::warning(this, "Помилка", "Назва міста не порожня!");
        return;
    }

    if (weatherDatabase.contains(cityName)) {
        QMessageBox::information(this, "Увага", "Місто вже є!");
        return;
    }

    CityData newData;
    newData.temp = QRandomGenerator::global()->bounded(19.0) + 12.0;
    newData.humidity = QRandomGenerator::global()->bounded(static_cast<int>(40), static_cast<int>(90));
    QStringList conditions = {"Сонячно", "Хмарно", "Мінлива хмарність", "Дощ"};
    int conditionsCount = static_cast<int>(conditions.size());
    newData.condition = conditions[QRandomGenerator::global()->bounded(0, conditionsCount)];

    for (int i = 0; i < 5; ++i) {
        double randomOffset = QRandomGenerator::global()->bounded(8.0) - 4.0;
        newData.forecast.append(newData.temp + randomOffset);
    }

    weatherDatabase[cityName] = newData;

    QJsonObject mainObj;

    for (auto it = weatherDatabase.begin(); it != weatherDatabase.end(); ++it) {
        QJsonObject cityObj;
        cityObj["temperature"] = it.value().temp;
        cityObj["humidity"] = it.value().humidity;
        cityObj["condition"] = it.value().condition;
        QJsonArray forecastArr;
        for (double val : it.value().forecast) {
            forecastArr.append(val);
        }
        cityObj["forecast"] = forecastArr;

        mainObj[it.key()] = cityObj;
    }

    QFile file("weather_data.json");
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QJsonDocument doc(mainObj);
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
    } else {
        QMessageBox::warning(this, "Помилка", "Не вдалося зберегти нове місто у weather_data.json");
    }

    cityComboBox->addItem(cityName);
    cityComboBox->setCurrentText(cityName);
    newCityField->clear();
}

// Функція десеріалізації, зчитування та парсингу погодних даних із локального JSON файлу конфігурації
void WeatherWindow::loadDataFromJSON() {
    QFile file("weather_data.json");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        weatherDatabase.clear(); cityComboBox->clear();
        cityComboBox->addItems(QStringList() << "Київ" << "Лондон" << "Токіо");
        return;
    }
    QByteArray data = file.readAll(); file.close();
    QJsonDocument doc = QJsonDocument::fromJson(data); QJsonObject mainObj = doc.object();

    weatherDatabase.clear();
    cityComboBox->blockSignals(true); cityComboBox->clear();
    for (const QString& city : mainObj.keys()) {
        QJsonObject cityObj = mainObj[city].toObject();
        CityData cData;
        cData.temp = cityObj["temperature"].toDouble();
        cData.humidity = cityObj["humidity"].toInt();
        cData.condition = cityObj["condition"].toString();
        QJsonArray forecastArr = cityObj["forecast"].toArray();
        for (auto val : forecastArr) cData.forecast.append(val.toDouble());
        weatherDatabase[city] = cData;
        cityComboBox->addItem(city);
    }
    cityComboBox->blockSignals(false);
    onCityChanged();
}

// Слот оновлення текстових міток інтерфейсу та даних графіка при зміні поточного активного регіону
void WeatherWindow::onCityChanged() {
    QString currentCity = cityComboBox->currentText();
    if (!weatherDatabase.contains(currentCity)) return;
    CityData data = weatherDatabase[currentCity];
    tempLabel->setText(QString::number(data.temp, 'f', 1) + " °C");
    conditionLabel->setText("⚡ " + data.condition);
    humidityLabel->setText("💧 Відносна вологість повітря: " + QString::number(data.humidity) + " %");

    graphWidget->setForecastData(data.forecast);
    graphWidget->update();
}