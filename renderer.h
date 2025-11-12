#pragma once
#include <vector>
#include <SDL2/SDL.h>
#include "uniforms.h"
#include "celestial_bodies.h"

class Renderer {
private:
    SDL_Renderer* renderer;
    int width, height;
    std::vector<std::vector<float>> zBuffer;
    std::vector<std::vector<Color>> colorBuffer;
    
public:
    Renderer(SDL_Renderer* r, int w, int h) : renderer(r), width(w), height(h) {
        zBuffer.resize(height, std::vector<float>(width, std::numeric_limits<float>::infinity()));
        colorBuffer.resize(height, std::vector<Color>(width, Color(0, 0, 0)));
    }
    
    void clear() {
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                zBuffer[y][x] = std::numeric_limits<float>::infinity();
                colorBuffer[y][x] = Color(0, 0, 0);
            }
        }
    }
    
    void renderCelestialBody(CelestialBody& body, const Uniforms& uniforms) {
        // Actualizar matriz de modelo en uniforms
        Uniforms currentUniforms = uniforms;
        currentUniforms.model = body.modelMatrix;
        
        // Procesar vértices
        std::vector<Vertex> transformedVertices;
        for (auto& vertex : body.vertices) {
            Vertex transformed = vertexShader(vertex, currentUniforms);
            transformedVertices.push_back(transformed);
        }
        
        // Rasterizar triángulos
        int segments = 32;
        for (int i = 0; i < 32; i++) {
            for (int j = 0; j < segments; j++) {
                int idx1 = i * (segments + 1) + j;
                int idx2 = idx1 + 1;
                int idx3 = (i + 1) * (segments + 1) + j;
                int idx4 = idx3 + 1;
                
                if (i < 31) {
                    renderTriangle(transformedVertices[idx1], 
                                 transformedVertices[idx3], 
                                 transformedVertices[idx2],
                                 body.shader, currentUniforms);
                    
                    renderTriangle(transformedVertices[idx2], 
                                 transformedVertices[idx3], 
                                 transformedVertices[idx4],
                                 body.shader, currentUniforms);
                }
            }
        }
        
        // Renderizar satélites
        for (auto satellite : body.satellites) {
            renderCelestialBody(*satellite, uniforms);
        }
    }
    
    Vertex vertexShader(const Vertex& vertex, const Uniforms& uniforms) {
        Vertex result = vertex;
        
        glm::vec4 worldPos = uniforms.model * glm::vec4(vertex.position, 1.0f);
        glm::vec4 viewPos = uniforms.view * worldPos;
        glm::vec4 clipPos = uniforms.projection * viewPos;
        
        result.worldPos = glm::vec3(worldPos);
        result.position = glm::vec3(uniforms.viewport * clipPos);
        
        // Transformar normal
        glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(uniforms.model)));
        result.normal = glm::normalize(normalMatrix * vertex.normal);
        
        return result;
    }
    
    void renderTriangle(const Vertex& v1, const Vertex& v2, const Vertex& v3,
                        ShaderFunction shader, const Uniforms& uniforms) {
        // Calcular bounding box - CORRECCIÓN AQUÍ
        float minXf = std::min(std::min(v1.position.x, v2.position.x), v3.position.x);
        float maxXf = std::max(std::max(v1.position.x, v2.position.x), v3.position.x);
        float minYf = std::min(std::min(v1.position.y, v2.position.y), v3.position.y);
        float maxYf = std::max(std::max(v1.position.y, v2.position.y), v3.position.y);
        
        int minX = std::max(0, static_cast<int>(minXf));
        int maxX = std::min(width - 1, static_cast<int>(maxXf));
        int minY = std::max(0, static_cast<int>(minYf));
        int maxY = std::min(height - 1, static_cast<int>(maxYf));
        
        // Rasterizar
        for (int y = minY; y <= maxY; y++) {
            for (int x = minX; x <= maxX; x++) {
                // Calcular coordenadas baricéntricas
                glm::vec3 bary = calculateBarycentricCoordinates(
                    glm::vec2(x, y),
                    glm::vec2(v1.position.x, v1.position.y),
                    glm::vec2(v2.position.x, v2.position.y),
                    glm::vec2(v3.position.x, v3.position.y)
                );
                
                if (bary.x >= 0 && bary.y >= 0 && bary.z >= 0) {
                    // Interpolar vértice
                    Vertex interpolated = interpolateVertex(v1, v2, v3, bary);
                    
                    // Aplicar shader
                    Fragment frag = shader(interpolated, uniforms);
                    
                    // Z-test
                    if (frag.z < zBuffer[y][x]) {
                        zBuffer[y][x] = frag.z;
                        colorBuffer[y][x] = Color(frag.color);
                    }
                }
            }
        }
    }
    
    glm::vec3 calculateBarycentricCoordinates(const glm::vec2& p, 
                                              const glm::vec2& a, 
                                              const glm::vec2& b, 
                                              const glm::vec2& c) {
        glm::vec2 v0 = b - a;
        glm::vec2 v1 = c - a;
        glm::vec2 v2 = p - a;
        
        float d00 = glm::dot(v0, v0);
        float d01 = glm::dot(v0, v1);
        float d11 = glm::dot(v1, v1);
        float d20 = glm::dot(v2, v0);
        float d21 = glm::dot(v2, v1);
        
        float denom = d00 * d11 - d01 * d01;
        float v = (d11 * d20 - d01 * d21) / denom;
        float w = (d00 * d21 - d01 * d20) / denom;
        float u = 1.0f - v - w;
        
        return glm::vec3(u, v, w);
    }
    
    Vertex interpolateVertex(const Vertex& v1, const Vertex& v2, const Vertex& v3, 
                            const glm::vec3& bary) {
        Vertex result;
        result.position = v1.position * bary.x + v2.position * bary.y + v3.position * bary.z;
        result.normal = glm::normalize(v1.normal * bary.x + v2.normal * bary.y + v3.normal * bary.z);
        result.worldPos = v1.worldPos * bary.x + v2.worldPos * bary.y + v3.worldPos * bary.z;
        result.originalPos = v1.originalPos * bary.x + v2.originalPos * bary.y + v3.originalPos * bary.z;
        result.texCoords = v1.texCoords * bary.x + v2.texCoords * bary.y + v3.texCoords * bary.z;
        return result;
    }
    
    void present() {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                Color& c = colorBuffer[y][x];
                SDL_SetRenderDrawColor(renderer, 
                    std::min(255, c.r), 
                    std::min(255, c.g), 
                    std::min(255, c.b), 
                    255);
                SDL_RenderDrawPoint(renderer, x, y);
            }
        }
        
        SDL_RenderPresent(renderer);
    }
};