
#include "input.h"

GLFWwindow *Input::window = nullptr;

double Input::mx = 0;
double Input::my = 0;
double Input::last_mouse_x = 0;
double Input::last_mouse_y = 0;
std::unordered_map<int, double> Input::key_last_pressed;

void Input::init(GLFWwindow *w) {
    window = w;
}

bool Input::key_down(const int key, const float cooldown) {
    const double current_time = glfwGetTime();

    if (glfwGetKey(window, key) == GLFW_PRESS) {
        if (!key_last_pressed.contains(key) ||
            current_time - key_last_pressed[key] >= cooldown) {
            key_last_pressed[key] = current_time;
            return true;
        }
        return false;
    }
    return false;
}

bool Input::mouse_down(const int button) {
    return glfwGetMouseButton(window, button) == GLFW_PRESS;
}

double Input::mouse_x() { return mx; }
double Input::mouse_y() { return my; }

double Input::mouse_delta_x() { return mx - last_mouse_x; }
double Input::mouse_delta_y() { return my - last_mouse_y; }

void Input::update() {
    last_mouse_x = mx;
    last_mouse_y = my;

    glfwGetCursorPos(window, &mx, &my);
}
