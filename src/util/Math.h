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

inline std::mt19937& rng()
{
    static std::mt19937 gen(std::random_device{}());
    return gen;
}

inline float randomFloat(float minVal = 0.0f, float maxVal = 1.0f)
{
    std::uniform_real_distribution<float> dis(minVal, maxVal);
    return dis(rng());
}

inline int randomInt(int minVal, int maxVal)
{
    std::uniform_int_distribution<int> dis(minVal, maxVal);
    return dis(rng());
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

    bool raycast(const glm::vec3& rayOrigin, const glm::vec3& rayDir, float& tNear,
                 float maxDist = 1000.0f, glm::vec3* outNormal = nullptr) const
    {
        float tmin = 0.0f;
        float tmax = maxDist;
        glm::vec3 hitNorm(0.0f, 1.0f, 0.0f);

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
                float sign = -1.0f;
                if (t1 > t2)
                {
                    std::swap(t1, t2);
                    sign = 1.0f;
                }

                if (t1 > tmin)
                {
                    tmin = t1;
                    hitNorm = glm::vec3(0.0f);
                    hitNorm[i] = sign;
                }
                tmax = std::min(tmax, t2);

                if (tmin > tmax) return false;
            }
        }

        tNear = tmin;
        if (outNormal) *outNormal = hitNorm;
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

    h = std::sqrt(h);
    float t = -b - h;
    if (t < 0.0f) t = -b + h;
    if (t < 0.0f) return false;

    hitDistance = t;
    return true;
}

// Finite vertical cylinder [basePos.y, basePos.y + height] with given XZ radius
inline bool rayCylinderIntersect(const glm::vec3& rayOrigin, const glm::vec3& rayDir,
                                 const glm::vec3& basePos, float radius, float height,
                                 float maxDist, float& outDist, glm::vec3& outNormal)
{
    float ox = rayOrigin.x - basePos.x;
    float oz = rayOrigin.z - basePos.z;
    float dx = rayDir.x;
    float dz = rayDir.z;

    float bestT = maxDist + 1.0f;
    glm::vec3 bestNorm(0.0f, 1.0f, 0.0f);
    bool hit = false;

    // Curved side surface
    float a = dx * dx + dz * dz;
    if (a > 1e-6f)
    {
        float b = 2.0f * (ox * dx + oz * dz);
        float c = ox * ox + oz * oz - radius * radius;
        float disc = b * b - 4.0f * a * c;
        if (disc >= 0.0f)
        {
            float sqrtDisc = std::sqrt(disc);
            float tCandidates[2] = {(-b - sqrtDisc) / (2.0f * a), (-b + sqrtDisc) / (2.0f * a)};
            for (float t : tCandidates)
            {
                if (t >= 0.0f && t <= maxDist && t < bestT)
                {
                    float hitY = rayOrigin.y + rayDir.y * t;
                    if (hitY >= basePos.y && hitY <= basePos.y + height)
                    {
                        bestT = t;
                        glm::vec3 p = rayOrigin + rayDir * t;
                        bestNorm = glm::normalize(glm::vec3(p.x - basePos.x, 0.0f, p.z - basePos.z));
                        hit = true;
                    }
                }
            }
        }
    }

    // Top cap
    if (std::abs(rayDir.y) > 1e-6f)
    {
        float topY = basePos.y + height;
        float tCap = (topY - rayOrigin.y) / rayDir.y;
        if (tCap >= 0.0f && tCap <= maxDist && tCap < bestT)
        {
            float hx = ox + dx * tCap;
            float hz = oz + dz * tCap;
            if (hx * hx + hz * hz <= radius * radius)
            {
                bestT = tCap;
                bestNorm = glm::vec3(0.0f, rayDir.y < 0.0f ? 1.0f : -1.0f, 0.0f);
                hit = true;
            }
        }
    }

    if (hit)
    {
        outDist = bestT;
        outNormal = bestNorm;
    }
    return hit;
}

} // namespace Math
