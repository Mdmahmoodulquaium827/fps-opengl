#include "core/Camera.h"
#include <algorithm>
#include <cmath>

Camera::Camera(glm::vec3 position, float yaw, float pitch)
    : mPosition(position), mYaw(yaw), mPitch(pitch)
{
    updateVectors();
}

void Camera::rotate(float deltaYaw, float deltaPitch, bool constrainPitch)
{
    mYaw += deltaYaw;
    mPitch += deltaPitch;

    if (constrainPitch)
    {
        mPitch = std::clamp(mPitch, -89.0f, 89.0f);
    }

    updateVectors();
}

void Camera::updateVectors()
{
    float totalPitch = std::clamp(mPitch + mRecoilPitch, -89.0f, 89.0f);
    float totalYaw = mYaw + mRecoilYaw;

    glm::vec3 front;
    front.x = cosf(glm::radians(totalYaw)) * cosf(glm::radians(totalPitch));
    front.y = sinf(glm::radians(totalPitch));
    front.z = sinf(glm::radians(totalYaw)) * cosf(glm::radians(totalPitch));
    mFront = glm::normalize(front);

    mRight = glm::normalize(glm::cross(mFront, mWorldUp));
    mUp = glm::normalize(glm::cross(mRight, mFront));
}

glm::vec3 Camera::getEyePosition() const
{
    return mPosition + mRight * (mBobOffset.x + mShakeOffset.x) + mWorldUp * (mBobOffset.y + mShakeOffset.y);
}

glm::mat4 Camera::getViewMatrix() const
{
    glm::vec3 eye = getEyePosition();
    return glm::lookAt(eye, eye + mFront, mUp);
}

glm::mat4 Camera::getProjectionMatrix(float aspect, float nearPlane, float farPlane) const
{
    return glm::perspective(glm::radians(mFOV), aspect, nearPlane, farPlane);
}
