#include <SDL2/SDL.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <vector>
#include <memory>

#include "renderer.h"
#include "celestial_bodies.h"
#include "shaders.h"
#include "uniforms.h"

const int SCREEN_WIDTH = 1024;
const int SCREEN_HEIGHT = 768;

int main(int argc, char* argv[]) {
    // Inicializar SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL no se pudo inicializar: " << SDL_GetError() << std::endl;
        return -1;
    }
    
    SDL_Window* window = SDL_CreateWindow(
        "Sistema Solar - Shaders Complejos",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        SDL_WINDOW_SHOWN
    );
    
    SDL_Renderer* sdlRenderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    
    // Crear renderer personalizado
    Renderer renderer(sdlRenderer, SCREEN_WIDTH, SCREEN_HEIGHT);
    
    // Crear sistema solar
    std::vector<std::unique_ptr<CelestialBody>> solarSystem;
    
    // Sol (estrella)
    auto sun = std::make_unique<CelestialBody>("Sol", 50.0f, 0.0f, 0.0f, 0.2f, sunShader);
    
    // Planetas rocosos
    auto mercury = std::make_unique<CelestialBody>("Mercurio", 8.0f, 100.0f, 1.5f, 0.5f, marsShader);
    auto earth = std::make_unique<CelestialBody>("Tierra", 15.0f, 200.0f, 1.0f, 1.0f, earthLikeShader);
    auto mars = std::make_unique<CelestialBody>("Marte", 12.0f, 300.0f, 0.8f, 0.9f, marsShader);
    
    // Luna de la Tierra
    auto moon = std::make_unique<CelestialBody>("Luna", 4.0f, 25.0f, 3.0f, 0.5f, moonShader);
    earth->addSatellite(moon.get());
    
    // Gigantes gaseosos
    auto jupiter = std::make_unique<CelestialBody>("Júpiter", 35.0f, 500.0f, 0.4f, 2.0f, jupiterShader);
    auto saturn = std::make_unique<CelestialBody>("Saturno", 30.0f, 700.0f, 0.3f, 1.8f, saturnShader);
    
    // Gigantes helados
    auto neptune = std::make_unique<CelestialBody>("Neptuno", 20.0f, 900.0f, 0.2f, 1.5f, neptuneShader);
    
    // Planetas extra (bonus)
    auto oceanWorld = std::make_unique<CelestialBody>("Mundo Océanico", 18.0f, 400.0f, 0.6f, 0.8f, oceanPlanetShader);
    auto volcanicWorld = std::make_unique<CelestialBody>("Mundo Volcánico", 14.0f, 150.0f, 1.2f, 0.4f, volcanicPlanetShader);
    
    // Agregar al sistema solar
    solarSystem.push_back(std::move(sun));
    solarSystem.push_back(std::move(mercury));
    solarSystem.push_back(std::move(earth));
    solarSystem.push_back(std::move(mars));
    solarSystem.push_back(std::move(jupiter));
    solarSystem.push_back(std::move(saturn));
    solarSystem.push_back(std::move(neptune));
    solarSystem.push_back(std::move(oceanWorld));
    solarSystem.push_back(std::move(volcanicWorld));
    
    // Configurar uniforms
    Uniforms uniforms;
    uniforms.lightPos = glm::vec3(0, 0, 0);  // Sol en el centro
    
    // Configurar viewport
    uniforms.viewport = glm::mat4(
        SCREEN_WIDTH/2.0f, 0, 0, SCREEN_WIDTH/2.0f,
        0, -SCREEN_HEIGHT/2.0f, 0, SCREEN_HEIGHT/2.0f,
        0, 0, 1, 0,
        0, 0, 0, 1
    );
    
    // Variables de cámara
    float cameraDistance = 1000.0f;
    float cameraAngleX = 0.3f;
    float cameraAngleY = 0.0f;
    
    bool running = true;
    SDL_Event event;
    Uint32 lastTime = SDL_GetTicks();
    
    while (running) {
        Uint32 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;
        
        // Manejar eventos
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_KEYDOWN) {
                switch (event.key.keysym.sym) {
                    case SDLK_LEFT:
                        cameraAngleY -= 0.1f;
                        break;
                    case SDLK_RIGHT:
                        cameraAngleY += 0.1f;
                        break;
                    case SDLK_UP:
                        cameraAngleX += 0.1f;
                        break;
                    case SDLK_DOWN:
                        cameraAngleX -= 0.1f;
                        break;
                    case SDLK_w:
                        cameraDistance -= 50.0f;
                        break;
                    case SDLK_s:
                        cameraDistance += 50.0f;
                        break;
                }
            }
        }
        
        // Actualizar tiempo para animaciones
        uniforms.time = currentTime / 1000.0f;
        
        // Actualizar posición de cámara orbital
        glm::vec3 cameraPos(
            cameraDistance * sin(cameraAngleX) * cos(cameraAngleY),
            cameraDistance * cos(cameraAngleX),
            cameraDistance * sin(cameraAngleX) * sin(cameraAngleY)
        );
        
        uniforms.cameraPos = cameraPos;
        uniforms.view = glm::lookAt(
            cameraPos,
            glm::vec3(0, 0, 0),
            glm::vec3(0, 1, 0)
        );
        
        uniforms.projection = glm::perspective(
            glm::radians(45.0f),
            float(SCREEN_WIDTH) / float(SCREEN_HEIGHT),
            0.1f,
            2000.0f
        );
        
        // Actualizar cuerpos celestes
        for (auto& body : solarSystem) {
            body->update(deltaTime);
        }
        
        // Renderizar
        renderer.clear();
        
        for (auto& body : solarSystem) {
            renderer.renderCelestialBody(*body, uniforms);
        }
        
        renderer.present();
        
        SDL_Delay(16);  // ~60 FPS
    }
    
    // Limpiar
    SDL_DestroyRenderer(sdlRenderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    
    return 0;
}