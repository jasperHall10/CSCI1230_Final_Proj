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
    float dofFocus = 4.f;
    float dofAperature = 0.3f;
    float dofMaxBlur = 20.5f;

    //god rays:
    bool screenRaysEnabled = true;
    float rayFadeStart = 0.2f;
    float rayFadeEnd = 0.6f;
    float rayExposure = 4.2f;
    float rayDecay = 0.971f;
    float rayWeight = 0.055f;
    float rayMaxBrightness = 0.73f;
    float glowCoreRadius = 0.008f;
    float glowHaloStrength = 0.0f;
    float glowHaloFalloff = 20.0f;
    float skyGlow = 0.047f;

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
    float graveBumpDepth = 0.115f;     // gravestone bump depth in world units
    float barkBumpDepth  = 0.03f;      // tree bark bump depth in world units

    //path stones: tuned values, no longer exposed in the sidebar
    bool  stonesEnabled     = true;
    float stoneSize         = 1.0f;   // multiplier on stone width
    float stoneHeight       = 1.35f;  // multiplier on stone thickness (lower = flatter)
    float stoneSink         = 0.4f;   // fraction of each stone buried in the ground
    float stoneRowSpacing   = 0.43f;  // distance between rows along the path
    float stonePathWidth    = 0.42f;  // distance between stones across the path
    float stoneEdgeAmount   = 0.55f;  // chance of small stones outside the path edges
    float stoneRoundedShare = 1.0f;   // 0 = all cut stones, 1 = all rounded
    float stoneMessiness    = 1.65f;  // multiplier on position/rotation jitter
    float stoneBumpStrength = 0.032f; // bump depth in world units
    float stoneRoundness    = 13.f;   // sphere rows for rounded stones (whole numbers)
    float stoneSeed         = 1377.f; // whole numbers; a different layout per value

    //rock texture mix: relative weights, how often each texture is picked
    float stoneMixBrownGray  = 3.0f;  // rock030
    float stoneMixLightMossy = 1.05f; // rock034

    //textured ground (ground048 soil): tuned values, no longer exposed in the sidebar
    float groundTiling     = 0.25f;   // texture repeats per world unit
    float groundBrightness = 0.37f;   // multiplier on the soil texture (night scene)
    float groundBumpDepth  = 0.185f;  // bump depth in world units
};


// The global Settings object, will be initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
