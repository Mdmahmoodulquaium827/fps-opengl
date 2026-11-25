#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include <glm/glm.hpp>

enum class PickupType
{
    Health = 0,
    Shield = 1,
    Ammo = 2
};

class Pickup
{
public:
    Pickup(PickupType type, const glm::vec3& position);

    void update(float dt);
    void render(const Shader& shader) const;

    bool checkCollection(const glm::vec3& playerPos, float collectRadius = 1.4f) const;

    PickupType getType() const { return mType; }
    const glm::vec3& getPosition() const { return mPosition; }
    bool isCollected() const { return mCollected; }
    void markCollected() { mCollected = true; }

private:
    PickupType mType;
    glm::vec3 mPosition;
    float mRotation = 0.0f;
    float mBobTimer = 0.0f;
    bool mCollected = false;

    Mesh mMesh;
};
