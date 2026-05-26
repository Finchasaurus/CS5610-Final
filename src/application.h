#ifndef FINAL_APPLICATION_H
#define FINAL_APPLICATION_H
#include <string>

#include "camera.h"
#include "model.h"
#include "palette_manager.h"
#include "shader_manager.h"
#include "GLFW/glfw3.h"

class Application {
public:
    explicit Application(const std::string &title, int width = 1024, int height = 1024);

    ~Application();

    void run();

    void model(const std::string &path);

    void on_resize(int w, int h);

    void set_min_render_side(int side);

private:
    void init();

    void update();

    void render();

    GLFWwindow *window;
    int width, height;
    double last_time;

    bool render_enabled = true;
    bool is_fullscreen = false;
    int windowed_x, windowed_y, windowed_width, windowed_height;
    bool is_mouse_locked = false;
    bool use_linear = false;

    int min_render_side_size = 128;
    int render_width, render_height;
    cy::GLRenderTexture2D render_texture;
    cy::GLRenderTexture2D normal_texture;
    cy::GLRenderDepth2D depth_texture;
    GLuint quad_vao;
    GLuint quad_vbo;
    GLuint quad_ebo;

    ShaderManager shader_manager;
    PaletteManager palette_manager;
    Camera camera;
    Model *m = nullptr;

    cy::Vec3f light_position{100, 100, 100};
};


#endif //FINAL_APPLICATION_H
