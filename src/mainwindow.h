#pragma once

#include <QMainWindow>
#include <QCheckBox>
#include <QSlider>
#include <QLabel>
#include <QSpinBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <memory>
#include <vector>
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

    // From old Project 6
    // void connectPerPixelFilter();
    // void connectKernelBasedFilter();

    void connectUploadFile();
    void connectSaveImage();
    void connectExtraCredit();

    //rain:
    void connectRain();

    void addFloatSlider(QBoxLayout *layout, const QString &name, float *target,
                        float min, float max, float step, int decimals);

    // every addFloatSlider, so "Save as Defaults" / "Restore Built-in" can reach them
    struct FloatSliderEntry {
        QString key;                          // label without the colon, used as the save key
        float *target;
        float builtInDefault;                 // value from settings.h
        std::shared_ptr<float> resetValue;    // what this slider's Reset button goes back to
        QDoubleSpinBox *spin;
        QPushButton *reset;
        int decimals;
    };
    std::vector<FloatSliderEntry> m_floatSliders;
    void saveSliderDefaults();
    void restoreBuiltInDefaults();

    //fog:
    void connectFog();
    void connectColorGrade();


    Realtime *realtime;
    AspectRatioWidget *aspectRatioWidget;

    //moon stuff
    // Moon color picker
    QPushButton *moonColorButton = nullptr;
    void onPickMoonColor();
    void updateMoonSwatch();

    // From old Project 6
    // QCheckBox *filter1;
    // QCheckBox *filter2;

    QPushButton *uploadFile;
    QPushButton *saveImage;
    QSlider *p1Slider;
    QSlider *p2Slider;
    QSpinBox *p1Box;
    QSpinBox *p2Box;
    QSlider *nearSlider;
    QSlider *farSlider;
    QDoubleSpinBox *nearBox;
    QDoubleSpinBox *farBox;

    // Extra Credit:
    QCheckBox *ec1;
    QCheckBox *ec2;
    QCheckBox *ec3;
    // QCheckBox *ec4;

    //rain:
    QCheckBox *rainCheckBox;
    QSlider *rainSlider;
    QLabel *rainLabel;

    //camera path:
    QPushButton *cameraPathButton;
    void connectCameraPath();
    void onCameraPath();

    //fog:
    QSlider *fogSlider;
    QSpinBox *fogBox;
    QComboBox *colorGradeBox;

private slots:
    // From old Project 6
    // void onPerPixelFilter();
    // void onKernelBasedFilter();

    void onUploadFile();
    void onSaveImage();
    void onValChangeP1(int newValue);
    void onValChangeP2(int newValue);
    void onValChangeNearSlider(int newValue);
    void onValChangeFarSlider(int newValue);
    void onValChangeNearBox(double newValue);
    void onValChangeFarBox(double newValue);

    // Extra Credit:
    void onExtraCredit1();
    void onExtraCredit2();
    void onExtraCredit3();
    // void onExtraCredit4();

    //rain:
    void onRainToggled(bool checked);
    void onRainIntensityChanged(int value);

    //fog:
    void onValChangeFog(int newValue);
    void onColorGradeChanged(int index);
};
