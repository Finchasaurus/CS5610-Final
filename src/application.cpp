#include "application.h"

#include <iostream>
#include <ostream>

#include "model.h"
#include "GLFW/glfw3.h"
#include "cyMatrix.h"
#include "input.h"

Application::Application(const std::string &title, const int width, const int height) : width(width), height(height) {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        exit(EXIT_FAILURE);
    }

    window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    glfwSetWindowUserPointer(window, this);
    glfwSetFramebufferSizeCallback(window, [](GLFWwindow *window, const int w, const int h) {
        const auto app = static_cast<Application *>(glfwGetWindowUserPointer(window));
        app->on_resize(w, h);
    });

    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        exit(EXIT_FAILURE);
    }

    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        exit(EXIT_FAILURE);
    }

    init();
}

Application::~Application() {
    delete m;

    glfwDestroyWindow(window);
    glfwTerminate();
}

void Application::run() {
    while (!glfwWindowShouldClose(window)) {
        update();
        render();

        glfwPollEvents();
        glfwSwapBuffers(window);
    }
}

void Application::init() {
    std::cout << "Application Initialized" << std::endl;

    Input::init(window);

    glClearColor(1.0, 1.0, 1.0, 1.0);
    glEnable(GL_DEPTH_TEST);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    shader_manager.add("Model", {
                           .vertex = "shaders/vertex.glsl",
                           .fragment = "shaders/fragment.glsl",
                       });
    shader_manager.add("Screen", {
                           .vertex = "shaders/screen/vertex.glsl",
                           .fragment = "shaders/screen/fragment.glsl",
                       });

    shader_manager.init_all();
    palette_manager.load_palettes("resources/palettes/");
    palette_manager.upload_texture();

    on_resize(width, height);

    constexpr float quad_vertices[] = {
        -1, -1, 0, 0, 0,
        1, -1, 0, 1, 0,
        1, 1, 0, 1, 1,
        -1, 1, 0, 0, 1
    };

    constexpr unsigned int quad_indices[] = {
        0, 1, 2,
        0, 2, 3
    };

    glGenVertexArrays(1, &quad_vao);
    glBindVertexArray(quad_vao);

    glGenBuffers(1, &quad_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, quad_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad_vertices), quad_vertices, GL_STATIC_DRAW);

    glGenBuffers(1, &quad_ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quad_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(quad_indices), quad_indices, GL_STATIC_DRAW);

    // position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);

    // texcoord
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<void *>(3 * sizeof(float)));

    glBindVertexArray(0);
}

void Application::update() {
    Input::update();

    if (Input::key_down(GLFW_KEY_ESCAPE)) {
        glfwSetWindowShouldClose(window, true);
    }
    if (Input::key_down(GLFW_KEY_R)) {
        shader_manager.reload_all();
    }
    shader_manager.reload_all();

    if (Input::key_down(GLFW_KEY_SPACE, 0.25)) {
        render_enabled = !render_enabled;
    }

    if (Input::key_down(GLFW_KEY_TAB, 0.25)) {
        palette_manager.next_palette();
    }

    if (Input::key_down(GLFW_KEY_ENTER, 0.25)) {
        light_position = camera.get_position();
    }

    if (Input::key_down(GLFW_KEY_F, 0.25)) {
        is_fullscreen = !is_fullscreen;

        if (is_fullscreen) {
            glfwGetWindowPos(window, &windowed_x, &windowed_y);
            glfwGetWindowSize(window, &windowed_width, &windowed_height);

            GLFWmonitor *monitor = glfwGetPrimaryMonitor();
            const GLFWvidmode *mode = glfwGetVideoMode(monitor);

            glfwSetWindowMonitor(
                window,
                monitor,
                0, 0,
                mode->width,
                mode->height,
                mode->refreshRate
            );
        } else {
            glfwSetWindowMonitor(
                window,
                nullptr,
                windowed_x,
                windowed_y,
                windowed_width,
                windowed_height,
                0
            );
        }
    }

    if (Input::key_down(GLFW_KEY_1, 0.25)) {
        glfwSetInputMode(window, GLFW_CURSOR, is_mouse_locked ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        is_mouse_locked = !is_mouse_locked;
    }

    if (Input::key_down(GLFW_KEY_B, 0.25)) {
        use_linear = !use_linear;

        glBindTexture(GL_TEXTURE_2D, render_texture.GetTextureID());

        GLenum filter = use_linear ? GL_LINEAR : GL_NEAREST;

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    }

    const double current = glfwGetTime();
    const auto dt = static_cast<float>(current - last_time);
    last_time = current;

    camera.update(dt);
}

void Application::render() {
    //region PASS 1: Render to low-res framebuffer
    render_texture.Bind();
    glViewport(0, 0, render_width, render_height);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    auto &model_program = shader_manager.get("Model").program;
    model_program.Bind();

    const cyMatrix4f proj = cyMatrix4f::Perspective(
        45.0f * 3.14159f / 180.0f,
        static_cast<float>(render_width) / static_cast<float>(render_height),
        camera.get_near_plane(),
        camera.get_far_plane()
    );

    const cyMatrix4f view = camera.get_view_matrix();

    cyMatrix4f model;
    model.SetIdentity();

    float model_data[16];
    model.Get(model_data);
    model_program.SetUniformMatrix4("model", model_data);

    cyMatrix4f mvp = proj * view * model;

    float mvp_data[16];
    mvp.Get(mvp_data);
    model_program.SetUniformMatrix4("MVP", mvp_data);

    model_program.SetUniform("lightPos", light_position);

    const auto pos = camera.get_position();
    model_program.SetUniform("viewPos", pos.x, pos.y, pos.z);

    glEnable(GL_DEPTH_TEST);
    m->draw_triangles();
    //endregion
    //region PASS 2: Render quad to screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);

    glClear(GL_COLOR_BUFFER_BIT);

    glDisable(GL_DEPTH_TEST);

    auto &screen_program = shader_manager.get("Screen").program;
    screen_program.Bind();

    glBindVertexArray(quad_vao);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, render_texture.GetTextureID());
    screen_program.SetUniform("screenTex", 0);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, normal_texture.GetTextureID());
    screen_program.SetUniform("normalTex", 2);

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, depth_texture.GetTextureID());
    screen_program.SetUniform("depthTex", 3);

    screen_program.SetUniform("enabled", render_enabled);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, palette_manager.get_texture());

    screen_program.SetUniform("paletteTex", 1);
    screen_program.SetUniform("paletteIndex", palette_manager.get_palette_index());
    screen_program.SetUniform("paletteSize", palette_manager.get_current_palette_size());

    screen_program.SetUniform("near", camera.get_near_plane());
    screen_program.SetUniform("far", camera.get_far_plane());

    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);

    glBindVertexArray(0);
    //endregion
}

void Application::model(const std::string &path) {
    m = new Model(path);
}

void Application::on_resize(const int w, const int h) {
    width = w;
    height = h;

    if (const float aspect = static_cast<float>(width) / static_cast<float>(height); aspect >= 1.0f) {
        render_height = min_render_side_size;
        render_width = static_cast<int>(min_render_side_size * aspect);
    } else {
        render_width = min_render_side_size;
        render_height = static_cast<int>(min_render_side_size / aspect);
    }

    render_width = (render_width / 2) * 2;
    render_height = (render_height / 2) * 2;

    render_texture.Initialize(true, 3, render_width, render_height);
    normal_texture.Initialize(true, 3, render_width, render_height);
    depth_texture.Initialize(false, render_width, render_height);

    glBindFramebuffer(GL_FRAMEBUFFER, render_texture.GetID());

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, render_texture.GetTextureID(), 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, normal_texture.GetTextureID(), 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth_texture.GetTextureID(), 0);

    constexpr GLuint attachments[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2, attachments);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Application::set_min_render_side(const int side) {
    min_render_side_size = side;
    on_resize(width, height);
}
