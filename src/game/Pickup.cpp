#include "game/Pickup.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

Pickup::Pickup(PickupType type, const glm::vec3& position)
    : mType(type), mPosition(position)
{
    glm::vec4 color(0.0f, 0.9f, 0.85f, 1.0f); // Radianite cyan
    if (mType == PickupType::Health)
        color = glm::vec4(0.2f, 0.95f, 0.3f, 1.0f); // Bright green
    else if (mType == PickupType::Shield)
        color = glm::vec4(0.1f, 0.6f, 0.95f, 1.0f); // Bright blue
    else
        color = glm::vec4(0.95f, 0.8f, 0.1f, 1.0f); // Ammo yellow

    // Radianite crystal / capsule mesh
    mMesh = Mesh::createSphere(0.25f, 10, 10, color);
}

void Pickup::update(float dt)
{
    if (mCollected) return;

    mRotation += dt * 90.0f;
    if (mRotation >= 360.0f) mRotation -= 360.0f;

    mBobTimer += dt * 3.0f;
}

bool Pickup::checkCollection(const glm::vec3& playerPos, float collectRadius) const
{
    if (mCollected) return false;
    float dist = glm::length(playerPos - mPosition);
    return dist <= collectRadius;
}

void Pickup::render(const Shader& shader) const
{
    if (mCollected) return;

    float bob = std::sin(mBobTimer) * 0.12f;
    glm::vec3 renderPos = mPosition + glm::vec3(0.0f, 0.45f + bob, 0.0f);

    glm::mat4 model = glm::translate(glm::mat4(1.0f), renderPos);
    model = glm::rotate(model, glm::radians(mRotation), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(25.0f), glm::vec3(1.0f, 0.0f, 0.0f));

    shader.use();
    shader.setMat4("uModel", model);
    shader.setInt("uUseTexture", 0);
    shader.setFloat("uEmissive", 0.8f); // Glowing crystal

    mMesh.draw();

    shader.setFloat("uEmissive", 0.0f);
}
