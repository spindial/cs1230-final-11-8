#include "sceneparser.h"
#include "scenefilereader.h"
#include <glm/gtx/transform.hpp>

#include <chrono>
#include <iostream>

bool SceneParser::parse(std::string filepath, RenderData &renderData) {
    ScenefileReader fileReader = ScenefileReader(filepath);
    bool success = fileReader.readJSON();
    if (!success) {
        return false;
    }

    renderData.shapes.clear();
    renderData.lights.clear();

    renderData.globalData = fileReader.getGlobalData();
    renderData.cameraData = fileReader.getCameraData();

    SceneNode* root = fileReader.getRootNode();
    toRenderData(root, glm::mat4(1.0f), renderData);
    return true;
}

void SceneParser::toRenderData(SceneNode* node, glm::mat4 ctm, RenderData& renderData) {
    if (!node->transformations.empty()) {
        // node is a pointer towards the SceneNode, we need to access its information but not to edit it
        for (int i = 0; i < node->transformations.size(); i++) {
            SceneTransformation* t = node->transformations[i];
            switch (t->type) {
            case TransformationType::TRANSFORMATION_MATRIX:
                ctm = ctm * t->matrix;
                break;
            case TransformationType::TRANSFORMATION_TRANSLATE:
                ctm = ctm * glm::translate(t->translate);
                break;
            case TransformationType::TRANSFORMATION_ROTATE:
                ctm = ctm * glm::rotate(t->angle, t->rotate);
                break;
            case TransformationType::TRANSFORMATION_SCALE:
                ctm = ctm * glm::scale(t->scale);
                break;
            }
        }
    }
    for (ScenePrimitive* p : node->primitives) {
        if (!p->meshfile.empty()) {
            renderData.meshes.push_back(p->meshfile);
        }
        renderData.shapes.push_back(RenderShapeData{*p, ctm});
    }
    for (SceneLight* l : node->lights) {
        glm::vec4 dir(0);
        glm::vec4 pos(0);

        if (l->type == LightType::LIGHT_POINT) {
            pos = ctm * glm::vec4(0, 0, 0, 1);
            dir = glm::vec4(0);
        } else if (l->type == LightType::LIGHT_DIRECTIONAL) {
            dir = glm::normalize(glm::vec4(glm::vec3(l->dir), 0));
            pos = glm::vec4(0);
        } else if (l->type == LightType::LIGHT_SPOT) {
            dir = glm::normalize(glm::vec4(glm::vec3(l->dir), 0));
            pos = ctm * glm::vec4(0, 0, 0, 1);
        }
        renderData.lights.push_back(SceneLightData{l->id, l->type, l->color, l->function, pos, dir, l->penumbra, l->angle});
    }
    for (SceneNode* child : node->children) {
        SceneParser::toRenderData(child, ctm, renderData);
    }
}
