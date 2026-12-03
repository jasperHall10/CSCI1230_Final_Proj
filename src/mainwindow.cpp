#include "mainwindow.h"
#include "settings.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QSettings>
#include <QLabel>
#include <QGroupBox>
#include <iostream>
#include <QColorDialog>


void MainWindow::initialize() {
    realtime = new Realtime;
    aspectRatioWidget = new AspectRatioWidget(this);
    aspectRatioWidget->setAspectWidget(realtime, 3.f/4.f);
    QHBoxLayout *hLayout = new QHBoxLayout;
    hLayout->setContentsMargins(6, 6, 6, 6);
    hLayout->setSpacing(6);

    QWidget *sidePanel = new QWidget();
    sidePanel->setFixedWidth(235);
    sidePanel->setStyleSheet(
        "QWidget { font-size: 11px; }"
        "QGroupBox { border: none; margin: 0px; padding: 0px; }"
        "QPushButton { padding: 2px 6px; min-height: 18px; }"
        "QSpinBox, QDoubleSpinBox { padding: 1px 2px; min-height: 18px; max-width: 56px; }"
        "QSlider::groove:horizontal { height: 4px; background: #555; border-radius: 2px; }"
        "QSlider::handle:horizontal { width: 10px; height: 10px; margin: -3px 0; background: #ddd; border-radius: 5px; }"
        );

    QVBoxLayout *vLayout = new QVBoxLayout(sidePanel);
    vLayout->setAlignment(Qt::AlignTop);
    vLayout->setContentsMargins(2, 2, 2, 2);
    vLayout->setSpacing(2);

    hLayout->addWidget(sidePanel);
    hLayout->addWidget(aspectRatioWidget, 1);
    this->setLayout(hLayout);

    // Create labels in sidebox
    QFont font;
    font.setPointSize(10);
    font.setBold(true);
    QLabel *tesselation_label = new QLabel(); // Parameters label
    tesselation_label->setText("Tesselation");
    tesselation_label->setFont(font);
    QLabel *camera_label = new QLabel(); // Camera label
    camera_label->setText("Camera");
    camera_label->setFont(font);

    // From old Project 6
    // QLabel *filters_label = new QLabel(); // Filters label
    // filters_label->setText("Filters");
    // filters_label->setFont(font);

    QLabel *ec_label = new QLabel(); // Extra Credit label
    ec_label->setText("Extra Credit");
    ec_label->setFont(font);
    QLabel *param1_label = new QLabel(); // Parameter 1 label
    param1_label->setText("Parameter 1:");
    QLabel *param2_label = new QLabel(); // Parameter 2 label
    param2_label->setText("Parameter 2:");
    QLabel *near_label = new QLabel(); // Near plane label
    near_label->setText("Near Plane:");
    QLabel *far_label = new QLabel(); // Far plane label
    far_label->setText("Far Plane:");


    // From old Project 6
    // // Create checkbox for per-pixel filter
    // filter1 = new QCheckBox();
    // filter1->setText(QStringLiteral("Per-Pixel Filter"));
    // filter1->setChecked(false);
    // // Create checkbox for kernel-based filter
    // filter2 = new QCheckBox();
    // filter2->setText(QStringLiteral("Kernel-Based Filter"));
    // filter2->setChecked(false);

    // Create file uploader for scene file
    uploadFile = new QPushButton();
    uploadFile->setText(QStringLiteral("Upload Scene File"));
    
    saveImage = new QPushButton();
    saveImage->setText(QStringLiteral("Save Image"));

    // Creates the boxes containing the parameter sliders and number boxes
    QGroupBox *p1Layout = new QGroupBox(); // horizonal slider 1 alignment
    QHBoxLayout *l1 = new QHBoxLayout();
    QGroupBox *p2Layout = new QGroupBox(); // horizonal slider 2 alignment
    QHBoxLayout *l2 = new QHBoxLayout();

    // Create slider controls to control parameters
    p1Slider = new QSlider(Qt::Orientation::Horizontal); // Parameter 1 slider
    p1Slider->setTickInterval(1);
    p1Slider->setMinimum(1);
    p1Slider->setMaximum(25);
    p1Slider->setValue(1);

    p1Box = new QSpinBox();
    p1Box->setMinimum(1);
    p1Box->setMaximum(25);
    p1Box->setSingleStep(1);
    p1Box->setValue(1);

    p2Slider = new QSlider(Qt::Orientation::Horizontal); // Parameter 2 slider
    p2Slider->setTickInterval(1);
    p2Slider->setMinimum(1);
    p2Slider->setMaximum(25);
    p2Slider->setValue(1);

    p2Box = new QSpinBox();
    p2Box->setMinimum(1);
    p2Box->setMaximum(25);
    p2Box->setSingleStep(1);
    p2Box->setValue(1);

    // Adds the slider and number box to the parameter layouts
    // l1->addWidget(p1Slider);
    // l1->addWidget(p1Box);
    // p1Layout->setLayout(l1);

    // l2->addWidget(p2Slider);
    // l2->addWidget(p2Box);
    // p2Layout->setLayout(l2);

    // Creates the boxes containing the camera sliders and number boxes
    QGroupBox *nearLayout = new QGroupBox(); // horizonal near slider alignment
    QHBoxLayout *lnear = new QHBoxLayout();
    QGroupBox *farLayout = new QGroupBox(); // horizonal far slider alignment
    QHBoxLayout *lfar = new QHBoxLayout();

    // Create slider controls to control near/far planes
    nearSlider = new QSlider(Qt::Orientation::Horizontal); // Near plane slider
    nearSlider->setTickInterval(1);
    nearSlider->setMinimum(1);
    nearSlider->setMaximum(1000);
    nearSlider->setValue(10);

    nearBox = new QDoubleSpinBox();
    nearBox->setMinimum(0.01f);
    nearBox->setMaximum(10.f);
    nearBox->setSingleStep(0.1f);
    nearBox->setValue(0.1f);

    farSlider = new QSlider(Qt::Orientation::Horizontal); // Far plane slider
    farSlider->setTickInterval(1);
    farSlider->setMinimum(1000);
    farSlider->setMaximum(10000);
    farSlider->setValue(10000);

    farBox = new QDoubleSpinBox();
    farBox->setMinimum(10.f);
    farBox->setMaximum(100.f);
    farBox->setSingleStep(0.1f);
    farBox->setValue(100.f);

    // Adds the slider and number box to the parameter layouts
    lnear->addWidget(nearSlider);
    lnear->addWidget(nearBox);
    nearLayout->setLayout(lnear);

    lfar->addWidget(farSlider);
    lfar->addWidget(farBox);
    farLayout->setLayout(lfar);

    // Extra Credit:
    // ec1 = new QCheckBox();
    // ec1->setText(QStringLiteral("Extra Credit 1"));
    // ec1->setChecked(false);

    // ec2 = new QCheckBox();
    // ec2->setText(QStringLiteral("Extra Credit 2"));
    // ec2->setChecked(false);

    // ec3 = new QCheckBox();
    // ec3->setText(QStringLiteral("Extra Credit 3"));
    // ec3->setChecked(false);

    // ec4 = new QCheckBox();
    // ec4->setText(QStringLiteral("Extra Credit 4"));
    // ec4->setChecked(false);

    //rain code:
    rainCheckBox = new QCheckBox("Rain");
    rainCheckBox->setChecked(false);

    rainSlider = new QSlider(Qt::Horizontal);
    rainSlider->setRange(0, 100);
    rainSlider->setValue(27);

    rainLabel = new QLabel("Rain Intensity: 27%");
    // rainLabel->setMinimumWidth(130);

    vLayout->addWidget(uploadFile);
    vLayout->addWidget(saveImage);
    // vLayout->addWidget(tesselation_label);
    // vLayout->addWidget(param1_label);
    // vLayout->addWidget(p1Layout);
    // vLayout->addWidget(param2_label);
    // vLayout->addWidget(p2Layout);
    vLayout->addWidget(camera_label);
    vLayout->addWidget(near_label);
    vLayout->addWidget(nearLayout);
    vLayout->addWidget(far_label);
    vLayout->addWidget(farLayout);

    // From old Project 6
    // vLayout->addWidget(filters_label);
    // vLayout->addWidget(filter1);
    // vLayout->addWidget(filter2);

    // Extra Credit:
    // vLayout->addWidget(ec_label);
    // vLayout->addWidget(ec1);
    // vLayout->addWidget(ec2);
    // vLayout->addWidget(ec3);
    // vLayout->addWidget(ec4);

    //rain code:
    vLayout->addWidget(rainCheckBox);
    vLayout->addWidget(rainSlider);
    vLayout->addWidget(rainLabel);

    // DoF
    QLabel *dof_label = new QLabel();
    dof_label->setText("Depth of Field");
    dof_label->setFont(font);
    vLayout->addWidget(dof_label);
    QCheckBox *dofToggle = new QCheckBox("Enable depth of field");
    dofToggle->setChecked(settings.dofEnabled);
    vLayout->addWidget(dofToggle);
    connect(dofToggle, &QCheckBox::toggled, this, [this](bool on) {
        settings.dofEnabled = on;
        realtime->settingsChanged();
    });
    addFloatSlider(vLayout, "Focus Distance:", &settings.dofFocus, 0.5f, 20.f,  0.25f, 2);
    addFloatSlider(vLayout, "Aperture:", &settings.dofAperature, 0.f,  1.f,   0.01f, 2);
    addFloatSlider(vLayout, "Max Blur (px):", &settings.dofMaxBlur, 0.f,  60.f,  0.5f,  1);

    // God rays
    QLabel *godrays_label = new QLabel();
    godrays_label->setText("God Rays");
    godrays_label->setFont(font);
    vLayout->addWidget(godrays_label);
    QCheckBox *screenRaysToggle = new QCheckBox("Enable screen-space god rays");
    screenRaysToggle->setChecked(settings.screenRaysEnabled);
    vLayout->addWidget(screenRaysToggle);
    connect(screenRaysToggle, &QCheckBox::toggled, this, [this](bool on) {
        settings.screenRaysEnabled = on;
        realtime->settingsChanged();
    });
    addFloatSlider(vLayout, "Intensity:", &settings.rayWeight, 0.f,  0.2f, 0.001f, 3);
    addFloatSlider(vLayout, "Moon Size:", &settings.glowCoreRadius, 0.f,  0.2f, 0.001f, 3);
    addFloatSlider(vLayout, "Sky Ambience:", &settings.skyGlow, 0.f,  0.1f, 0.0005f, 4);   /* QHBoxLayout *moonColorRow = new QHBoxLayout();
    moonColorRow->addWidget(new QLabel("Moon Color:"));
    moonColorButton = new QPushButton();
    moonColorButton->setFixedSize(48, 22);
    moonColorRow->addWidget(moonColorButton);
    moonColorRow->addStretch();
    vLayout->addLayout(moonColorRow);*/
    // connect(moonColorButton, &QPushButton::clicked, this, &MainWindow::onPickMoonColor);
    // updateMoonSwatch();


    connectUIElements();

    // Set default values of 5 for tesselation parameters
    settings.shapeParameter1 = 25;
    settings.shapeParameter2 = 25;
    realtime->settingsChanged();

    // Set default values for near and far planes
    onValChangeNearBox(0.1f);
    onValChangeFarBox(10.f);
}


void MainWindow::addFloatSlider(QBoxLayout *layout, const QString &name, float *target,
                                float min, float max, float step, int decimals) {
    QLabel *label = new QLabel(name);
    QGroupBox *box = new QGroupBox();
    QHBoxLayout *row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 2);
    row->setSpacing(4);

    // QSlider only holds ints, so it counts in units of `step`.
    QSlider *slider = new QSlider(Qt::Orientation::Horizontal);
    slider->setMinimum(int(std::round(min / step)));
    slider->setMaximum(int(std::round(max / step)));
    slider->setValue(int(std::round(*target / step)));

    QDoubleSpinBox *spin = new QDoubleSpinBox();
    spin->setDecimals(decimals);
    spin->setMinimum(min);
    spin->setMaximum(max);
    spin->setSingleStep(step);
    spin->setValue(*target);

    // Reset restores the value this setting had when the UI was built.
    const float defaultValue = *target;
    QPushButton *reset = new QPushButton("Reset");
    reset->setToolTip(QString("Reset to %1").arg(defaultValue, 0, 'f', decimals));
    reset->setFixedWidth(38);

    row->addWidget(slider);
    row->addWidget(spin);
    row->addWidget(reset);
    box->setLayout(row);
    layout->addWidget(label);
    layout->addWidget(box);

    connect(slider, &QSlider::valueChanged, this, [=, this](int v) {
        float value = v * step;
        QSignalBlocker block(spin);
        spin->setValue(value);
        *target = value;
        realtime->settingsChanged();
    });
    connect(spin, static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
            this, [=, this](double value) {
                QSignalBlocker block(slider);
                slider->setValue(int(std::round(value / step)));
                *target = float(value);
                realtime->settingsChanged();
            });
    // Setting the spin box fires its handler above, which syncs the slider and settings.
    connect(reset, &QPushButton::clicked, this, [=]() {
        spin->setValue(defaultValue);
    });
}

void MainWindow::finish() {
    realtime->finish();
    delete(realtime);
}

void MainWindow::connectUIElements() {
    // From old Project 6
    //connectPerPixelFilter();
    //connectKernelBasedFilter();
    connectUploadFile();
    connectSaveImage();
    // connectParam1();
    // connectParam2();
    connectNear();
    connectFar();
    // connectExtraCredit();
    //rain code:
    connectRain();
}


// From old Project 6
// void MainWindow::connectPerPixelFilter() {
//     connect(filter1, &QCheckBox::clicked, this, &MainWindow::onPerPixelFilter);
// }
// void MainWindow::connectKernelBasedFilter() {
//     connect(filter2, &QCheckBox::clicked, this, &MainWindow::onKernelBasedFilter);
// }

void MainWindow::connectUploadFile() {
    connect(uploadFile, &QPushButton::clicked, this, &MainWindow::onUploadFile);
}

void MainWindow::connectSaveImage() {
    connect(saveImage, &QPushButton::clicked, this, &MainWindow::onSaveImage);
}

// void MainWindow::connectParam1() {
//     connect(p1Slider, &QSlider::valueChanged, this, &MainWindow::onValChangeP1);
//     connect(p1Box, static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged),
//             this, &MainWindow::onValChangeP1);
// }

// void MainWindow::connectParam2() {
//     connect(p2Slider, &QSlider::valueChanged, this, &MainWindow::onValChangeP2);
//     connect(p2Box, static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged),
//             this, &MainWindow::onValChangeP2);
// }

void MainWindow::connectNear() {
    connect(nearSlider, &QSlider::valueChanged, this, &MainWindow::onValChangeNearSlider);
    connect(nearBox, static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onValChangeNearBox);
}

void MainWindow::connectFar() {
    connect(farSlider, &QSlider::valueChanged, this, &MainWindow::onValChangeFarSlider);
    connect(farBox, static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onValChangeFarBox);
}

// void MainWindow::connectExtraCredit() {
//     connect(ec1, &QCheckBox::clicked, this, &MainWindow::onExtraCredit1);
//     connect(ec2, &QCheckBox::clicked, this, &MainWindow::onExtraCredit2);
//     connect(ec3, &QCheckBox::clicked, this, &MainWindow::onExtraCredit3);
//     connect(ec4, &QCheckBox::clicked, this, &MainWindow::onExtraCredit4);
// }

//rain code:
void MainWindow::connectRain() {
    connect(rainCheckBox, &QCheckBox::toggled, this, &MainWindow::onRainToggled);
    connect(rainSlider, &QSlider::valueChanged, this, &MainWindow::onRainIntensityChanged);

    connect(rainSlider, &QSlider::valueChanged, this, [this](int value) {
        rainLabel->setText(QString("Rain Intensity: %1%").arg(value));
    });
}

// From old Project 6
// void MainWindow::onPerPixelFilter() {
//     settings.perPixelFilter = !settings.perPixelFilter;
//     realtime->settingsChanged();
// }
// void MainWindow::onKernelBasedFilter() {
//     settings.kernelBasedFilter = !settings.kernelBasedFilter;
//     realtime->settingsChanged();
// }

// void MainWindow::onPickMoonColor() {
//     const glm::vec3 original = realtime->getMoonColor();
//     QColorDialog *dialog = new QColorDialog(
//         QColor::fromRgbF(original.r, original.g, original.b), this);
//     dialog->setWindowTitle("Moon color");
//     dialog->setAttribute(Qt::WA_DeleteOnClose);

//     connect(dialog, &QColorDialog::currentColorChanged, this, [this](const QColor &c) {
//         realtime->setMoonColor(glm::vec3(c.redF(), c.greenF(), c.blueF()));
//         updateMoonSwatch();
//     });
//     connect(dialog, &QColorDialog::rejected, this, [this, original]() {
//         realtime->setMoonColor(original);
//         updateMoonSwatch();
//     });
//     dialog->open();
// }

// void MainWindow::updateMoonSwatch() {
//     if (!moonColorButton) return;
//     glm::vec3 c = realtime->getMoonColor();
//     QColor q = QColor::fromRgbF(std::clamp(c.r, 0.f, 1.f), std::clamp(c.g, 0.f, 1.f),
//                                 std::clamp(c.b, 0.f, 1.f));
//     moonColorButton->setStyleSheet(QString("background-color: %1; border: 1px solid #888;").arg(q.name()));
// }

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

    realtime->sceneChanged();
}

void MainWindow::onSaveImage() {
    if (settings.sceneFilePath.empty()) {
        std::cout << "No scene file loaded." << std::endl;
        return;
    }
    std::string sceneName = settings.sceneFilePath.substr(0, settings.sceneFilePath.find_last_of("."));
    sceneName = sceneName.substr(sceneName.find_last_of("/")+1);
    QString filePath = QFileDialog::getSaveFileName(this, tr("Save Image"),
                                                    QDir::currentPath()
                                                        .append(QDir::separator())
                                                        .append("student_outputs")
                                                        .append(QDir::separator())
                                                        .append("realtime")
                                                        .append(QDir::separator())
                                                        .append("required")
                                                        .append(QDir::separator())
                                                        .append(sceneName), tr("Image Files (*.png)"));
    std::cout << "Saving image to: \"" << filePath.toStdString() << "\"." << std::endl;
    realtime->saveViewportImage(filePath.toStdString());
}

void MainWindow::onValChangeP1(int newValue) {
    p1Slider->setValue(newValue);
    p1Box->setValue(newValue);
    settings.shapeParameter1 = p1Slider->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeP2(int newValue) {
    p2Slider->setValue(newValue);
    p2Box->setValue(newValue);
    settings.shapeParameter2 = p2Slider->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeNearSlider(int newValue) {
    //nearSlider->setValue(newValue);
    nearBox->setValue(newValue/100.f);
    settings.nearPlane = nearBox->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeFarSlider(int newValue) {
    //farSlider->setValue(newValue);
    farBox->setValue(newValue/100.f);
    settings.farPlane = farBox->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeNearBox(double newValue) {
    nearSlider->setValue(int(newValue*100.f));
    //nearBox->setValue(newValue);
    settings.nearPlane = nearBox->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeFarBox(double newValue) {
    farSlider->setValue(int(newValue*100.f));
    //farBox->setValue(newValue);
    settings.farPlane = farBox->value();
    realtime->settingsChanged();
}

// Extra Credit:

// void MainWindow::onExtraCredit1() {
//     settings.extraCredit1 = !settings.extraCredit1;
//     realtime->settingsChanged();
// }

// void MainWindow::onExtraCredit2() {
//     settings.extraCredit2 = !settings.extraCredit2;
//     realtime->settingsChanged();
// }

// void MainWindow::onExtraCredit3() {
//     settings.extraCredit3 = !settings.extraCredit3;
//     realtime->settingsChanged();
// }

// void MainWindow::onExtraCredit4() {
//     settings.extraCredit4 = !settings.extraCredit4;
//     realtime->settingsChanged();
// }

//rain code:
void MainWindow::onRainToggled(bool checked) {
    settings.rainEnabled = checked;
    realtime->settingsChanged();
}

void MainWindow::onRainIntensityChanged(int value) {
    settings.rainIntensity = value / 100.f;
    realtime->settingsChanged();
}
