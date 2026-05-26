
#include "camera.h"

#include "input.h"

Camera::Camera() {
    position = cyVec3f(-1, 0, -1);

    yaw = -90.0f;
    pitch = 0.0f;

    base_move_speed = 10.0f;
    mouse_sensitivity = 0.1f;

    near_plane = 0.1f;
    far_plane = 1000.0f;
}

cyVec3f Camera::forward() const {
    cyVec3f dir;

    dir.x = cosf(yaw * 0.0174533f) * cosf(pitch * 0.0174533f);
    dir.y = sinf(pitch * 0.0174533f);
    dir.z = sinf(yaw * 0.0174533f) * cosf(pitch * 0.0174533f);

    dir.Normalize();
    return dir;
}

cyVec3f Camera::right() const {
    const cyVec3f world_up(0, 1, 0);
    return forward().Cross(world_up).GetNormalized();
}

cyVec3f Camera::up() const {
    return right().Cross(forward()).GetNormalized();
}


void Camera::update(const float dt) {
    const cyVec3f f = forward();
    const cyVec3f r = right();
    const cyVec3f u = up();

    float move_speed = base_move_speed;

    if (Input::key_down(GLFW_KEY_LEFT_SHIFT)) {
        move_speed *= 0.15f;
    }

    if (Input::key_down(GLFW_KEY_W)) {
        position += f * move_speed * dt;
    }

    if (Input::key_down(GLFW_KEY_S)) {
        position -= f * move_speed * dt;
    }

    if (Input::key_down(GLFW_KEY_A)) {
        position -= r * move_speed * dt;
    }

    if (Input::key_down(GLFW_KEY_D)) {
        position += r * move_speed * dt;
    }

    if (Input::key_down(GLFW_KEY_E)) {
        position += u * move_speed * dt;
    }

    if (Input::key_down(GLFW_KEY_Q)) {
        position -= u * move_speed * dt;
    }

    yaw += Input::mouse_delta_x() * mouse_sensitivity;
    pitch -= Input::mouse_delta_y() * mouse_sensitivity;

    if (pitch > 89.f) {
        pitch = 89.f;
    }
    if (pitch < -89.f) {
        pitch = -89.f;
    }
}

cyMatrix4f Camera::get_view_matrix() const {
    return cyMatrix4f::View(position, position + forward(), up());
}

cyVec3f Camera::get_position() const {
    return position;
}

float Camera::get_near_plane() const {
    return near_plane;
}

float Camera::get_far_plane() const {
    return far_plane;
}
