#include "mainwindow.h"
#include "settings.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QSettings>
#include <QLabel>
#include <QGroupBox>
#include <iostream>

void MainWindow::initialize() {
    realtime = new Realtime;
    aspectRatioWidget = new AspectRatioWidget(this);
    aspectRatioWidget->setAspectWidget(realtime, 3.f/4.f);
    QHBoxLayout *hLayout = new QHBoxLayout; // horizontal alignment
    QVBoxLayout *vLayout = new QVBoxLayout(); // vertical alignment
    vLayout->setAlignment(Qt::AlignTop);
    hLayout->addLayout(vLayout);
    hLayout->addWidget(aspectRatioWidget, 1);
    this->setLayout(hLayout);

    // Create labels in sidebox
    QFont font;
    font.setPointSize(12);
    font.setBold(true);

    // QLabel *season_label = new QLabel();
    // season_label->setText("Season");
    // season_label->setFont(font);

    QLabel *weather_label = new QLabel();
    weather_label->setText("Weather");
    weather_label->setFont(font);

    QLabel *fx_label = new QLabel();
    fx_label->setText("Effects");
    fx_label->setFont(font);

    // Create file uploader for scene file
    uploadFile = new QPushButton();
    uploadFile->setText(QStringLiteral("Upload Scene File"));

    // Extra Credit:
    ec1 = new QCheckBox();
    ec1->setText(QStringLiteral("Invert Colours"));
    ec1->setChecked(false);

    ec4 = new QCheckBox();
    ec4->setText(QStringLiteral("Apply Color Grading"));
    ec4->setChecked(false);

    ec2 = new QPushButton();
    ec2->setText(QStringLiteral("Colour Grading"));
    ec2->setChecked(false);

    ec3 = new QCheckBox();
    ec3->setText(QStringLiteral("Particles"));
    ec3->setChecked(false);

    ec5 = new QCheckBox();
    ec5->setText(QStringLiteral("Camera Orbit"));
    ec5->setChecked(false);

    rainBox = new QCheckBox();
    rainBox->setText(QStringLiteral("Rainy"));
    rainBox->setChecked(false);

    mistBox = new QCheckBox();
    mistBox->setText(QStringLiteral("Misty"));
    mistBox->setChecked(false);

    snowBox = new QCheckBox();
    snowBox->setText(QStringLiteral("Snowy"));
    snowBox->setChecked(false);

    confBox = new QCheckBox();
    confBox->setText(QStringLiteral("Confetti"));
    confBox->setChecked(false);

    vLayout->addWidget(uploadFile);

    // vLayout->addWidget(season_label);
    vLayout->addWidget(weather_label);
    vLayout->addWidget(rainBox);
    vLayout->addWidget(mistBox);
    vLayout->addWidget(snowBox);
    vLayout->addWidget(confBox);

    vLayout->addWidget(fx_label);
    vLayout->addWidget(ec1);
    vLayout->addWidget(ec4);
    vLayout->addWidget(ec2);
    vLayout->addWidget(ec3);
    vLayout->addWidget(ec5);

    connectUIElements();
}

void MainWindow::finish() {
    realtime->finish();
    delete(realtime);
}

void MainWindow::connectUIElements() {
    connectUploadFile();
    connectEffects();
}

void MainWindow::connectUploadFile() {
    connect(uploadFile, &QPushButton::clicked, this, &MainWindow::onUploadFile);
}


void MainWindow::connectEffects() {
    connect(ec1, &QCheckBox::clicked, this, &MainWindow::onInverse);
    connect(ec2, &QCheckBox::clicked, this, &MainWindow::onColourGrade);
    connect(ec3, &QCheckBox::clicked, this, &MainWindow::onParticles);
    connect(ec4, &QCheckBox::clicked, this, &MainWindow::onApplyColorFilter);
    connect(ec5, &QCheckBox::clicked, this, &MainWindow::onOrbit);

    connect(rainBox, &QCheckBox::clicked, this, &MainWindow::onRain);
    connect(mistBox, &QCheckBox::clicked, this, &MainWindow::onMist);
    connect(snowBox, &QCheckBox::clicked, this, &MainWindow::onSnow);
    connect(confBox, &QCheckBox::clicked, this, &MainWindow::onConf);

}


void MainWindow::onUploadFile() {
    // Get abs path of scene file
    QString configFilePath = QFileDialog::getOpenFileName(this, tr("Upload File"),
                                                          QDir::currentPath()
                                                              .append(QDir::separator())
                                                              .append("scenefiles")
                                                              .append(QDir::separator())
                                                              .append("realtime")
                                                              .append(QDir::separator())
                                                              .append("required"), tr("Scene Files (*.json)"));
    if (configFilePath.isNull()) {
        std::cout << "Failed to load null scenefile." << std::endl;
        return;
    }

    settings.sceneFilePath = configFilePath.toStdString();

    std::cout << "Loaded scenefile: \"" << configFilePath.toStdString() << "\"." << std::endl;

    realtime->uploadScene();
}


void MainWindow::onRain() {
    settings.rain = !settings.rain;
    realtime->settingsChanged();
}

void MainWindow::onMist() {
    settings.mist = !settings.mist;
    realtime->settingsChanged();
}

void MainWindow::onSnow() {
    settings.snow = !settings.snow;
    realtime->settingsChanged();
}

void MainWindow::onConf() {
    settings.conf = !settings.conf;
    realtime->settingsChanged();
}


void MainWindow::onInverse() {
    settings.inverse = !settings.inverse;
    realtime->settingsChanged();
}

void MainWindow::onApplyColorFilter() {
    settings.grade = !settings.grade;
    realtime->settingsChanged();
}

void MainWindow::onColourGrade() {
    // Get abs path of .cube file
    QString configFilePath = QFileDialog::getOpenFileName(this, tr("Colour Grading"),
                                                          QDir::currentPath()
                                                              .append(QDir::separator())
                                                              .append("resources")
                                                              .append(QDir::separator())
                                                              .append("luts"), tr("Scene Files (*.cube)"));
    if (configFilePath.isNull()) {
        std::cout << "Failed to load null scenefile." << std::endl;
        return;
    }

    std::cout << "Loaded colorFilter: \"" << configFilePath.toStdString() << "\"." << std::endl;
    settings.colorFilter = configFilePath.toStdString();
    realtime->settingsChanged();
}

void MainWindow::onParticles() {
    settings.particles = !settings.particles;
    realtime->settingsChanged();
}

void MainWindow::onOrbit() {
    settings.orbit = !settings.orbit;
    realtime->settingsChanged();
}
