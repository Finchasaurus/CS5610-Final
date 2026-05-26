#include "model.h"

#include <filesystem>
#include <stdexcept>

#include "lodepng.h"

GLuint load_texture(const std::filesystem::path &path) {
    std::vector<unsigned char> image;
    unsigned w, h;

    if (const unsigned error = lodepng::decode(image, w, h, path.string()); error != 0) {
        std::cerr << "Texture load failed: " << path << std::endl;
        std::cerr << lodepng_error_text(error) << std::endl;
        return 0;
    }

    GLuint tex;

    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                 w, h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE,
                 image.data());

    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    return tex;
}

Model::Model(const std::string &obj_path) {
    if (!mesh.LoadFromFileObj(obj_path.c_str())) {
        throw std::runtime_error("Failed to load model");
    }

    mesh.ComputeNormals();

    std::vector<cyVec3f> positions;
    std::vector<cyVec3f> normals;
    std::vector<cyVec2f> texcoords;

    positions.reserve(mesh.NF() * 3);
    normals.reserve(mesh.NF() * 3);
    texcoords.reserve(mesh.NF() * 3);

    for (unsigned int i = 0; i < mesh.NF(); i++) {
        const auto &[fv] = mesh.F(i);
        const auto &[fn] = mesh.FN(i);
        const auto &[ft] = mesh.FT(i);

        for (int j = 0; j < 3; j++) {
            positions.push_back(mesh.V(fv[j]));
            normals.push_back(mesh.VN(fn[j]));

            if (mesh.HasTextureVertices()) {
                cyVec3f uv = mesh.VT(ft[j]);
                texcoords.emplace_back(uv.x, 1 - uv.y);
            }
        }
    }

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glBufferData(GL_ARRAY_BUFFER,
                 positions.size() * sizeof(cyVec3f),
                 positions.data(),
                 GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

    glGenBuffers(1, &nbo);
    glBindBuffer(GL_ARRAY_BUFFER, nbo);

    glBufferData(GL_ARRAY_BUFFER,
                 normals.size() * sizeof(cyVec3f),
                 normals.data(),
                 GL_STATIC_DRAW);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

    if (!texcoords.empty()) {
        glGenBuffers(1, &tbo);
        glBindBuffer(GL_ARRAY_BUFFER, tbo);

        glBufferData(GL_ARRAY_BUFFER,
                     texcoords.size() * sizeof(cyVec2f),
                     texcoords.data(),
                     GL_STATIC_DRAW);

        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
    }

    glBindVertexArray(0);

    const auto base = std::filesystem::path(obj_path).parent_path();

    for (unsigned int m = 0; m < mesh.NM(); m++) {
        SubMesh sub;

        const int first_face = mesh.GetMaterialFirstFace(m);
        const int face_count = mesh.GetMaterialFaceCount(m);

        for (int f = 0; f < face_count; f++) {
            const int face_id = first_face + f;

            sub.indices.push_back(face_id * 3 + 0);
            sub.indices.push_back(face_id * 3 + 1);
            sub.indices.push_back(face_id * 3 + 2);
        }

        const auto &mat = mesh.M(m);

        if (mat.map_Kd.data)
            sub.diffuseTex = load_texture(base / mat.map_Kd.data);

        if (mat.map_Ks.data)
            sub.specularTex = load_texture(base / mat.map_Ks.data);

        glGenBuffers(1, &sub.ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sub.ebo);

        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     sub.indices.size() * sizeof(unsigned int),
                     sub.indices.data(),
                     GL_STATIC_DRAW);

        submeshes.push_back(sub);
    }
}

Model::~Model() {
    mesh.Clear();

    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &nbo);

    if (tbo) {
        glDeleteBuffers(1, &tbo);
    }

    for (auto &sub: submeshes) {
        glDeleteBuffers(1, &sub.ebo);

        if (sub.diffuseTex) {
            glDeleteTextures(1, &sub.diffuseTex);
        }

        if (sub.specularTex) {
            glDeleteTextures(1, &sub.specularTex);
        }
    }

    glDeleteVertexArrays(1, &vao);
}

void Model::draw_points() const {
    glBindVertexArray(vao);

    for (const auto &sub: submeshes) {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sub.ebo);

        glDrawElements(GL_POINTS,
                       sub.indices.size(),
                       GL_UNSIGNED_INT,
                       nullptr);
    }

    glBindVertexArray(0);
}

void Model::draw_triangles() const {
    glBindVertexArray(vao);

    for (const auto &sub: submeshes) {
        if (sub.diffuseTex) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, sub.diffuseTex);
        }

        if (sub.specularTex) {
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, sub.specularTex);
        }

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sub.ebo);

        glDrawElements(GL_TRIANGLES,
                       sub.indices.size(),
                       GL_UNSIGNED_INT,
                       nullptr);
    }

    glBindVertexArray(0);
}
