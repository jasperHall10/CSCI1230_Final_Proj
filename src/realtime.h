#pragma once

// Defined before including GLEW to suppress deprecation messages on macOS
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <glm/glm.hpp>

#include <unordered_map>
#include <functional>
#include <string>
#include <QElapsedTimer>
#include <QOpenGLWidget>
#include <QTime>
#include <QTimer>

#include <QOpenGLShaderProgram>
#include "utils/sceneparser.h"
#include "camera.h"
#include <lsystem.h>

#include <dof.h>
#include <texture.h>
#include <crepuscular.h>
#include <framebuffer.h>

#include "camerapath.h"
#include "featurecontrols.h"

#include "depthbuffer/scenedepthbuffer.h"
#include "postprocess/postprocesspipeline.h"
#include "fog/fogeffect.h"
#include "colorgrading/colorgradingeffect.h"

struct ShapeVertexData {
    int vertexOffset;
    int vertexCount;
    glm::mat4 modelMatrix;
    ScenePrimitive primitive;
    SceneMaterial material;
};

class Realtime : public QOpenGLWidget
{
public:
    Realtime(QWidget *parent = nullptr);
    void finish();                                      // Called on program exit
    void sceneChanged();
    void settingsChanged();
    void saveViewportImage(std::string filePath);
    void startCameraPath();

public slots:
    void tick(QTimerEvent* event);                      // Called once per tick of m_timer

protected:
    void initializeGL() override;                       // Called once at the start of the program
    void paintGL() override;                            // Called whenever the OpenGL context changes or by an update() request
    void resizeGL(int width, int height) override;      // Called when window size changes

private:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void timerEvent(QTimerEvent *event) override;

    //my helper functions
    std::vector<float> updateVertexData();
    void initializeScene();
    glm::mat3 getRotationMatrix(float angle, glm::vec3 axis);
    void initializeRain();
    void drawRain();
    void finishRain();

    // Tick Related Variables
    int m_timer;                                        // Stores timer which attempts to run ~60 times per second
    QElapsedTimer m_elapsedTimer;                       // Stores timer which keeps track of actual time between frames

    // Input Related Variables
    bool m_mouseDown = false;                           // Stores state of left mouse button
    glm::vec2 m_prev_mouse_pos;                         // Stores mouse position
    std::unordered_map<Qt::Key, bool> m_keyMap;         // Stores whether keys are pressed or not

    // Device Correction Variables
    double m_devicePixelRatio;

    //adding global variables
    RenderData m_metaData;
    GLuint m_programID;

    std::vector<ShapeVertexData> m_tessellatedShapes;
    std::vector<float> m_vertexData;

    float m_prevNearPlane;
    float m_prevFarPlane;
    int m_sceneWidth = 0;
    int m_sceneHeight;
    camera m_sceneCamera;

    int m_prevTessellationParam1;
    int m_prevTessellationParam2;

    GLuint m_vbo;
    GLuint m_vao;


    //variables for rain:

    //rain shader program variables
    GLuint m_rainProgramID;
    GLuint m_rainVao = 0;
    GLuint m_rainQuadVbo = 0;
    GLuint m_rainSeedVbo = 0;
    GLuint m_rainTexture = 0;

    //time for updating position
    float m_totalTime = 0.f;

    // lightning (only while rain is on): random strikes, each a few quick flickers
    void updateLightning(float deltaTime);
    static float lightningEnvelope(float t, const glm::vec3 &starts, const glm::vec3 &peaks);
    float m_nextStrikeIn = 4.f;    // seconds until the next strike
    float m_strikeTime   = -1.f;   // seconds since the current strike began (-1 = none)
    float m_flash        = 0.f;    // 0..1 flash brightness sent to the shaders
    glm::vec3 m_strikeStarts{0.f}; // when each of the 3 flickers begins (seconds)
    glm::vec3 m_strikePeaks{0.f};  // how bright each flicker is
    std::mt19937 m_lightningRng{9001};
    static constexpr float kStrikeGapMin   = 6.f;    // seconds between strikes
    static constexpr float kStrikeGapMax   = 20.f;
    static constexpr float kFlashFade      = 18.f;   // how fast each flicker fades (1/s)
    static constexpr float kFlashSkyGlow   = 0.12f;  // extra sky brightness at full flash

    int   m_maxDrops    = 30000;
    int   m_activeDrops = 8000;

    glm::vec3 m_rainBoxSize = glm::vec3(30.f, 20.f, 30.f);
    float m_rainGroundY      = 0.f;
    float m_rainFallSpeed    = 15.f;
    float m_rainStreakLength = 0.6f;
    float m_rainStreakWidth  = 0.02f;


    //variables for l-system:
    void addTrees();
    void addShape(PrimitiveType type, const glm::mat4 &ctm, const SceneMaterial &material);

    LSystemParams m_treeParams;
    SceneMaterial m_barkMaterial;
    SceneMaterial m_leafMaterial;

    unsigned m_treeBaseSeed = 2024;
    //special marker for scene file
    static constexpr float kTreeMarkerShininess = 777.f;


    //variables for dof and crepuscular:
    Crepuscular m_crepuscular;
    DepthOfField m_dof;
    Texture m_quad;
    FrameBuffer m_sceneFB, m_finFB;

    // Fallbacks
    glm::vec3 moonlightColor = glm::vec3{0.78f, 0.85f, 1.f};
    glm::vec3 moonlightDir = glm::vec3{-0.665f, -0.276f, 0.694f};


    //variables for camera path:

    CameraPath m_cameraPath;

    float m_pathTime = 0.f;
    float m_pathDuration = 40.f; // seconds
    bool m_pathPlaying = false;
    FeatureControls m_controls;

    //for integrating camera class with camera path:
    void applyCamera(const glm::vec3 &pos, const glm::vec3 &look, const glm::vec3 &up);


    //variables for postprocessing:
    // SceneDepthBuffer m_sceneDepthBuffer;

    FrameBuffer m_postInFB;
    PostProcessPipeline m_postProcessPipeline;
    FogEffect m_fogEffect;
    PostProcessEffect m_depthViewEffect;
    PostProcessEffect m_invertEffect;
    ColorGradingEffect m_colorGradingEffect;

    // reads the sidebar controls
    void updatePostProcessFromSettings();

    //bump mapping:
    struct ShapeMesh { GLuint vao = 0, vbo = 0; int vertexCount = 0; };
    struct GraveInstance { glm::mat4 ctm; SceneMaterial material; };

    GLuint m_graveProgram = 0;
    GLuint m_stoneTexture = 0, m_stoneHeightTexture = 0;
    GLuint m_bigStoneTexture = 0, m_bigStoneHeightTexture = 0;
    ShapeMesh m_graveMeshes[3];            // Grave1, Grave2, Grave3
    std::vector<GraveInstance> m_graves;   // gravestone shapes pulled out of the scene

    GLuint loadTexture(const QString &path);
    void   uploadGraveMesh(ShapeMesh &mesh, const std::vector<float> &vertices);
    glm::mat4 graveModelMatrix(int i) const;
    void   drawGraves();

    // path stones: rocks drawn with instancing, one draw call per (texture, shape).
    // The scene's "Path" cube (shininess 778) is a marker for where the path runs;
    // it isn't drawn itself.
    static constexpr int kRockTextureCount = 2;   // rock030 (brown-gray), rock034 (light mossy)
    static constexpr int kStoneShapeCount  = 2;   // 0 = rounded (sphere), 1 = cut (cube)
    struct StoneBatch {
        GLuint vao = 0, instanceVbo = 0;
        int instanceCount = 0;
    };
    StoneBatch m_stoneBatches[kRockTextureCount][kStoneShapeCount];
    GLuint m_stoneMeshVbo[kStoneShapeCount] = {0, 0};
    int    m_stoneMeshVertexCount[kStoneShapeCount] = {0, 0};
    GLuint m_rockColorTextures[kRockTextureCount] = {};
    GLuint m_rockHeightTextures[kRockTextureCount] = {};
    int totalStoneCount() const;
    int m_stoneRoundnessBuilt = -1;            // sphere detail the rounded mesh was built with
    void buildRoundedStoneMesh();

    // textured ground: the scene's ground cube (shininess 779) is drawn with the
    // grave shader so it gets the soil texture and bump mapping
    static constexpr float kGroundMarkerShininess = 779.f;
    std::vector<glm::mat4> m_groundCtms;
    GLuint m_groundVao = 0;                    // cube mesh, no instancing
    GLuint m_groundColorTexture = 0, m_groundHeightTexture = 0;
    void drawGround(const std::function<GLint(const std::string &)> &loc);
    bool       m_hasPathMarker = false;
    glm::mat4  m_pathMarkerCtm = glm::mat4(1.f);
    std::vector<float> m_prevStoneParams;      // layout settings at the last generateStones()
    std::vector<float> stoneLayoutParams() const;
    static constexpr float kPathMarkerShininess = 778.f;
    void initStoneMeshes();
    void extractPathMarker();
    void scatterPathLeaves();
    // fallen leaves on the path
    static constexpr float    kPathLeafDensity = 3.f;    // leaves per square unit of path
    static constexpr float    kPathLeafSizeMin = 0.16f;  // leaf length, world units
    static constexpr float    kPathLeafSizeMax = 0.30f;
    static constexpr unsigned kPathLeafSeed    = 4242;
    void generateStones();
    void drawStones(const std::function<GLint(const std::string &)> &loc);

    //texturing trees:
    GLuint m_barkTexture = 0;
    GLuint m_leafTexture = 0;
};
