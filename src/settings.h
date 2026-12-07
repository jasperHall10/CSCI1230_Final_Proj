#ifndef SETTINGS_H
#define SETTINGS_H

#include <string>

struct Settings {
    std::string sceneFilePath;
    int shapeParameter1 = 1;
    int shapeParameter2 = 1;
    float nearPlane = 1;
    float farPlane = 1;
    bool perPixelFilter = false;
    bool kernelBasedFilter = false;
    bool extraCredit1 = false;
    bool extraCredit2 = false;
    bool extraCredit3 = false;
    bool extraCredit4 = false;

    //rain:
    bool rainEnabled = false;
    float rainIntensity = 0.27f;

    //depth of field:
    bool  dofEnabled = true;
    float dofFocus = 2.f;
    float dofAperature = 0.3f;
    float dofMaxBlur = 30.f;

    //god rays:
    bool screenRaysEnabled = true;
    float rayFadeStart = 0.2f;
    float rayFadeEnd = 0.6f;
    float rayExposure = 4.2f;
    float rayDecay = 0.971f;
    float rayWeight = 0.066f;
    float rayMaxBrightness = 0.73f;
    float glowCoreRadius = 0.032f;
    float glowHaloStrength = 0.0f;
    float glowHaloFalloff = 20.0f;
    float skyGlow = 0.03f;

    //postprocessing:

    //fog:
    // bool perPixelFilter = false;
    float fogDistance = 50;
    int colorGradePreset = 0;
    // bool kernelBasedFilter = false;
    // bool extraCredit1 = false;
    // bool extraCredit2 = false;
    // bool extraCredit3 = false;
    // bool extraCredit4 = false;
    bool bumpEnabled = true;
};


// The global Settings object, will be initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
