

#ifndef FINAL_MODEL_H
#define FINAL_MODEL_H

#include <string>
#include <vector>

#include "cyTriMesh.h"
#include "GL/glew.h"

class Model {
public:
    explicit Model(const std::string &obj_path);

    ~Model();

    void draw_points() const;

    void draw_triangles() const;

private:
    struct SubMesh {
        GLuint ebo = 0;
        std::vector<unsigned int> indices;
        GLuint diffuseTex = 0;
        GLuint specularTex = 0;
    };

    std::vector<SubMesh> submeshes;

    cy::TriMesh mesh;

    GLuint vao{}, vbo{}, ebo{}, nbo{}, tbo{};
    GLuint diffuseTex{}, specularTex{};
    std::vector<unsigned int> indices;
};


#endif //FINAL_MODEL_H
