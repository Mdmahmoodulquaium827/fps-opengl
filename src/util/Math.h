#pragma once

#include <glm/glm.hpp>
#include <algorithm>
#include <random>
#include <cmath>

namespace Math
{

inline float lerp(float a, float b, float t)
{
    return a + t * (b - a);
}

inline glm::vec3 lerp(const glm::vec3& a, const glm::vec3& b, float t)
{
    return a + t * (b - a);
}

inline float clamp(float value, float minVal, float maxVal)
{
    return std::max(minVal, std::min(maxVal, value));
}

inline float randomFloat(float minVal = 0.0f, float maxVal = 1.0f)
{
    static std::mt19937 gen(1337);
    std::uniform_real_distribution<float> dis(minVal, maxVal);
    return dis(gen);
}

inline int randomInt(int minVal, int maxVal)
{
    static std::mt19937 gen(1337);
    std::uniform_int_distribution<int> dis(minVal, maxVal);
    return dis(gen);
}

struct AABB
{
    glm::vec3 minPoint{0.0f};
    glm::vec3 maxPoint{0.0f};

    AABB() = default;
    AABB(const glm::vec3& minP, const glm::vec3& maxP) : minPoint(minP), maxPoint(maxP) {}

    bool intersects(const AABB& other) const
    {
        return (minPoint.x <= other.maxPoint.x && maxPoint.x >= other.minPoint.x) &&
               (minPoint.y <= other.maxPoint.y && maxPoint.y >= other.minPoint.y) &&
               (minPoint.z <= other.maxPoint.z && maxPoint.z >= other.minPoint.z);
    }

    bool contains(const glm::vec3& p) const
    {
        return (p.x >= minPoint.x && p.x <= maxPoint.x) &&
               (p.y >= minPoint.y && p.y <= maxPoint.y) &&
               (p.z >= minPoint.z && p.z <= maxPoint.z);
    }

    bool raycast(const glm::vec3& rayOrigin, const glm::vec3& rayDir, float& tNear, float maxDist = 1000.0f) const
    {
        float tmin = 0.0f;
        float tmax = maxDist;

        for (int i = 0; i < 3; ++i)
        {
            if (std::abs(rayDir[i]) < 1e-6f)
            {
                if (rayOrigin[i] < minPoint[i] || rayOrigin[i] > maxPoint[i])
                    return false;
            }
            else
            {
                float ood = 1.0f / rayDir[i];
                float t1 = (minPoint[i] - rayOrigin[i]) * ood;
                float t2 = (maxPoint[i] - rayOrigin[i]) * ood;
                if (t1 > t2) std::swap(t1, t2);

                tmin = std::max(tmin, t1);
                tmax = std::min(tmax, t2);

                if (tmin > tmax) return false;
            }
        }

        tNear = tmin;
        return tNear <= maxDist;
    }
};

inline bool raySphereIntersect(const glm::vec3& rayOrigin, const glm::vec3& rayDir,
                               const glm::vec3& sphereCenter, float radius, float& hitDistance)
{
    glm::vec3 oc = rayOrigin - sphereCenter;
    float b = glm::dot(oc, rayDir);
    float c = glm::dot(oc, oc) - radius * radius;
    float h = b * b - c;
    if (h < 0.0f) return false;

    h = sqrtf(h);
    float t = -b - h;
    if (t < 0.0f) t = -b + h;
    if (t < 0.0f) return false;

    hitDistance = t;
    return true;
}

} // namespace Math
