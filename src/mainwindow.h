#pragma once

#include <QMainWindow>
#include <QCheckBox>
#include <QSlider>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include "realtime.h"
#include "utils/aspectratiowidget/aspectratiowidget.hpp"

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    void initialize();
    void finish();

private:
    void connectUIElements();
    void connectParam1();
    void connectParam2();
    void connectNear();
    void connectFar();

    void connectUploadFile();
    void connectEffects();

    QPushButton *uploadFile;
    Realtime *realtime;
    AspectRatioWidget *aspectRatioWidget;

    QCheckBox *ec1;
    QPushButton *ec2;
    QCheckBox *ec3;
    QCheckBox *ec4;
    QCheckBox *ec5;

    QCheckBox *rainBox;
    QCheckBox *snowBox;
    QCheckBox *mistBox;
    QCheckBox *confBox;

private slots:
    void onUploadFile();

    void onRain();
    void onMist();
    void onSnow();
    void onConf();

    void onInverse();
    void onColourGrade();
    void onParticles();
    void onApplyColorFilter();
    void onOrbit();
};
