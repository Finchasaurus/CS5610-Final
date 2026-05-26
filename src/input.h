
#ifndef FINAL_INPUT_H
#define FINAL_INPUT_H
#include <unordered_map>

#include "GLFW/glfw3.h"


class Input {
public:
    static void init(GLFWwindow *w);

    static bool key_down(int key, float cooldown = 0);

    static bool mouse_down(int button);

    static double mouse_x();

    static double mouse_y();

    static double mouse_delta_x();

    static double mouse_delta_y();

    static void update();

private:
    static GLFWwindow *window;

    static double mx, my;
    static double last_mouse_x, last_mouse_y;

    static std::unordered_map<int, double> key_last_pressed;
};


#endif //FINAL_INPUT_H
