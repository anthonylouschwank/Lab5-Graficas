#pragma once
#include <glm/glm.hpp>
#include <cmath>
#include <random>

// Definir M_PI si no está definido
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Función de ruido Perlin simplificado
float noise2D(float x, float y) {
    int n = static_cast<int>(x + y * 57);
    n = (n << 13) ^ n;
    return (1.0f - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0f);
}

float smoothNoise(float x, float y) {
    float corners = (noise2D(x - 1, y - 1) + noise2D(x + 1, y - 1) + 
                    noise2D(x - 1, y + 1) + noise2D(x + 1, y + 1)) / 16;
    float sides = (noise2D(x - 1, y) + noise2D(x + 1, y) + 
                  noise2D(x, y - 1) + noise2D(x, y + 1)) / 8;
    float center = noise2D(x, y) / 4;
    return corners + sides + center;
}

float fractalNoise(float x, float y, int octaves) {
    float value = 0.0f;
    float amplitude = 1.0f;
    float frequency = 1.0f;
    float maxValue = 0.0f;
    
    for (int i = 0; i < octaves; i++) {
        value += smoothNoise(x * frequency, y * frequency) * amplitude;
        maxValue += amplitude;
        amplitude *= 0.5f;
        frequency *= 2.0f;
    }
    
    return value / maxValue;
}

// Ruido Worley (Cellular noise) para cráteres
float worleyNoise(float x, float y, float z) {
    float minDist = 1000.0f;
    
    int xi = static_cast<int>(floor(x));
    int yi = static_cast<int>(floor(y));
    int zi = static_cast<int>(floor(z));
    
    for (int i = -1; i <= 1; i++) {
        for (int j = -1; j <= 1; j++) {
            for (int k = -1; k <= 1; k++) {
                int cx = xi + i;
                int cy = yi + j;
                int cz = zi + k;
                
                float px = cx + noise2D(cx, cy) * 0.5f;
                float py = cy + noise2D(cy, cz) * 0.5f;
                float pz = cz + noise2D(cz, cx) * 0.5f;
                
                float dist = sqrt(pow(x - px, 2) + pow(y - py, 2) + pow(z - pz, 2));
                minDist = std::min(minDist, dist);
            }
        }
    }
    
    return minDist;
}

float lerp(float a, float b, float t) {
    return a + t * (b - a);
}

glm::vec3 lerpColor(const glm::vec3& a, const glm::vec3& b, float t) {
    return glm::vec3(
        lerp(a.x, b.x, t),
        lerp(a.y, b.y, t),
        lerp(a.z, b.z, t)
    );
}