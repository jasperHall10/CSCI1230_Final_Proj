#pragma once

// proj7 load one named object from a .obj pack
// returns position (3), normal (3), UV (2) for glDrawArrays


#include <QFile>
#include <QTextStream>
#include <glm/glm.hpp>
#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

class ObjLoader {
public:
    static std::vector<float> loadObject(const QString &path, const std::string &objectName) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};

        std::vector<glm::vec3> positions, normals;
        std::vector<glm::vec2> uvs;
        std::vector<float> vertices;
        QTextStream stream(&file);
        bool selected = false;

        while (!stream.atEnd()) {
            std::string line = stream.readLine().toStdString();
            std::istringstream input(line);
            std::string type;
            input >> type;
            if (type == "o") {
                std::string name;
                input >> name;
                selected = (name == objectName);
            } else if (type == "v") {
                glm::vec3 p;
                if (input >> p.x >> p.y >> p.z) positions.push_back(p);
            } else if (type == "vn") {
                glm::vec3 n;
                if (input >> n.x >> n.y >> n.z) normals.push_back(n);
            } else if (type == "vt") {
                glm::vec2 uv;
                if (input >> uv.x >> uv.y) uvs.push_back(uv);
            } else if (type == "f" && selected) {
                struct Corner { int p, uv, n; };
                std::vector<Corner> face;
                std::string token;
                while (input >> token) {
                    std::replace(token.begin(), token.end(), '/', ' ');
                    std::istringstream indices(token);
                    Corner c{};
                    if (!(indices >> c.p >> c.uv >> c.n) || c.p <= 0 || c.uv <= 0 || c.n <= 0 ||
                        c.p > (int)positions.size() || c.uv > (int)uvs.size() || c.n > (int)normals.size()) {
                        face.clear();
                        break;
                    }
                    face.push_back(c);
                }
                // triangulate OBJ polygons using a triangle fan
                for (size_t i = 1; i + 1 < face.size(); ++i) {
                    for (Corner c : {face[0], face[i], face[i + 1]}) {
                        glm::vec3 p = positions[c.p - 1];
                        glm::vec3 n = normals[c.n - 1];
                        glm::vec2 uv = uvs[c.uv - 1];
                        vertices.insert(vertices.end(), {p.x, p.y, p.z, n.x, n.y, n.z, uv.x, uv.y});
                    }
                }
            }
        }

        if (vertices.empty()) return vertices;

        // proj7: center the selected headstone and normalize its height to 1
        glm::vec3 low(vertices[0], vertices[1], vertices[2]);
        glm::vec3 high = low;
        for (size_t i = 0; i < vertices.size(); i += 8) {
            glm::vec3 p(vertices[i], vertices[i + 1], vertices[i + 2]);
            low = glm::min(low, p);
            high = glm::max(high, p);
        }
        glm::vec3 center = (low + high) * 0.5f;
        float scale = 1.0f / std::max(high.y - low.y, 0.0001f);
        for (size_t i = 0; i < vertices.size(); i += 8) {
            vertices[i] = (vertices[i] - center.x) * scale;
            vertices[i + 1] = (vertices[i + 1] - center.y) * scale;
            vertices[i + 2] = (vertices[i + 2] - center.z) * scale;
        }
        return vertices;
    }
};
