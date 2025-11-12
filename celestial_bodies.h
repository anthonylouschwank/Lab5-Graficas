#pragma once
#include <vector>
#include <cmath>
#include "uniforms.h"
#include "shaders.h"

class CelestialBody {
public:
    std::vector<Vertex> vertices;
    glm::mat4 modelMatrix;
    ShaderFunction shader;
    std::string name;
    float radius;
    float orbitRadius;
    float orbitSpeed;
    float rotationSpeed;
    float currentOrbitAngle;
    float currentRotationAngle;
    
    // Para lunas
    CelestialBody* parent = nullptr;
    std::vector<CelestialBody*> satellites;
    
    CelestialBody(const std::string& n, float r, float orbitR, float orbitS, float rotS, ShaderFunction s)
        : name(n), radius(r), orbitRadius(orbitR), orbitSpeed(orbitS), 
          rotationSpeed(rotS), shader(s), currentOrbitAngle(0), currentRotationAngle(0) {
        modelMatrix = glm::mat4(1.0f);
        generateSphere(32, 32);  // Alta resolución para mejores shaders
    }
    
    void generateSphere(int segments, int rings) {
        vertices.clear();
        
        for (int i = 0; i <= rings; i++) {
            float phi = M_PI * float(i) / float(rings);
            
            for (int j = 0; j <= segments; j++) {
                float theta = 2.0f * M_PI * float(j) / float(segments);
                
                float x = sin(phi) * cos(theta);
                float y = cos(phi);
                float z = sin(phi) * sin(theta);
                
                Vertex v;
                v.position = glm::vec3(x, y, z) * radius;
                v.normal = glm::vec3(x, y, z);
                v.originalPos = v.position;
                v.texCoords = glm::vec2(float(j) / segments, float(i) / rings);
                
                vertices.push_back(v);
            }
        }
    }
    
    void update(float deltaTime) {
        // Actualizar órbita
        currentOrbitAngle += orbitSpeed * deltaTime;
        
        // Actualizar rotación
        currentRotationAngle += rotationSpeed * deltaTime;
        
        // Calcular matriz de transformación
        glm::mat4 translation = glm::mat4(1.0f);
        glm::mat4 rotation = glm::mat4(1.0f);
        glm::mat4 scale = glm::scale(glm::mat4(1.0f), glm::vec3(radius));
        
        // Si tiene padre (es una luna), orbitar alrededor del padre
        if (parent != nullptr) {
            glm::vec3 parentPos = glm::vec3(
                parent->orbitRadius * cos(parent->currentOrbitAngle),
                0,
                parent->orbitRadius * sin(parent->currentOrbitAngle)
            );
            
            translation = glm::translate(glm::mat4(1.0f), parentPos);
        }
        
        // Posición orbital propia
        glm::vec3 orbitPos(
            orbitRadius * cos(currentOrbitAngle),
            0,
            orbitRadius * sin(currentOrbitAngle)
        );
        
        translation = glm::translate(translation, orbitPos);
        rotation = glm::rotate(rotation, currentRotationAngle, glm::vec3(0, 1, 0));
        
        modelMatrix = translation * rotation * scale;
        
        // Actualizar satélites
        for (auto satellite : satellites) {
            satellite->update(deltaTime);
        }
    }
    
    void addSatellite(CelestialBody* satellite) {
        satellites.push_back(satellite);
        satellite->parent = this;
    }
};