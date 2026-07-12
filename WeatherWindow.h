#ifndef WEATHERWINDOW_H
#define WEATHERWINDOW_H

#include <QMainWindow>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QVector>
#include <QMap>

class WeatherGraph : public QWidget {
    Q_OBJECT
public:
    WeatherGraph(QWidget *parent = nullptr) : QWidget(parent) { setMinimumHeight(120); }
    void setForecastData(const QVector<double>& data) { forecastData = data; update(); }
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    QVector<double> forecastData;
};

class WeatherWindow : public QMainWindow {
    Q_OBJECT
public:
    WeatherWindow(QWidget *loginWindow, const QString &username, QWidget *parent = nullptr);
    friend class WeatherGraph;

    static void applyGlobalTheme();
private slots:
    void onCityChanged();
    void loadDataFromJSON();
    void onBackToLoginPressed();
    void onAddNewCityPressed();
    void onToggleThemePressed();
private:
    void initUI();

    QWidget *m_loginWindow;

    QComboBox *cityComboBox;
    QLabel *tempLabel;
    QLabel *conditionLabel;
    QLabel *humidityLabel;
    WeatherGraph *graphWidget;
    QPushButton *refreshButton;

    QLineEdit *newCityField;
    QPushButton *addCityButton;
    QPushButton *backButton;
    QPushButton *themeButton;

    struct CityData {
        double temp;
        int humidity;
        QString condition;
        QVector<double> forecast;
    };
    QMap<QString, CityData> weatherDatabase;

    static bool isDarkTheme;
};
#endif // WEATHERWINDOW_H