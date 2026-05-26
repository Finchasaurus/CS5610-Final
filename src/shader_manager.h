

#ifndef FINAL_SHADER_MANAGER_H
#define FINAL_SHADER_MANAGER_H

#include <unordered_map>

#include <GL/glew.h>
#include "cyGL.h"

struct ShaderConfig {
    std::string vertex;
    std::string fragment;
    std::string geometry;
    std::string tess_control;
    std::string tess_eval;
};

class Shader {
public:
    cy::GLSLProgram program;
    ShaderConfig config;

    std::filesystem::file_time_type vertex_time;
    std::filesystem::file_time_type fragment_time;
    std::filesystem::file_time_type geometry_time;
    std::filesystem::file_time_type tess_control_time;
    std::filesystem::file_time_type tess_eval_time;

    bool load();

    bool reload_if_needed(const std::string &name);
};

class ShaderManager {
public:
    void add(const std::string &name, const ShaderConfig &config);

    Shader &get(const std::string &name);

    void init_all();

    void reload_all();

private:
    std::unordered_map<std::string, Shader> shaders;
};


#endif //FINAL_SHADER_MANAGER_H
