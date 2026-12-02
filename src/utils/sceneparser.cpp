#include "sceneparser.h"
#include "scenefilereader.h"
#include <glm/gtx/transform.hpp>

#include "shapes/cone.h"
#include "shapes/cube.h"
#include "shapes/sphere.h"
#include "shapes/cylinder.h"

#include <chrono>
#include <iostream>

bool SceneParser::parse(std::string filepath, RenderData &renderData) {
    ScenefileReader fileReader = ScenefileReader(filepath);
    bool success = fileReader.readJSON();
    if (!success) {
        return false;
    }

    //populate renderData with global data, lights, and camera data
    renderData.globalData = fileReader.getGlobalData();
    renderData.cameraData = fileReader.getCameraData();

    SceneNode* root = fileReader.getRootNode();
    renderData.shapes.clear();

    //call traversal helper
    glm::mat4 identityMat = glm::mat4(1.0f);
    return traverse(root, identityMat, renderData);

    return true;
}

/**
 * @brief Helper method that recursively traverses the scene graph
 * @param node
 * @param ctm
 * @param renderData
 * @return
 */
bool SceneParser::traverse(SceneNode * node, glm::mat4 ctm, RenderData& renderData) {
    //base case: if node is null: return true
    if (node == nullptr) {
        return true;
    }

    //update the ctm with all the transformations stored in the node
    for (int i = 0; i < node->transformations.size(); ++i) {
        if (node->transformations[i]->type == TransformationType::TRANSFORMATION_TRANSLATE) {
            glm::mat4 translateMatrix = glm::translate(node->transformations[i]->translate);
            ctm = ctm * translateMatrix;
        }
        if (node->transformations[i]->type == TransformationType::TRANSFORMATION_ROTATE) {
            glm::mat4 rotateMatrix = glm::rotate(node->transformations[i]->angle, node->transformations[i]->rotate);
            ctm = ctm * rotateMatrix;
        }
        if (node->transformations[i]->type == TransformationType::TRANSFORMATION_SCALE) {
            glm::mat4 scaleMatrix = glm::scale(node->transformations[i]->scale);
            ctm = ctm * scaleMatrix;
        }
        if (node->transformations[i]->type == TransformationType::TRANSFORMATION_MATRIX) {
            ctm = ctm * node->transformations[i]->matrix;
        }
    }

    // for all the node's primitives create a RenderShapeData with that primitive and
    //the current ctm and append it to renderData.shapes
    for (auto prim : node->primitives) {
        RenderShapeData shape = RenderShapeData();
        shape.primitive = *prim;
        shape.ctm = ctm;

        //adding underlying implicit shapes to each RenderShape data
        if (shape.primitive.type == PrimitiveType::PRIMITIVE_CUBE) {
            shape.tessellatedShape = std::make_unique<Cube>();
        }
        if (shape.primitive.type == PrimitiveType::PRIMITIVE_SPHERE) {
            shape.tessellatedShape = std::make_unique<Sphere>();
        }
        if (shape.primitive.type == PrimitiveType::PRIMITIVE_CONE) {
            shape.tessellatedShape = std::make_unique<Cone>();
        }
        if (shape.primitive.type == PrimitiveType::PRIMITIVE_CYLINDER) {
            shape.tessellatedShape = std::make_unique<Cylinder>();
        }
        renderData.shapes.push_back(std::move(shape));
    }

    //for all the node's lights, create a SceneLightData and append it to renderData.lights
    for (auto light : node->lights) {
        SceneLightData lightData = SceneLightData();
        lightData.color = light->color;
        lightData.function = light->function;
        lightData.type = light->type;

        //if the light is a point
        if (light->type == LightType::LIGHT_POINT) {
            lightData.pos = ctm * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
        }

        //if the light is a direction
        if (light->type == LightType::LIGHT_DIRECTIONAL) {
            lightData.dir = light->dir;
            //transforming direction
            lightData.dir = ctm * lightData.dir;
        }

        //if the light is a spot light
        if (light->type == LightType::LIGHT_SPOT) {
            lightData.pos = ctm * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
            lightData.dir = light->dir;

            lightData.angle = light->angle;
            lightData.penumbra = light->penumbra;

            //transforming direction
            lightData.dir = ctm * lightData.dir;
        }

        renderData.lights.push_back(lightData);
    }

    //iterate through all children
    for (auto child : node->children) {
        traverse(child, ctm, renderData);
    }

    return true;
}