
#ifndef FINAL_CAMERA_H
#define FINAL_CAMERA_H
#include "cyMatrix.h"


class Camera {
public:
    Camera();

    void update(float dt);

    cyMatrix4f get_view_matrix() const;

    cyVec3f get_position() const;

    float get_near_plane() const;

    float get_far_plane() const;

private:
    cyVec3f position;

    float yaw;
    float pitch;

    float base_move_speed;
    float mouse_sensitivity;

    float near_plane;
    float far_plane;

    cyVec3f forward() const;

    cyVec3f right() const;

    cyVec3f up() const;
};


#endif //FINAL_CAMERA_H
