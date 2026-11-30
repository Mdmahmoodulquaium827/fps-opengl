#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera
{
public:
    Camera(glm::vec3 position = glm::vec3(0.0f, 1.8f, 0.0f), float yaw = -90.0f, float pitch = 0.0f);

    void setPosition(const glm::vec3& position) { mPosition = position; }
    const glm::vec3& getPosition() const { return mPosition; }

    void setYaw(float yaw) { mYaw = yaw; updateVectors(); }
    float getYaw() const { return mYaw; }

    void setPitch(float pitch) { mPitch = pitch; updateVectors(); }
    float getPitch() const { return mPitch; }

    void setFOV(float fov) { mFOV = fov; }
    float getFOV() const { return mFOV; }

    void setBobOffset(const glm::vec3& bob) { mBobOffset = bob; }
    void setShakeOffset(const glm::vec2& shake) { mShakeOffset = shake; }
    void setRecoilOffset(float pitchOffset, float yawOffset) { mRecoilPitch = pitchOffset; mRecoilYaw = yawOffset; updateVectors(); }

    void rotate(float deltaYaw, float deltaPitch, bool constrainPitch = true);

    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix(float aspect, float nearPlane = 0.05f, float farPlane = 150.0f) const;

    glm::vec3 getForward() const { return mFront; }
    glm::vec3 getRight() const { return mRight; }
    glm::vec3 getUp() const { return mUp; }
    glm::vec3 getEyePosition() const;

private:
    void updateVectors();

    glm::vec3 mPosition;
    glm::vec3 mBobOffset{0.0f};
    glm::vec2 mShakeOffset{0.0f};
    glm::vec3 mFront{0.0f, 0.0f, -1.0f};
    glm::vec3 mUp{0.0f, 1.0f, 0.0f};
    glm::vec3 mRight{1.0f, 0.0f, 0.0f};
    glm::vec3 mWorldUp{0.0f, 1.0f, 0.0f};

    float mYaw;
    float mPitch;
    float mRecoilPitch = 0.0f;
    float mRecoilYaw = 0.0f;
    float mFOV = 90.0f;
};
