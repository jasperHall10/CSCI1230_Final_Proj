#include "realtime.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <iostream>
#include "settings.h"

#include "utils/scenedata.h"
#include "utils/sceneparser.h"
#include "camera.h"
#include "utils/shaderloader.h"
#include "numbers"
#include "random"

//l-system CODE:
#include "shapes/cone.h"
#include "shapes/cube.h"
#include "shapes/sphere.h"
#include "shapes/cylinder.h"
#include <glm/gtc/matrix_transform.hpp>

#include "objloader.h"

// ================== Rendering the Scene!

Realtime::Realtime(QWidget *parent)
    : QOpenGLWidget(parent)
{
    m_prev_mouse_pos = glm::vec2(size().width()/2, size().height()/2);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    m_keyMap[Qt::Key_W]       = false;
    m_keyMap[Qt::Key_A]       = false;
    m_keyMap[Qt::Key_S]       = false;
    m_keyMap[Qt::Key_D]       = false;
    m_keyMap[Qt::Key_Control] = false;
    m_keyMap[Qt::Key_Space]   = false;

    // If you must use this function, do not edit anything above this
}

void Realtime::finish() {
    killTimer(m_timer);
    this->makeCurrent();

    // Students: anything requiring OpenGL calls when the program exits should be done here
    glDeleteProgram(m_programID);
    glDeleteBuffers(1, &m_vbo);
    glDeleteVertexArrays(1, &m_vao);

    //call finishRain()
    finishRain();

    //call finish on dof and crepuscular stuff
    this->m_sceneFB.destroy();
    this->m_finFB.destroy();

    this->m_crepuscular.destroyGL();
    this->m_dof.destroyGL();
    this->m_quad.destroyGL();

    m_fogEffect.cleanup();
    m_invertEffect.cleanup();
    m_colorGradingEffect.cleanup();
    m_depthViewEffect.cleanup();
    m_postProcessPipeline.cleanup();

    m_postInFB.destroy();

    // Delete grave shader program
    if (m_graveProgram != 0) {
        glDeleteProgram(m_graveProgram);
        m_graveProgram = 0;
    }

    // Delete grave textures
    GLuint graveTextures[4] = {
        m_stoneTexture,
        m_stoneHeightTexture,
        m_bigStoneTexture,
        m_bigStoneHeightTexture
    };
    glDeleteTextures(4, graveTextures);
    m_stoneTexture = m_stoneHeightTexture = 0;
    m_bigStoneTexture = m_bigStoneHeightTexture = 0;

    // Delete grave mesh VAOs and VBOs
    for (int i = 0; i < 3; ++i) {
        if (m_graveMeshes[i].vbo != 0) {
            glDeleteBuffers(1, &m_graveMeshes[i].vbo);
            m_graveMeshes[i].vbo = 0;
        }
        if (m_graveMeshes[i].vao != 0) {
            glDeleteVertexArrays(1, &m_graveMeshes[i].vao);
            m_graveMeshes[i].vao = 0;
        }
        m_graveMeshes[i].vertexCount = 0;
    }

    //finish for tree textures:
    GLuint treeTextures[2] = { m_barkTexture, m_leafTexture };
    glDeleteTextures(2, treeTextures);
    m_barkTexture = m_leafTexture = 0;

    this->doneCurrent();
}

/**
 * @brief This function frees memory used by the rain shader program
 */
void Realtime::finishRain() {
    glDeleteProgram(m_rainProgramID);
    glDeleteBuffers(1, &m_rainQuadVbo);
    glDeleteBuffers(1, &m_rainSeedVbo);
    glDeleteVertexArrays(1, &m_rainVao);
    glDeleteTextures(1, &m_rainTexture);
}

void Realtime::initializeGL() {
    m_devicePixelRatio = this->devicePixelRatio();

    m_timer = startTimer(1000/60);
    m_elapsedTimer.start();

    // Initializing GL.
    // GLEW (GL Extension Wrangler) provides access to OpenGL functions.
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "Error while initializing GL: " << glewGetErrorString(err) << std::endl;
    }
    std::cout << "Initialized GL: Version " << glewGetString(GLEW_VERSION) << std::endl;

    // Allows OpenGL to draw objects appropriately on top of one another
    glEnable(GL_DEPTH_TEST);
    // Tells OpenGL to only draw the front face
    glEnable(GL_CULL_FACE);
    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Students: anything requiring OpenGL calls when the program starts should be done here

    //compile and link our vertex and fragment shaders
    m_programID = ShaderLoader::createShaderProgram(":/resources/shaders/default.vert", ":/resources/shaders/default.frag");

    glUseProgram(m_programID);

    //generate vbo
    glGenBuffers(1, &m_vbo);

    //bind the vbo
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

    //generate vao
    glGenVertexArrays(1, &m_vao);

    //bind the vao
    glBindVertexArray(m_vao);

    //add position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6*sizeof(GLfloat), reinterpret_cast<void*>(0));

    //add normal attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6*sizeof(GLfloat), reinterpret_cast<void*>(3*sizeof(GLfloat)));

    //enable attributes
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);

    //unbind the vao and vbo
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    //call initialize rain function
    initializeRain();

    //tree textures:
    m_barkTexture = loadTexture(":/resources/textures/bark.png");
    m_leafTexture = loadTexture(":/resources/textures/leaf.png");

    //bump mapping/gravestones:
    m_graveProgram = ShaderLoader::createShaderProgram(":/resources/shaders/grave.vert",
                                                       ":/resources/shaders/grave.frag");

    m_stoneTexture          = loadTexture(":/resources/textures/stone_color.png");
    m_stoneHeightTexture    = loadTexture(":/resources/textures/stone_height.png");
    m_bigStoneTexture       = loadTexture(":/resources/textures/stone_big_color.png");
    m_bigStoneHeightTexture = loadTexture(":/resources/textures/stone_big_height.png");

    const char *graveNames[3] = {"Grave1", "Grave2", "Grave3"};
    for (int i = 0; i < 3; ++i) {
        uploadGraveMesh(m_graveMeshes[i],
                        ObjLoader::loadObject(":/resources/models/Gravestone.obj", graveNames[i]));
    }

    //call glInit functions for dof and crepuscular
    int fboWidth  = size().width()  * m_devicePixelRatio;
    int fboHeight = size().height() * m_devicePixelRatio;

    this->m_sceneFB.create(fboWidth, fboHeight, GL_RGBA, Depth::Texture);
    this->m_finFB.create(fboWidth, fboHeight, GL_RGBA8, Depth::None);

    this->m_quad.glInit();
    this->m_crepuscular.glInit();
    this->m_dof.glInit();

    m_postInFB.create(fboWidth, fboHeight, GL_RGBA8, Depth::None);
    m_postProcessPipeline.initialize(fboWidth, fboHeight);

    m_fogEffect.initialize(":/resources/shaders/postprocess/fog.frag");
    m_invertEffect.initialize(":/resources/shaders/postprocess/invert.frag");
    m_colorGradingEffect.initialize(":/resources/shaders/postprocess/colorgrading.frag");
    m_colorGradingEffect.setPreset(static_cast<ColorGradePreset>(settings.colorGradePreset));
    m_depthViewEffect.initialize(":/resources/shaders/postprocess/depthview.frag");

    // effects run in the order they're added
    m_postProcessPipeline.addEffect(&m_fogEffect);
    m_postProcessPipeline.addEffect(&m_invertEffect);
    m_postProcessPipeline.addEffect(&m_colorGradingEffect);
    m_postProcessPipeline.addEffect(&m_depthViewEffect);
}

//gravestone/bump mapping code:
GLuint Realtime::loadTexture(const QString &path) {
    QImage image(path);
    if (image.isNull()) {
        std::cerr << "Failed to load texture: " << path.toStdString() << std::endl;
        return 0;
    }
    image = image.convertToFormat(QImage::Format_RGBA8888);

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, image.width(), image.height(), 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, image.constBits());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

void Realtime::uploadGraveMesh(ShapeMesh &mesh, const std::vector<float> &v) {
    if (v.empty()) return;
    mesh.vertexCount = v.size() / 8;                  // position(3) + normal(3) + uv(2)

    glGenVertexArrays(1, &mesh.vao);
    glBindVertexArray(mesh.vao);
    glGenBuffers(1, &mesh.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

glm::mat4 Realtime::graveModelMatrix(int i) const {
    static const glm::vec3 scales[3] = {
        glm::vec3(1.55f, 1.0f, 6.80f),    // Grave1
        glm::vec3(1.70f, 1.0f, 9.90f),    // Grave2
        glm::vec3(2.50f, 1.0f, 3.20f)     // Grave3
    };
    glm::mat4 m = m_graves[i].ctm;
    m = glm::translate(m, glm::vec3(0.f, -0.12f, 0.f));   // sink slightly into the ground
    return glm::scale(m, scales[i % 3]);
}

//rain code:
/**
 * @brief This function sets up all the data piping for the rain feature. It sets
 * up a VBO with 8 elements representing the four corners of a unit quad and a
 * VAO with one attribute of length 2 (one per corner). It also sets up a VBO/VAO for
 * the random seed that each raindrop gets where the divisor of this seed attribute is
 * 1 so one random seed is used for all 4 vertices of each raindrop. It also sets up
 * the raindrop texture that is used.
 */
void Realtime::initializeRain() {
    m_rainProgramID = ShaderLoader::createShaderProgram(":/resources/shaders/rain.vert", ":/resources/shaders/rain.frag");

    //corners of the unit quad
    float corners[] = {-0.5f,-0.5f,
                       0.5f,-0.5f,
                       -0.5f,0.5f,
                       0.5f,0.5f};

    auto randNumGenerator = std::mt19937(42);

    auto uniformRandVar = std::uniform_real_distribution<float>(0.0f, 1.0f);

    //4 random nums per drop (representing position and variation)
    std::vector<float> seeds = std::vector<float>(m_maxDrops * 4);

    for (float &seed : seeds) {
        //generate a random seed [0,1]
        seed = uniformRandVar(randNumGenerator);
    }

    //create and bind the rain vao
    glGenVertexArrays(1, &m_rainVao);
    glBindVertexArray(m_rainVao);

    //create and bind the rain quad vbo (one VBO with only four elements)
    glGenBuffers(1, &m_rainQuadVbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_rainQuadVbo);

    //add the corner data to the quad vbo (just 4 elements)
    glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);

    //add one attribute to the rain vao
    glEnableVertexAttribArray(0);
    //this attribute represents one corner of the unit quad (2 elements) because each vertex will be one corner of the quad
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(GLfloat), nullptr);

    //create and bind the rain seed vbo
    glGenBuffers(1, &m_rainSeedVbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_rainSeedVbo);

    //add all the random seeds to the seed vbo
    glBufferData(GL_ARRAY_BUFFER, seeds.size() * sizeof(float), seeds.data(), GL_STATIC_DRAW);

    //add a second attribute to the rain vao
    glEnableVertexAttribArray(1);
    //this attribute represents the seed of one corner of a quad of rain
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), nullptr);
    //once per instance (instead of once per vertex) so that every corner of one quad has the same seed
    glVertexAttribDivisor(1, 1);

    //unbind the rain vao and vbos
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    //loading raindrop texture image
    QImage img;
    if (!img.load(":/resources/images/raindrop.png")) {
        std::cerr << "Failed to load raindrop.png" << std::endl;
    }
    img = img.convertToFormat(QImage::Format_RGBA8888).mirrored();

    //generate and bind the raindrop texture
    glGenTextures(1, &m_rainTexture);
    glBindTexture(GL_TEXTURE_2D, m_rainTexture);

    //add the texture image as the texture and define filtering
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img.width(), img.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, img.bits());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    //unbind texture
    glBindTexture(GL_TEXTURE_2D, 0);
}

/**
 * @brief Helper function that sends all the scene's vertex data, the lights with their coefficients, global
 * lighting coefficients, and the view/projection matrix to the GPU
 */
void Realtime::initializeScene() {
    std::cout << "initializing scene" << std::endl;

    //call parsing logic to get renderData
    std::string scenePath = settings.sceneFilePath;
    bool success = SceneParser::parse(scenePath, m_metaData);

    if (!success) {
        std::cout << "Error loading scene" << std::endl;
        return;
    }

    //l-system CODE:
    addTrees();

    //call helper function to get the vertex data
    std::vector<GLfloat> vertexData = updateVertexData();

    //copy the vertex data into the vbo
    glBufferData(GL_ARRAY_BUFFER, vertexData.size() * sizeof(GLfloat), vertexData.data(), GL_STATIC_DRAW);

    //loop through all lights and send them to the GPU
    int lightCount = 0;
    for (int i = 0; i < m_metaData.lights.size(); ++i) {
        lightCount = lightCount + 1;

        std::string uniformName = "lights[" + std::to_string(i) + "]";
        SceneLightData currentLight = m_metaData.lights[i];

        GLint typeID = glGetUniformLocation(m_programID, (uniformName + ".type").c_str());
        glUniform1i(typeID, static_cast<GLuint>(currentLight.type));

        GLint colorID = glGetUniformLocation(m_programID, (uniformName + ".color").c_str());
        glUniform3f(colorID, currentLight.color[0], currentLight.color[1], currentLight.color[2]);

        GLint functionID = glGetUniformLocation(m_programID, (uniformName + ".function").c_str());
        glUniform3f(functionID, currentLight.function[0], currentLight.function[1], currentLight.function[2]);

        GLint posID = glGetUniformLocation(m_programID, (uniformName + ".pos").c_str());
        glUniform3f(posID, currentLight.pos[0], currentLight.pos[1], currentLight.pos[2]);

        //normalize light direction
        glm::vec3 normalizedLightDir = glm::normalize(glm::vec3(currentLight.dir));
        GLint dirID = glGetUniformLocation(m_programID, (uniformName + ".dir").c_str());
        glUniform3f(dirID, normalizedLightDir[0], normalizedLightDir[1], normalizedLightDir[2]);

        GLint penumbraID = glGetUniformLocation(m_programID, (uniformName + ".penumbra").c_str());
        glUniform1f(penumbraID, currentLight.penumbra);

        GLint angleID = glGetUniformLocation(m_programID, (uniformName + ".angle").c_str());
        glUniform1f(angleID, currentLight.angle);
    }

    GLint lightCountID = glGetUniformLocation(m_programID, "numLights");
    glUniform1i(lightCountID, lightCount);

    //send the global data on lighting coefficients to the GPU as uniforms
    GLint globalAmbientID = glGetUniformLocation(m_programID, "globalAmbient");
    glUniform1f(globalAmbientID, m_metaData.globalData.ka);

    GLint globalDiffuseID = glGetUniformLocation(m_programID, "globalDiffuse");
    glUniform1f(globalDiffuseID, m_metaData.globalData.kd);

    GLint globalSpecularID = glGetUniformLocation(m_programID, "globalSpecular");
    glUniform1f(globalSpecularID, m_metaData.globalData.ks);

    //call logic from camera.cpp to get the Projection * view matrix using current near and far plane settings
    float nearPlane = settings.nearPlane;
    float farPlane = settings.farPlane;
    m_prevNearPlane = nearPlane;
    m_prevFarPlane = farPlane;

    m_sceneWidth = size().width() * m_devicePixelRatio;
    m_sceneHeight = size().height() * m_devicePixelRatio;
    m_sceneCamera.setCameraData(m_metaData.cameraData);

    //send necessary camera data (camera pos) to the GPU to be used for lighting
    glm::vec3 cameraPos = m_sceneCamera.getCameraPos();
    GLint cameraPosID = glGetUniformLocation(m_programID, "cameraPos");
    glUniform3f(cameraPosID, cameraPos.x, cameraPos.y, cameraPos.z);

    //compute the view and projection matrix
    glm::mat4 vpMatrix = m_sceneCamera.getViewProjectionMatrix(nearPlane, farPlane, m_sceneWidth, m_sceneHeight);

    //send the projection * view matrix to the GPU as a uniform
    GLuint MatrixID = glGetUniformLocation(m_programID, "vpMatrix");
    glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &vpMatrix[0][0]);
}

//l-system CODE:
/**
 * @brief This function adds a shape to the scene's shape data
 */
void Realtime::addShape(PrimitiveType type, const glm::mat4 &ctm, const SceneMaterial &material) {
    RenderShapeData shape;
    shape.primitive.type = type;
    shape.primitive.material = material;
    shape.ctm = ctm;

    switch (type) {
        case PrimitiveType::PRIMITIVE_CYLINDER: {
            shape.tessellatedShape = std::make_unique<Cylinder>();
            break;
        }
        case PrimitiveType::PRIMITIVE_CONE: {
            shape.tessellatedShape = std::make_unique<Cone>();
            break;
        }
        case PrimitiveType::PRIMITIVE_CUBE: {
            shape.tessellatedShape = std::make_unique<Cube>();
            break;
        }
        case PrimitiveType::PRIMITIVE_SPHERE: {
            shape.tessellatedShape = std::make_unique<Sphere>();
            break;
        }
        default:
            return;
    }

    m_metaData.shapes.push_back(std::move(shape));
}

//l-system CODE:
/**
 * @brief This function parses through the shapes in the scene to search for cubes that are
 * markers where trees will be. For each of these markers, the function generates an L-system
 * and then iterates through all the branches and leaves in that L-system, generating primitive
 * geometry (cylinders and cones) according to those branches and leaves. It finally adds all of
 * those primitives to the scene's shape data to be rendered
 */
void Realtime::addTrees() {
    //defining appearance of branches
    m_barkMaterial.cAmbient  = glm::vec4(0.06f, 0.05f, 0.05f, 1.f);
    m_barkMaterial.cDiffuse  = glm::vec4(0.16f, 0.12f, 0.10f, 1.f);
    m_barkMaterial.cSpecular = glm::vec4(0.02f, 0.02f, 0.02f, 1.f);
    m_barkMaterial.shininess = 5.f;

    m_barkMaterial.textureMap.isUsed = true;
    m_barkMaterial.textureMap.filename = "bark";

    //defining appearance of leaves
    m_leafMaterial.cAmbient  = glm::vec4(0.08f, 0.05f, 0.02f, 1.f);
    m_leafMaterial.cDiffuse  = glm::vec4(0.30f, 0.20f, 0.07f, 1.f);
    m_leafMaterial.cSpecular = glm::vec4(0.f, 0.f, 0.f, 1.f);
    m_leafMaterial.shininess = 1.f;

    m_leafMaterial.textureMap.isUsed = true;
    m_leafMaterial.textureMap.filename = "leaf";

    //searching for placeholder cubes:
    std::vector<glm::mat4> anchors;
    std::vector<RenderShapeData> remainingShapes;

    for (RenderShapeData &shape : m_metaData.shapes) {
        float shininessDiff = std::fabs(shape.primitive.material.shininess - kTreeMarkerShininess);

        if (shininessDiff < 0.5f) {
            anchors.push_back(shape.ctm);
        } else {
            remainingShapes.push_back(std::move(shape));
        }
    }

    m_metaData.shapes = std::move(remainingShapes);

    //for every placeholder cube define a unique tree geometry
    for (int i = 0; i < anchors.size(); ++i) {
        //get the placeholder's ctm
        const glm::mat4 &ctm = anchors[i];

        //get the placeholder's position and height:
        glm::vec3 basePos = glm::vec3(ctm * glm::vec4(0.f, -0.5f, 0.f, 1.f));
        float height = glm::length(glm::vec3(ctm[1]));

        //get the placeholder's rotation:
        glm::mat3 rot = glm::mat3(glm::normalize(glm::vec3(ctm[0])),
                      glm::normalize(glm::vec3(ctm[1])),
                      glm::normalize(glm::vec3(ctm[2])));

        //get the tree to world space matrix
        glm::mat4 treeToWorld = glm::translate(glm::mat4(1.f), basePos) *
                                glm::mat4(rot) *
                                glm::scale(glm::mat4(1.f), glm::vec3(height));

        //define the specific params for this unique tree
        LSystemParams params = m_treeParams;
        params.seed = m_treeBaseSeed + i;

        std::mt19937 rng = std::mt19937(params.seed);
        std::uniform_real_distribution<float> jitter = std::uniform_real_distribution<float>(-0.5f, 0.5f);

        params.angle = params.angle + jitter(rng) * 15.0f;
        params.wobble = params.wobble + jitter(rng) * 6.0f;
        params.tropism = params.tropism + jitter(rng) * 0.08f;

        //produce LSystemResult given the params which gives us segments and leaves
        LSystemResult lsystemTree = lsystem::generate(params);

        //generate all actual primitive geometry for segments
        for (const Segment &seg: lsystemTree.segments) {
            PrimitiveType type;
            if (seg.isTip) {
                type = PrimitiveType::PRIMITIVE_CONE;
            } else {
                type = PrimitiveType::PRIMITIVE_CYLINDER;
            }

            addShape(type, treeToWorld * lsystem::segmentToMatrix(seg), m_barkMaterial);
        }

        //generate all actual primitive geometry for leaves
        std::uniform_real_distribution<float> roll = std::uniform_real_distribution<float>(0.f, 6.2831853f);
        for (const Leaf &l : lsystemTree.leaves) {
            glm::mat4 up, down;
            lsystem::leafMatrices(l, roll(rng), up, down);
            addShape(PrimitiveType::PRIMITIVE_CONE, treeToWorld * up,   m_leafMaterial);
            addShape(PrimitiveType::PRIMITIVE_CONE, treeToWorld * down, m_leafMaterial);
        }
    }
}


/**
 * @brief Helper function that goes through all the shapes in the scene and calls logic
 * to tessellate the shapes into vertex data
 * @return
 */
std::vector<float> Realtime::updateVertexData(){
    //gravestones:
    m_graves.clear();
    bool gravesLoaded = m_graveMeshes[0].vertexCount > 0;

    //clear any old vertex data
    m_vertexData.clear();
    m_tessellatedShapes.clear();

    //gets the current teselation params from settings
    int tessellationParam1 = settings.shapeParameter1;
    int tessellationParam2 = settings.shapeParameter2;
    m_prevTessellationParam1 = tessellationParam1;
    m_prevTessellationParam2 = tessellationParam2;

    //get all the shapes in the scene
    const std::vector<RenderShapeData>& shapes = m_metaData.shapes;

    //loop through all shapes
    for (const auto& shape : shapes) {
        // gravestones are drawn by drawGraves(), not by the shared buffer
        if (gravesLoaded && shape.primitive.material.bumpMap.isUsed) {
            m_graves.push_back({shape.ctm, shape.primitive.material});
            continue;
        }

        //get shape's vertices and normals (vertex data)
        std::vector<float> shapeVertexData = shape.tessellatedShape->getVertexData(tessellationParam1, tessellationParam2);

        //get where in the vertex buffer this shape's vertex data will start
        //divide by 6 because openGL expects things in terms of vertices not float elements
        int vertexOffset = m_vertexData.size() / 6;

        //append shape's vertex data to total vertex data
        m_vertexData.insert(
            m_vertexData.end(),
            std::make_move_iterator(shapeVertexData.begin()),
            std::make_move_iterator(shapeVertexData.end())
            );

        //get total numbers of vertices in the shape
        //divide by 6 because openGL expects things in terms of vertices not float elements
        int vertexCount = shapeVertexData.size() / 6;
        glm::mat4 shapeModelMatrix = shape.ctm;

        //populate custom struct with info that will be used in draw calls
        ShapeVertexData shapeVertexPackage{
            vertexOffset,
            vertexCount,
            shapeModelMatrix,
            shape.primitive,
            shape.primitive.material
        };

        m_tessellatedShapes.push_back(shapeVertexPackage);
    }

    return m_vertexData;
}

void Realtime::paintGL() {
    // Students: anything requiring OpenGL calls every frame should be done here
    // remember where the final image should go
    GLint outputFramebuffer;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &outputFramebuffer);

    //crepuscular and dof things:

    GLint boundFBO = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &boundFBO);


    int fboWidth  = size().width()  * m_devicePixelRatio;
    int fboHeight = size().height() * m_devicePixelRatio;

    bool useRays = settings.screenRaysEnabled && m_sceneWidth > 0;

    m_sceneFB.bind();
    glViewport(0, 0, fboWidth, fboHeight);

    glEnable(GL_DEPTH_TEST);

    //GL clear call
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    //bind vao
    glBindVertexArray(m_vao);

    //bind our shader program
    glUseProgram(m_programID);

    //getting uniform locations (these will not change)
    GLint modelMatrixID = glGetUniformLocation(m_programID, "shapeModelMatrix");
    GLint inverseTransposeModelMatrixID = glGetUniformLocation(m_programID, "inverseTransposeModelMatrix");

    GLint materialAmbientRedID = glGetUniformLocation(m_programID, "materialAmbientRed");
    GLint materialAmbientGreenID = glGetUniformLocation(m_programID, "materialAmbientGreen");
    GLint materialAmbientBlueID = glGetUniformLocation(m_programID, "materialAmbientBlue");

    GLint materialDiffuseRedID = glGetUniformLocation(m_programID, "materialDiffuseRed");
    GLint materialDiffuseGreenID = glGetUniformLocation(m_programID, "materialDiffuseGreen");
    GLint materialDiffuseBlueID = glGetUniformLocation(m_programID, "materialDiffuseBlue");

    GLint materialSpecularRedID = glGetUniformLocation(m_programID, "materialSpecularRed");
    GLint materialSpecularGreenID = glGetUniformLocation(m_programID, "materialSpecularGreen");
    GLint materialSpecularBlueID = glGetUniformLocation(m_programID, "materialSpecularBlue");

    GLint shininessID = glGetUniformLocation(m_programID, "shininess");

    //tree texture
    GLint useTextureID = glGetUniformLocation(m_programID, "useTexture");
    GLint shapeTextureID = glGetUniformLocation(m_programID, "shapeTexture");
    glUniform1i(shapeTextureID, 0);

    //loop through all the shapes
    for (auto &shape : m_tessellatedShapes) {
        //send the shape's CTM to the GPU as a uniform
        glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &shape.modelMatrix[0][0]);

        //send the inverse transpose of the shape's CTM to the GPU as a uniform
        glm::mat3 inverseTransposeModelMatrix = glm::transpose(glm::inverse(glm::mat3(shape.modelMatrix)));

        glUniformMatrix3fv(inverseTransposeModelMatrixID, 1, GL_FALSE, &inverseTransposeModelMatrix[0][0]);

        //send the shape's color, shininess, other material information to the GPU as a uniform
        glUniform1f(materialAmbientRedID, shape.material.cAmbient[0]);
        glUniform1f(materialAmbientGreenID, shape.material.cAmbient[1]);
        glUniform1f(materialAmbientBlueID, shape.material.cAmbient[2]);

        glUniform1f(materialDiffuseRedID, shape.material.cDiffuse[0]);
        glUniform1f(materialDiffuseGreenID, shape.material.cDiffuse[1]);
        glUniform1f(materialDiffuseBlueID, shape.material.cDiffuse[2]);

        glUniform1f(materialSpecularRedID, shape.material.cSpecular[0]);
        glUniform1f(materialSpecularGreenID, shape.material.cSpecular[1]);
        glUniform1f(materialSpecularBlueID, shape.material.cSpecular[2]);

        glUniform1f(shininessID, shape.material.shininess);

        if (shape.material.textureMap.isUsed) {
            glUniform1i(useTextureID, 1);
            glActiveTexture(GL_TEXTURE0);
            GLuint tex = (shape.material.textureMap.filename == "leaf") ? m_leafTexture : m_barkTexture;
            glBindTexture(GL_TEXTURE_2D, tex);
        } else {
            glUniform1i(useTextureID, 0);
        }

        //call glDrawArrays
        glDrawArrays(GL_TRIANGLES, shape.vertexOffset, shape.vertexCount);
    }

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);

    //call draw graves function
    drawGraves();

    //call draw rain function
    drawRain();

    //unbind the vao
    glBindVertexArray(0);

    //release the shader program
    glUseProgram(0);

    //call paint() methods on dof and crepuscular objects
    // call paint() methods on dof and crepuscular objects
    if (m_sceneWidth > 0) {
        // the moon is the scene's first directional light
        glm::vec3 moonDir(0.f, -1.f, 0.f), moonColor(1.f);
        for (const SceneLightData &l : m_metaData.lights) {
            if (l.type == LightType::LIGHT_DIRECTIONAL) {
                moonDir   = glm::normalize(glm::vec3(l.dir));
                moonColor = glm::vec3(l.color);
                break;
            }
        }

        glm::mat4 view = m_sceneCamera.getViewMatrix();
        glm::mat4 proj = m_sceneCamera.getPerspectiveMatrix(settings.nearPlane, settings.farPlane, fboWidth, fboHeight);
        glm::vec3 look = glm::normalize(glm::vec3(m_sceneCamera.getCameraLook()));

        auto drawSilhouettes = [this](GLuint prog) {
            GLint modelLoc = glGetUniformLocation(prog, "shapeModelMatrix");

            // 1. Draw standard tessellated shapes
            glBindVertexArray(m_vao);
            for (const auto &s : m_tessellatedShapes) {
                glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &s.modelMatrix[0][0]);
                glDrawArrays(GL_TRIANGLES, s.vertexOffset, s.vertexCount);
            }

            // 2. Draw graves so they also occlude god rays
            for (int i = 0; i < (int)m_graves.size(); ++i) {
                const ShapeMesh &mesh = m_graveMeshes[i % 3];
                if (mesh.vertexCount == 0) continue;
                glm::mat4 model = graveModelMatrix(i);
                glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &model[0][0]);
                glBindVertexArray(mesh.vao);
                glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
            }

            glBindVertexArray(0);
        };

        m_crepuscular.paint(view, proj, look, drawSilhouettes, moonDir, moonColor,
                            m_quad, this->m_sceneFB.colorTex(), this->m_finFB.self(), fboWidth, fboHeight);
    }

    glm::mat4 proj = m_sceneCamera.getPerspectiveMatrix(settings.nearPlane, settings.farPlane, fboWidth, fboHeight);
    this->m_dof.paint(proj, this->m_quad, this->m_finFB.colorTex(), this->m_sceneFB.depthTex(),
                      boundFBO, fboWidth, fboHeight);

    // DOF now writes into an offscreen buffer instead of the screen
    m_dof.paint(proj, m_quad, m_finFB.colorTex(), m_sceneFB.depthTex(),
                m_postInFB.self(), fboWidth, fboHeight);

    // give the fog the time and camera so its patches drift through the world
    FogSettings fogSettings = m_fogEffect.getSettings();
    fogSettings.time = m_totalTime;
    fogSettings.inverseView = glm::inverse(m_sceneCamera.getViewMatrix());
    fogSettings.inverseProjection = glm::inverse(proj);
    m_fogEffect.setSettings(fogSettings);

    // the post-process effects read DOF's color and the scene's depth
    FrameInfo frameInfo;
    frameInfo.depthTexture = m_sceneFB.depthTex();
    frameInfo.nearPlane = settings.nearPlane;
    frameInfo.farPlane = settings.farPlane;
    frameInfo.width = fboWidth;
    frameInfo.height = fboHeight;

    glViewport(0, 0, fboWidth, fboHeight);
    m_postProcessPipeline.run(m_postInFB.colorTex(), frameInfo, outputFramebuffer);

    static auto last = std::chrono::steady_clock::now();
    static int frames = 0;
    frames++;
    auto now = std::chrono::steady_clock::now();
    if (now - last >= std::chrono::seconds(1)) {
        std::cout << "FPS: " << frames << std::endl;
        frames = 0; last = now;
    }
}

//rain code:
/**
 * @brief This function checks if rain is enabled (via UI) and if so
 * binds the rain shader program, sends camera information and
 * and other params (e.g. time, fall speed, drop length) to the GPU to be used
 * in the vertex shader and sends the texture to the GPU to be used in the
 * fragment shader. It then renders the rain drops rendering 4 vertices of
 * the quad each time all with the same seed. It is called after
 * the rest of the scene geometry has already been rendered in paintGL()
 */
void Realtime::drawRain() {
    //if the scene has been initialized and rain enabled
    if (settings.rainEnabled && m_sceneWidth > 0) {
        glm::vec3 camPos = m_sceneCamera.getCameraPos();
        glm::mat4 vp = m_sceneCamera.getViewProjectionMatrix(
            settings.nearPlane, settings.farPlane, m_sceneWidth, m_sceneHeight);

        //use rain program
        glUseProgram(m_rainProgramID);
        glBindVertexArray(m_rainVao);

        //bind raindrop texture
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_rainTexture);

        //send texture to the GPU
        GLint textureID = glGetUniformLocation(m_rainProgramID, "rainTex");
        glUniform1i(textureID, 0);

        //send vp matrix to the GPU
        GLint vpMatID = glGetUniformLocation(m_rainProgramID, "vpMatrix");
        glUniformMatrix4fv(vpMatID, 1, GL_FALSE, &vp[0][0]);

        //send camera pos to the GPU
        GLint cameraPosID = glGetUniformLocation(m_rainProgramID, "cameraPos");
        glUniform3fv(cameraPosID, 1, &camPos[0]);

        //send time to the GPU
        GLint timeID = glGetUniformLocation(m_rainProgramID, "time");
        glUniform1f(timeID, m_totalTime);

        GLint boxID = glGetUniformLocation(m_rainProgramID, "boxSize");
        glUniform3fv(boxID, 1, &m_rainBoxSize[0]);

        GLint groundID = glGetUniformLocation(m_rainProgramID, "groundY");
        glUniform1f(groundID, m_rainGroundY);

        GLint fallSpeedID = glGetUniformLocation(m_rainProgramID, "fallSpeed");
        glUniform1f(fallSpeedID, m_rainFallSpeed);

        GLint streakLengthID = glGetUniformLocation(m_rainProgramID, "streakLength");
        glUniform1f(streakLengthID, m_rainStreakLength);

        GLint streakWidthID = glGetUniformLocation(m_rainProgramID, "streakWidth");
        glUniform1f(streakWidthID, m_rainStreakWidth);

        //specify settings for rain
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);

        glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, m_activeDrops);

        //undo settings for rain and unbind texture
        glDepthMask(GL_TRUE);
        glEnable(GL_CULL_FACE);
        glDisable(GL_BLEND);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

void Realtime::drawGraves() {
    if (m_graves.empty()) return;

    int w = size().width()  * m_devicePixelRatio;
    int h = size().height() * m_devicePixelRatio;

    glUseProgram(m_graveProgram);
    auto loc = [&](const std::string &n) { return glGetUniformLocation(m_graveProgram, n.c_str()); };

    // camera: from YOUR camera class
    glm::mat4 view = m_sceneCamera.getViewMatrix();
    glm::mat4 proj = m_sceneCamera.getPerspectiveMatrix(settings.nearPlane, settings.farPlane, w, h);
    glm::vec3 camPos = m_sceneCamera.getCameraPos();
    glUniformMatrix4fv(loc("view"), 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(loc("projection"), 1, GL_FALSE, &proj[0][0]);
    glUniform3fv(loc("cameraPos"), 1, &camPos[0]);

    // global lighting coefficients (his shader calls them ka/kd/ks)
    glUniform1f(loc("ka"), m_metaData.globalData.ka);
    glUniform1f(loc("kd"), m_metaData.globalData.kd);
    glUniform1f(loc("ks"), m_metaData.globalData.ks);

    // lights, same layout as your Phong shader
    int numLights = std::min((int)m_metaData.lights.size(), 8);
    glUniform1i(loc("numLights"), numLights);
    for (int i = 0; i < numLights; ++i) {
        const SceneLightData &l = m_metaData.lights[i];
        std::string p = "lights[" + std::to_string(i) + "].";
        int type = (l.type == LightType::LIGHT_DIRECTIONAL) ? 1 :
                       (l.type == LightType::LIGHT_SPOT) ? 2 : 0;
        glm::vec3 dir = glm::normalize(glm::vec3(l.dir));
        glUniform1i(loc(p + "type"), type);
        glUniform3f(loc(p + "color"), l.color[0], l.color[1], l.color[2]);
        glUniform3f(loc(p + "pos"), l.pos[0], l.pos[1], l.pos[2]);
        glUniform3f(loc(p + "dir"), dir.x, dir.y, dir.z);
        glUniform3f(loc(p + "function"), l.function[0], l.function[1], l.function[2]);
        glUniform1f(loc(p + "angle"), l.angle);
        glUniform1f(loc(p + "penumbra"), l.penumbra);
    }

    glUniform1i(loc("stoneTexture"), 0);
    glUniform1i(loc("stoneHeightTexture"), 1);
    glUniform1f(loc("bumpStrength"), m_bumpStrength);
    glUniform1i(loc("useObjUV"), 1);
    glUniform1i(loc("useStoneTexture"), 1);
    glUniform1i(loc("useBumpMapping"), settings.bumpEnabled ? 1 : 0);

    for (int i = 0; i < (int)m_graves.size(); ++i) {
        int variant = i % 3;
        const ShapeMesh &mesh = m_graveMeshes[variant];
        if (mesh.vertexCount == 0) continue;

        bool big = (variant == 2);                       // only Grave3 uses the big textures
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, big ? m_bigStoneTexture : m_stoneTexture);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, big ? m_bigStoneHeightTexture : m_stoneHeightTexture);

        glm::mat4 model = graveModelMatrix(i);
        glUniformMatrix4fv(loc("model"), 1, GL_FALSE, &model[0][0]);

        const SceneMaterial &m = m_graves[i].material;
        glUniform3f(loc("cAmbient"),  m.cAmbient[0],  m.cAmbient[1],  m.cAmbient[2]);
        glUniform3f(loc("cDiffuse"),  m.cDiffuse[0],  m.cDiffuse[1],  m.cDiffuse[2]);
        glUniform3f(loc("cSpecular"), m.cSpecular[0], m.cSpecular[1], m.cSpecular[2]);
        glUniform1f(loc("shininess"), m.shininess);

        glBindVertexArray(mesh.vao);
        glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
    }

    // leave texture state clean for the rain pass
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    glUseProgram(0);
}

void Realtime::resizeGL(int w, int h) {
    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Students: anything requiring OpenGL calls when the program starts should be done here

    h = std::max(h, 1);

    //resize for crepuscular and frame buffer
    w *= this->m_devicePixelRatio;
    h *= this->m_devicePixelRatio;

    this->m_sceneFB.create(w, h, GL_RGBA, Depth::Texture);
    this->m_finFB.create(w, h, GL_RGBA8, Depth::None);
    m_postInFB.create(w, h, GL_RGBA8, Depth::None);

    this->m_crepuscular.resize(w, h);

    m_postProcessPipeline.resize(w, h);
}

void Realtime::sceneChanged() {
    if (!isValid()) {
        return;
    }

    makeCurrent();

    //clear any previous data
    m_vertexData.clear();
    m_tessellatedShapes.clear();
    m_metaData = RenderData{};

    //bind the vao, vbo, and shader program
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glUseProgram(m_programID);

    initializeScene();

    //unbind vbo and vao
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    doneCurrent();

    // does camera paths for proj6, basically it defines the control points for the spline
    // start camera at position specified in the scene
    if (m_sceneWidth > 0) {
        m_cameraPath.setControlPoints({
            {0.15f, 0.62f, 6.8f},
            {-0.55f, 0.65f, 3.5f},
            {0.75f, 0.60f, 0.5f},
            {-0.30f, 0.68f, -2.3f},
            {0.90f, 0.62f, -5.5f},
            {-0.35f, 0.66f, -8.8f},
            {0.25f, 0.62f, -12.2f}});
    }

    update(); // asks for a PaintGL() call to occur
}

void Realtime::applyCamera(const glm::vec3 &pos, const glm::vec3 &look, const glm::vec3 &up) {
    makeCurrent();
    glUseProgram(m_programID);

    // new camera data: same lens settings, new pose
    SceneCameraData data = SceneCameraData{glm::vec4(pos, 1.0f),
                                           glm::vec4(look, 0.0f),
                                           glm::vec4(up, 0.0f),
                                           m_metaData.cameraData.heightAngle,
                                           m_metaData.cameraData.aperture,
                                           m_metaData.cameraData.focalLength};
    m_sceneCamera.setCameraData(data);

    // Phong specular needs the camera position
    glUniform3f(glGetUniformLocation(m_programID, "cameraPos"), pos.x, pos.y, pos.z);

    // view-projection changes whenever the pose does
    glm::mat4 vp = m_sceneCamera.getViewProjectionMatrix(settings.nearPlane, settings.farPlane,
                                                         m_sceneWidth, m_sceneHeight);
    glUniformMatrix4fv(glGetUniformLocation(m_programID, "vpMatrix"), 1, GL_FALSE, &vp[0][0]);

    glUseProgram(0);
    doneCurrent();
}

void Realtime::startCameraPath() {
    if (m_sceneWidth <= 0) {
        return;
    }        // no scene loaded yet

    m_pathTime = 0.f;                   // back to the beginning
    m_pathPlaying = true;

    // start the smoothed look direction pointing along the path (used in section 2)
    glm::vec3 p0 = m_cameraPath.getPosition(0.f);
    glm::vec3 p1 = m_cameraPath.getPosition(0.08f);
    glm::vec3 look = glm::normalize(p1 - p0);
    applyCamera(p0, look, glm::vec3(0.f, 1.f, 0.f));

    setFocus();                         // so WASD works right after clicking the button
}

void Realtime::settingsChanged() {
    if (!isValid()) {
        return;
    }

    makeCurrent();

    //rain code:
    //changing the active number of rain drops based on the rain intensity slider
    m_activeDrops = static_cast<int>(settings.rainIntensity * m_maxDrops);

    //if the tesselation params have changed:
    if (settings.shapeParameter1 != m_prevTessellationParam1 || settings.shapeParameter2 != m_prevTessellationParam2) {
        //update tessellation params
        m_prevTessellationParam1 = settings.shapeParameter1;
        m_prevTessellationParam2 = settings.shapeParameter2;

        //call updateGeometryBuffer helper function to get the new vertex data
        std::vector<GLfloat> newVertexData = updateVertexData();

        //bind the global buffer
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

        //copy the new vertex data into the buffer
        glBufferData(GL_ARRAY_BUFFER, newVertexData.size() * sizeof(GLfloat), newVertexData.data(), GL_STATIC_DRAW);

        //unbind the buffer
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    //if the near/far plane params have changed:
    if (settings.nearPlane != m_prevNearPlane || settings.farPlane != m_prevFarPlane) {
        //bind current program
        glUseProgram(m_programID);

        //update near/far plane
        m_prevNearPlane = settings.nearPlane;
        m_prevFarPlane = settings.farPlane;

        float nearPlane = settings.nearPlane;
        float farPlane = settings.farPlane;

        //recompute the view and projection matrix
        glm::mat4 vpMatrix = m_sceneCamera.getViewProjectionMatrix(nearPlane, farPlane, m_sceneWidth, m_sceneHeight);

        //send the projection * view matrix to the GPU as a uniform
        GLuint MatrixID = glGetUniformLocation(m_programID, "vpMatrix");
        glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &vpMatrix[0][0]);
    }

    m_colorGradingEffect.setPreset(static_cast<ColorGradePreset>(settings.colorGradePreset));

    updatePostProcessFromSettings();

    doneCurrent();

    update(); // asks for a PaintGL() call to occur
}

// Project 6: turns the sidebar controls into post-processing settings
void Realtime::updatePostProcessFromSettings() {
    m_fogEffect.setEnabled(settings.extraCredit1);
    FogSettings fogSettings = m_fogEffect.getSettings();
    fogSettings.fogDistance = settings.fogDistance;
    m_fogEffect.setSettings(fogSettings);

    m_depthViewEffect.setEnabled(settings.extraCredit2);
    m_invertEffect.setEnabled(settings.extraCredit3);
    m_colorGradingEffect.setEnabled(settings.colorGradePreset != 0);
}

// ================== Camera Movement!

void Realtime::keyPressEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = true;
}

void Realtime::keyReleaseEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = false;
}

void Realtime::mousePressEvent(QMouseEvent *event) {
    if (event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = true;
        m_prev_mouse_pos = glm::vec2(event->position().x(), event->position().y());
    }
}

void Realtime::mouseReleaseEvent(QMouseEvent *event) {
    if (!event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = false;
    }
}

void Realtime::mouseMoveEvent(QMouseEvent *event) {
    if (m_mouseDown) {
        int posX = event->position().x();
        int posY = event->position().y();
        int deltaX = posX - m_prev_mouse_pos.x;
        int deltaY = posY - m_prev_mouse_pos.y;
        m_prev_mouse_pos = glm::vec2(posX, posY);

        // Use deltaX and deltaY here to rotate

        //Compute new look/up vectors based on deltaX, deltaY:

        //get current look/up vectors
        glm::vec4 cameraLook = m_sceneCamera.getCameraLook();
        glm::vec4 cameraUp = m_sceneCamera.getCameraUp();

        float conversionFactor = 0.005f;
        //angle of rotation for x change
        float thetaXChange = -deltaX * conversionFactor;
        //angle of rotation for y change
        float thetaYChange = deltaY * conversionFactor;

        glm::vec3 newLook;
        glm::vec3 newUp;

        //axis of rotation for x change
        glm::vec3 axisofRotationX = glm::vec3(0.0f, 1.0f, 0.0f);
        //axis of rotation for y change
        glm::vec3 axisofRotationY = glm::normalize(glm::cross(glm::vec3(cameraLook), glm::vec3(cameraUp)));

        //call helper for computing rotation matrix with Rodrigues' formula
        glm::mat3 rotationMatrixX = getRotationMatrix(thetaXChange, axisofRotationX);
        glm::mat3 rotationMatrixY = getRotationMatrix(thetaYChange, axisofRotationY);

        //compute new look and up vector
        newLook = rotationMatrixX * rotationMatrixY * glm::vec3(cameraLook);
        newUp = rotationMatrixX * rotationMatrixY * glm::vec3(cameraUp);

        makeCurrent();
        glUseProgram(m_programID);

        //update the camera data but with the same position
        //and with the new look and up vectors:
        SceneCameraData newCameraData = SceneCameraData{glm::vec4(m_sceneCamera.getCameraPos(), 1.0f),
                                                        glm::vec4(newLook, 1.0f),
                                                        glm::vec4(newUp, 1.0f),
                                                        m_metaData.cameraData.heightAngle,
                                                        m_metaData.cameraData.aperture,
                                                        m_metaData.cameraData.focalLength};

        m_sceneCamera.setCameraData(newCameraData);

        //recompute the view and projection matrix (will have chanegd):
        glm::mat4 vpMatrix = m_sceneCamera.getViewProjectionMatrix(settings.nearPlane, settings.farPlane, m_sceneWidth, m_sceneHeight);

        //send the projection * view matrix to the GPU as a uniform
        GLuint MatrixID = glGetUniformLocation(m_programID, "vpMatrix");
        glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &vpMatrix[0][0]);

        doneCurrent();

        update(); // asks for a PaintGL() call to occur
    }
}

/**
 * @brief Helper function that uses Rodrigues' formula to compute
 * a 3D rotation matrix with an arbitrary angle and axis of rotation
 */
glm::mat3 Realtime::getRotationMatrix(float angle, glm::vec3 axis) {
    glm::mat3 I = glm::mat3(1.0f);
    glm::vec3 KfirstCol = glm::vec3(0.0f, axis.z, -axis.y);
    glm::vec3 KsecondCol = glm::vec3(-axis.z, 0.0f, axis.x);
    glm::vec3 KthirdCol = glm::vec3(axis.y, -axis.x, 0.0f);

    glm::mat3 K = glm::mat3(KfirstCol, KsecondCol, KthirdCol);

    return I + std::sin(angle) * K + (1.0f - std::cos(angle)) * K*K;
}


void Realtime::timerEvent(QTimerEvent *event) {
    int elapsedms   = m_elapsedTimer.elapsed();
    float deltaTime = elapsedms * 0.001f;
    m_elapsedTimer.restart();

    // Use deltaTime and m_keyMap here to move around

    //rain code:
    //updating the time variable
    m_totalTime = m_totalTime + deltaTime;

    //get the current camera state
    glm::vec3 cameraPos = m_sceneCamera.getCameraPos();
    glm::vec3 look = glm::normalize(glm::vec3(m_sceneCamera.getCameraLook()));
    glm::vec3 up = glm::vec3(m_sceneCamera.getCameraUp());
    glm::vec3 right = glm::normalize(glm::cross(look, up));

    //compute desired movement vector handle differently if the key was W, S, A, D
    glm::vec3 movementDir = glm::vec3(0.0f);
    if (m_keyMap[Qt::Key_W]) {
        movementDir = movementDir + look;
    }
    if (m_keyMap[Qt::Key_S]) {
        movementDir = movementDir - look;
    }
    if (m_keyMap[Qt::Key_A]) {
        movementDir = movementDir - right;
    }
    if (m_keyMap[Qt::Key_D]) {
        movementDir = movementDir + right;
    }
    if (m_keyMap[Qt::Key_Space]) {
        movementDir = movementDir + glm::vec3(0.0f, 1.0f, 0.0f);
    }
    if (m_keyMap[Qt::Key_Control]) {
        movementDir = movementDir + glm::vec3(0.0, -1.0f, 0.0f);
    }

    //if a key is being pressed and we should move
    if (glm::length(movementDir) > 0.0f) {
        movementDir = glm::normalize(movementDir);

        //compute new camera position by adding to/subtracting from the current camera pos
        //by time * desired direction
        glm::vec3 newCameraPos = cameraPos + 5.0f * deltaTime * movementDir;

        makeCurrent();
        glUseProgram(m_programID);

        //send new camera position to the GPU:
        GLint cameraPosID = glGetUniformLocation(m_programID, "cameraPos");
        glUniform3f(cameraPosID, newCameraPos.x, newCameraPos.y, newCameraPos.z);

        //set the m_sceneCamera data anew by setting m_metaData.cameraData.pos to the new position
        SceneCameraData newCameraData = SceneCameraData{glm::vec4(newCameraPos, 1.0f),
                                                        glm::vec4(look, 0.0f),
                                                        glm::vec4(up, 0.0f),
                                                        m_metaData.cameraData.heightAngle,
                                                        m_metaData.cameraData.aperture,
                                                        m_metaData.cameraData.focalLength};

        m_sceneCamera.setCameraData(newCameraData);

        //recompute the view and projection matrix (will have chanegd because of position changing)
        glm::mat4 vpMatrix = m_sceneCamera.getViewProjectionMatrix(settings.nearPlane, settings.farPlane, m_sceneWidth, m_sceneHeight);

        //send the projection * view matrix to the GPU as a uniform
        GLuint MatrixID = glGetUniformLocation(m_programID, "vpMatrix");
        glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &vpMatrix[0][0]);

        doneCurrent();
    }

    if (m_sceneWidth > 0 && m_pathPlaying) {
        m_pathTime += deltaTime * m_controls.pathSpeed;
        float t = glm::clamp(m_pathTime / m_pathDuration, 0.f, 1.f);

        glm::vec3 pos = m_cameraPath.getPosition(t);

        // face along the direction of travel: sample a little further down the path
        glm::vec3 ahead = m_cameraPath.getPosition(glm::min(t + 0.02f, 1.f));
        glm::vec3 look  = ahead - pos;
        if (glm::length(look) < 1e-4f) {
            look = glm::vec3(m_sceneCamera.getCameraLook());   // end of path: keep current facing
        }
        look = glm::normalize(look);

        applyCamera(pos, look, glm::vec3(0.f, 1.f, 0.f));

        if (t >= 1.f) m_pathPlaying = false;
    }

    update(); // asks for a PaintGL() call to occur
}

// DO NOT EDIT
void Realtime::saveViewportImage(std::string filePath) {
    // Make sure we have the right context and everything has been drawn
    makeCurrent();

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    int fixedWidth = viewport[2];
    int fixedHeight = viewport[3];

    // Create Frame Buffer
    GLuint fbo;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    // Create a color attachment texture
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, fixedWidth, fixedHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

    // Optional: Create a depth buffer if your rendering uses depth testing
    GLuint rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, fixedWidth, fixedHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbo);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Error: Framebuffer is not complete!" << std::endl;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }

    // Render to the FBO
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, fixedWidth, fixedHeight);

    // Clear and render your scene here
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    paintGL();

    // Read pixels from framebuffer
    std::vector<unsigned char> pixels(fixedWidth * fixedHeight * 3);
    glReadPixels(0, 0, fixedWidth, fixedHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // Unbind the framebuffer to return to default rendering to the screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Convert to QImage
    QImage image(pixels.data(), fixedWidth, fixedHeight, QImage::Format_RGB888);
    QImage flippedImage = image.mirrored(); // Flip the image vertically

    // Save to file using Qt
    QString qFilePath = QString::fromStdString(filePath);
    if (!flippedImage.save(qFilePath)) {
        std::cerr << "Failed to save image to " << filePath << std::endl;
    }

    // Clean up
    glDeleteTextures(1, &texture);
    glDeleteRenderbuffers(1, &rbo);
    glDeleteFramebuffers(1, &fbo);
}
