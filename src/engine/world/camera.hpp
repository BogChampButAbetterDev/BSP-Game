#pragma once
#include <iostream>
#include <algorithm>

#include "engine/core/input.hpp"
#include "engine/math/vectors.hpp"

#include "globals/globals.hpp"
#include "globals/math_utils.hpp"

class Camera
{
public:
    Camera() {}
    explicit Camera(Vector3 pos);

    ~Camera();

    Vector3 toCamSpace(Vector3 p) const;
    Vector2 projectCamSpace(Vector3 c) const;

    Vector2 projectPoint(Vector3 point) const { return projectCamSpace(toCamSpace(point)); }
    float viewDepth(Vector3 point) const { return toCamSpace(point).z; }

    Vector3 camToWorldDir(Vector3 c) const;

    Vector3 computeMove(float delta);
    void move(float delta);

    Vector3 getPos() const { return m_pos; }
    void setPos(Vector3 pos) { m_pos = pos; m_pos.y += m_eyeHeight; }

    float getNear() const { return m_near; }
    float getYaw() const { return m_yaw; }

    float getCosYaw() const { return std::cos(deg2rad(m_yaw)); } // radians
    float getSinYaw() const { return std::sin(deg2rad(m_yaw)); } // radians

    float getCosPitch() const { return std::cos(deg2rad(m_pitch)); } // radians
    float getSinPitch() const { return std::sin(deg2rad(m_pitch)); } // radians

    Vector3 getLookDir() const { return camToWorldDir({0, 0, 1}); }

    float getEyeHeight() const { return m_eyeHeight; }

    float getFocal() const { return (float)m_focalLen; }
    Vector3 getForward() const { return m_forward; }
    //float getHorizon() const { return HALF_HT - tanf(deg2rad(m_pitch)) * m_focalLen; }

    Input in;

public:
    Vector3 m_direction;
    Vector3 m_pos;
    Vector3 m_up = {0, 1, 0};
    Vector3 m_forward = {0, 0, 1};
    Vector3 m_right;

    float m_pitch = 0.0f;
    float m_yaw = 0.0f;

    int m_speed = 15;
    float m_rotSpeed = 100.0f;

private:
    float m_eyeHeight = 2.3f;

    int m_focalLen = HALF_WID;
    float m_near = 0.1f;
};
