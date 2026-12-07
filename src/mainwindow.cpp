#include "mainwindow.h"
#include "settings.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QSettings>
#include <QLabel>
#include <QGroupBox>
#include <QScrollArea>
#include <QScrollBar>
#include <QWheelEvent>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QTimer>
#include <QVariant>
#include <algorithm>
#include <iostream>
#include <QColorDialog>

#include <chrono>


namespace {
// where "Save as Defaults" keeps slider values (Windows: registry under HKCU\Software)
const char *kSettingsOrg = "CS1230";
const char *kSettingsApp = "MoonlitForest";

// Sends wheel events on an unfocused slider/spin box/combo box to the sidebar's
// scroll bar, so scrolling the panel doesn't change settings by accident.
// Click a control first to scroll its value with the wheel.
class SidebarWheelFilter : public QObject {
public:
    SidebarWheelFilter(QScrollBar *scrollBar, QObject *parent)
        : QObject(parent), m_scrollBar(scrollBar) {}

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() == QEvent::Wheel) {
            QWidget *widget = qobject_cast<QWidget *>(watched);
            if (widget && !widget->hasFocus()) {
                QCoreApplication::sendEvent(m_scrollBar, event);
                return true;
            }
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QScrollBar *m_scrollBar;
};
}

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

    // the sidebar scrolls when it's taller than the window
    QScrollArea *sideScroll = new QScrollArea();
    sideScroll->setWidget(sidePanel);
    sideScroll->setWidgetResizable(true);
    sideScroll->setFrameShape(QFrame::NoFrame);
    sideScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sideScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    sideScroll->setFixedWidth(sidePanel->width() + sideScroll->verticalScrollBar()->sizeHint().width() + 2);

    hLayout->addWidget(sideScroll);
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

    QLabel *fog_label = new QLabel(); // Fog section label
    fog_label->setText("Fog");
    fog_label->setFont(font);
    QLabel *fogDistance_label = new QLabel(); // Fog distance label
    fogDistance_label->setText("Fog Distance:");

    QLabel *colorGrade_label = new QLabel(); // Color grade label
    colorGrade_label->setText("Color Grade:");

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
    // lnear->addWidget(nearSlider);
    // lnear->addWidget(nearBox);
    // nearLayout->setLayout(lnear);

    // lfar->addWidget(farSlider);
    // lfar->addWidget(farBox);
    // farLayout->setLayout(lfar);

    // Extra Credit:
    ec1 = new QCheckBox();
    ec1->setText(QStringLiteral("Fog"));
    ec1->setChecked(false);

    ec2 = new QCheckBox();
    ec2->setText(QStringLiteral("Show Depth Buffer"));
    ec2->setChecked(false);

    ec3 = new QCheckBox();
    ec3->setText(QStringLiteral("Invert"));
    ec3->setChecked(false);

    // ec4->setChecked(false);

    //rain code:
    rainCheckBox = new QCheckBox("Rain");
    rainCheckBox->setChecked(false);

    rainSlider = new QSlider(Qt::Horizontal);
    rainSlider->setRange(0, 100);
    rainSlider->setValue(27);

    rainLabel = new QLabel("Rain Intensity: 27%");

    cameraPathButton = new QPushButton("Play Camera Path");
    vLayout->addWidget(cameraPathButton);

    vLayout->addWidget(uploadFile);
    vLayout->addWidget(saveImage);

    //fog:
    QGroupBox *fogLayout = new QGroupBox();
    QHBoxLayout *lfog = new QHBoxLayout();

    fogSlider = new QSlider(Qt::Orientation::Horizontal);
    fogSlider->setTickInterval(1);
    fogSlider->setMinimum(5);
    fogSlider->setMaximum(100);
    fogSlider->setValue(50);

    fogBox = new QSpinBox();
    fogBox->setMinimum(5);
    fogBox->setMaximum(100);
    fogBox->setSingleStep(1);
    fogBox->setValue(50);

    lfog->addWidget(fogSlider);
    lfog->addWidget(fogBox);
    fogLayout->setLayout(lfog);

    //color grading:
    // Color grade dropdown: same order as ColorGradePreset
    colorGradeBox = new QComboBox();
    colorGradeBox->addItem("Off");
    colorGradeBox->addItem("Moonlight");
    colorGradeBox->addItem("Lonely Night");
    colorGradeBox->setCurrentIndex(0);

    // vLayout->addWidget(tesselation_label);
    // vLayout->addWidget(param1_label);
    // vLayout->addWidget(p1Layout);
    // vLayout->addWidget(param2_label);
    // vLayout->addWidget(p2Layout);
    // vLayout->addWidget(camera_label);
    // vLayout->addWidget(near_label);
    // vLayout->addWidget(nearLayout);
    // vLayout->addWidget(far_label);
    // vLayout->addWidget(farLayout);

    //rain code:
    QLabel *rain_header = new QLabel("Rain");
    rain_header->setFont(font);
    vLayout->addWidget(rain_header);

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
    addFloatSlider(vLayout, "Sky Ambience:", &settings.skyGlow, 0.f,  0.1f, 0.0005f, 4);

    vLayout->addWidget(fog_label);
    vLayout->addWidget(fogDistance_label);
    vLayout->addWidget(fogLayout);

    vLayout->addWidget(colorGrade_label);
    vLayout->addWidget(colorGradeBox);


    vLayout->addWidget(ec_label);
    vLayout->addWidget(ec1);
    vLayout->addWidget(ec2);
    vLayout->addWidget(ec3);


    //bump mapping:
    QLabel *bump_label = new QLabel();
    bump_label->setText("Bump Mapping");
    bump_label->setFont(font);
    vLayout->addWidget(bump_label);

    QCheckBox *bumpToggle = new QCheckBox("Bump mapping");
    bumpToggle->setChecked(settings.bumpEnabled);
    vLayout->addWidget(bumpToggle);

    connect(bumpToggle, &QCheckBox::toggled, this, [this](bool on) {
        settings.bumpEnabled = on;
        realtime->settingsChanged();
    });
    addFloatSlider(vLayout, "Gravestone Bump Depth:", &settings.graveBumpDepth, 0.f, 0.3f, 0.005f, 3);
    addFloatSlider(vLayout, "Bark Bump Depth:",       &settings.barkBumpDepth,  0.f, 0.2f, 0.005f, 3);

    //path stones:
    QLabel *stones_label = new QLabel();
    stones_label->setText("Path Stones");
    stones_label->setFont(font);
    vLayout->addWidget(stones_label);

    QCheckBox *stonesToggle = new QCheckBox("Show path stones");
    stonesToggle->setChecked(settings.stonesEnabled);
    vLayout->addWidget(stonesToggle);
    connect(stonesToggle, &QCheckBox::toggled, this, [this](bool on) {
        settings.stonesEnabled = on;
        realtime->settingsChanged();
    });
    // stone and ground tuning lives in settings.h (path stones / textured ground)

    // moonColorRow->addWidget(new QLabel("Moon Color:"));
    // moonColorButton = new QPushButton();
    // moonColorButton->setFixedSize(48, 22);
    // moonColorRow->addWidget(moonColorButton);
    // moonColorRow->addStretch();
    // vLayout->addLayout(moonColorRow);*/
    // connect(moonColorButton, &QPushButton::clicked, this, &MainWindow::onPickMoonColor);
    // updateMoonSwatch();


    // save / restore slider defaults, pinned at the top of the sidebar
    QWidget *defaultsRow = new QWidget();
    QHBoxLayout *defaultsLayout = new QHBoxLayout(defaultsRow);
    defaultsLayout->setContentsMargins(0, 0, 0, 4);
    defaultsLayout->setSpacing(4);
    QPushButton *saveDefaultsButton = new QPushButton("Save as Defaults");
    saveDefaultsButton->setToolTip("Remember every slider's current value for the next launch");
    QPushButton *restoreDefaultsButton = new QPushButton("Restore Built-in");
    restoreDefaultsButton->setToolTip("Forget saved values and go back to the settings.h defaults");
    defaultsLayout->addWidget(saveDefaultsButton);
    defaultsLayout->addWidget(restoreDefaultsButton);
    vLayout->insertWidget(0, defaultsRow);

    connect(saveDefaultsButton, &QPushButton::clicked, this, [this, saveDefaultsButton]() {
        saveSliderDefaults();
        saveDefaultsButton->setText("Saved!");
        QTimer::singleShot(1200, saveDefaultsButton, [saveDefaultsButton]() {
            saveDefaultsButton->setText("Save as Defaults");
        });
    });
    connect(restoreDefaultsButton, &QPushButton::clicked, this, [this]() {
        restoreBuiltInDefaults();
    });

    // wheel over an unfocused control scrolls the sidebar instead of changing it
    SidebarWheelFilter *wheelFilter = new SidebarWheelFilter(sideScroll->verticalScrollBar(), this);
    for (QWidget *child : sidePanel->findChildren<QWidget *>()) {
        if (qobject_cast<QAbstractSlider *>(child) || qobject_cast<QAbstractSpinBox *>(child) ||
            qobject_cast<QComboBox *>(child)) {
            child->setFocusPolicy(Qt::StrongFocus);
            child->installEventFilter(wheelFilter);
        }
    }

    connectUIElements();

    // Set default values of 5 for tesselation parameters
    settings.shapeParameter1 = 5;
    settings.shapeParameter2 = 5;

    // Set default values for near and far planes
    settings.nearPlane = 0.1f;
    settings.farPlane = 100.f;

    // Set default value for fog distance
    onValChangeFog(50);

    realtime->settingsChanged();
}


void MainWindow::addFloatSlider(QBoxLayout *layout, const QString &name, float *target,
                                float min, float max, float step, int decimals) {
    // a value saved with "Save as Defaults" replaces the settings.h value
    QString key = QString(name).remove(':').trimmed();
    const float builtInDefault = *target;
    QSettings store(kSettingsOrg, kSettingsApp);
    QVariant saved = store.value("sliders/" + key);
    if (saved.isValid()) {
        *target = std::clamp(saved.toFloat(), min, max);
    }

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

    // Reset goes back to the current default (saved or built-in); shared so
    // "Save as Defaults" can update it later
    auto defaultValue = std::make_shared<float>(*target);
    QPushButton *reset = new QPushButton("Reset");
    reset->setToolTip(QString("Reset to %1").arg(*defaultValue, 0, 'f', decimals));
    reset->setFixedWidth(42);
    reset->setStyleSheet("QPushButton { font-size: 10px; padding: 1px 4px; min-height: 16px; }");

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
        spin->setValue(*defaultValue);
    });

    m_floatSliders.push_back({key, target, builtInDefault, defaultValue, spin, reset, decimals});
}

/**
 * @brief Stores every slider's current value so it's loaded on the next launch,
 * and makes it what each Reset button goes back to.
 */
void MainWindow::saveSliderDefaults() {
    QSettings store(kSettingsOrg, kSettingsApp);
    for (FloatSliderEntry &entry : m_floatSliders) {
        store.setValue("sliders/" + entry.key, *entry.target);
        *entry.resetValue = *entry.target;
        entry.reset->setToolTip(QString("Reset to %1").arg(*entry.target, 0, 'f', entry.decimals));
    }
    store.sync();
}

/**
 * @brief Forgets saved defaults and puts every slider back to its settings.h value.
 */
void MainWindow::restoreBuiltInDefaults() {
    QSettings store(kSettingsOrg, kSettingsApp);
    store.remove("sliders");
    store.sync();
    for (FloatSliderEntry &entry : m_floatSliders) {
        *entry.resetValue = entry.builtInDefault;
        entry.reset->setToolTip(QString("Reset to %1").arg(entry.builtInDefault, 0, 'f', entry.decimals));
        entry.spin->setValue(entry.builtInDefault);   // updates the slider, setting and scene
    }
}

void MainWindow::finish() {
    realtime->finish();
    delete(realtime);
}

void MainWindow::connectUIElements() {
    connectUploadFile();
    connectSaveImage();
    // connectNear();
    // connectFar();
    //rain code:
    connectRain();
    connectCameraPath();
    connectExtraCredit();
    connectFog();
    connectColorGrade();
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

// void MainWindow::connectNear() {
//     connect(nearSlider, &QSlider::valueChanged, this, &MainWindow::onValChangeNearSlider);
//     connect(nearBox, static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
//             this, &MainWindow::onValChangeNearBox);
// }

// void MainWindow::connectFar() {
//     connect(farSlider, &QSlider::valueChanged, this, &MainWindow::onValChangeFarSlider);
//     connect(farBox, static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
//             this, &MainWindow::onValChangeFarBox);
// }


//rain code:
void MainWindow::connectRain() {
    connect(rainCheckBox, &QCheckBox::toggled, this, &MainWindow::onRainToggled);
    connect(rainSlider, &QSlider::valueChanged, this, &MainWindow::onRainIntensityChanged);

    connect(rainSlider, &QSlider::valueChanged, this, [this](int value) {
        rainLabel->setText(QString("Rain Intensity: %1%").arg(value));
    });
}

//fog/color grading:
void MainWindow::connectFog() {
    connect(fogSlider, &QSlider::valueChanged, this, &MainWindow::onValChangeFog);
    connect(fogBox, static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            this, &MainWindow::onValChangeFog);
}

void MainWindow::connectColorGrade() {
    connect(colorGradeBox, &QComboBox::currentIndexChanged,
            this, &MainWindow::onColorGradeChanged);
}


//camera path:
void MainWindow::connectCameraPath() {
    connect(cameraPathButton, &QPushButton::clicked, this, &MainWindow::onCameraPath);
}

void MainWindow::onCameraPath() {
    realtime->startCameraPath();
}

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


//fog/color grading
void MainWindow::onValChangeFog(int newValue) {
    QSignalBlocker blockSlider(fogSlider);
    QSignalBlocker blockBox(fogBox);
    fogSlider->setValue(newValue);
    fogBox->setValue(newValue);
    settings.fogDistance = newValue;
    realtime->settingsChanged();
}

void MainWindow::onColorGradeChanged(int index) {
    settings.colorGradePreset = index;
    realtime->settingsChanged();
}

void MainWindow::connectExtraCredit() {
    connect(ec1, &QCheckBox::clicked, this, &MainWindow::onExtraCredit1);
    connect(ec2, &QCheckBox::clicked, this, &MainWindow::onExtraCredit2);
    connect(ec3, &QCheckBox::clicked, this, &MainWindow::onExtraCredit3);
}

// Extra Credit:

void MainWindow::onExtraCredit1() {
    settings.extraCredit1 = !settings.extraCredit1;
    realtime->settingsChanged();
}

void MainWindow::onExtraCredit2() {
    settings.extraCredit2 = !settings.extraCredit2;
    realtime->settingsChanged();
}

void MainWindow::onExtraCredit3() {
    settings.extraCredit3 = !settings.extraCredit3;
    realtime->settingsChanged();
}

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
