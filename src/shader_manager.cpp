
#include "shader_manager.h"

bool Shader::load() {
    const bool success = program.BuildFiles(
        config.vertex.c_str(),
        config.fragment.c_str(),
        config.geometry.empty() ? nullptr : config.geometry.c_str(),
        config.tess_control.empty() ? nullptr : config.tess_control.c_str(),
        config.tess_eval.empty() ? nullptr : config.tess_eval.c_str()
    );

    if (!success) {
        return false;
    }

    auto update_time = [](const std::string &path, auto &time) {
        if (!path.empty()) {
            time = std::filesystem::last_write_time(path);
        }
    };

    update_time(config.vertex, vertex_time);
    update_time(config.fragment, fragment_time);
    update_time(config.geometry, geometry_time);
    update_time(config.tess_control, tess_control_time);
    update_time(config.tess_eval, tess_eval_time);

    return true;
}

bool Shader::reload_if_needed(const std::string &name) {
    bool changed = false;

    auto check = [&](const std::string &path, auto time) {
        if (path.empty()) return false;

        auto current = std::filesystem::last_write_time(path);
        if (current != time) {
            time = current;
            return true;
        }
        return false;
    };

    if (check(config.vertex, vertex_time)) changed = true;
    if (check(config.fragment, fragment_time)) changed = true;
    if (check(config.geometry, geometry_time)) changed = true;
    if (check(config.tess_control, tess_control_time)) changed = true;
    if (check(config.tess_eval, tess_eval_time)) changed = true;

    if (changed) {
        if (load()) {
            std::cout << "Reloaded shader: " << name << std::endl;
        } else {
            std::cout << "Failed to reload shader: " << name << std::endl;
        }
    }

    return changed;
}

void ShaderManager::add(const std::string &name, const ShaderConfig &config) {
    Shader shader;
    shader.config = config;
    shaders.emplace(name, shader);
}

Shader &ShaderManager::get(const std::string &name) {
    return shaders.at(name);
}

void ShaderManager::init_all() {
    for (auto &[name, shader]: shaders) {
        if (!shader.load()) {
            std::cout << "Failed to load shader: " << name << std::endl;
        }
    }
}

void ShaderManager::reload_all() {
    for (auto &[name, shader]: shaders) {
        shader.reload_if_needed(name);
    }
}
