#pragma once
#include <glm/glm.hpp>

struct Uniforms {
    glm::mat4 model;
    glm::mat4 view;
    glm::mat4 projection;
    glm::mat4 viewport;
    float time;  // Para animaciones
    glm::vec3 lightPos;  // Posición de la estrella/sol
    glm::vec3 cameraPos;
};

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 worldPos;  // Posición en espacio mundo
    glm::vec3 originalPos;  // Posición original sin transformar
    glm::vec2 texCoords;  // Coordenadas UV para mapping
};

struct Fragment {
    glm::vec3 position;
    glm::vec3 color;
    float z;
    float intensity;
};

struct Color {
    int r, g, b;
    Color(int red = 0, int green = 0, int blue = 0) : r(red), g(green), b(blue) {}
    Color(const glm::vec3& c) : r(c.x * 255), g(c.y * 255), b(c.z * 255) {}
};