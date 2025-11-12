#pragma once
#include "uniforms.h"
#include "math_utils.h"
#include <functional>
#include <cmath>

using ShaderFunction = std::function<Fragment(Vertex&, const Uniforms&)>;

// ============== ESTRELLA/SOL (4+ capas) ==============
Fragment sunShader(Vertex& vertex, const Uniforms& uniforms) {
    glm::vec3 color(0.0f);
    float time = uniforms.time;
    
    // Normalizar posición para coordenadas esféricas
    glm::vec3 norm = glm::normalize(vertex.originalPos);
    float theta = atan2(norm.z, norm.x);
    float phi = acos(norm.y);
    
    // CAPA 1: Color base del sol (amarillo-naranja)
    glm::vec3 baseColor(1.0f, 0.8f, 0.2f);
    
    // CAPA 2: Manchas solares usando ruido fractal
    float sunspots = fractalNoise(theta * 10 + time * 0.1f, phi * 10, 3);
    sunspots = pow(sunspots, 2.0f);
    glm::vec3 spotColor = glm::vec3(0.8f, 0.4f, 0.1f) * sunspots;
    
    // CAPA 3: Prominencias solares (erupciones)
    float prominence = sin(theta * 20 + time * 2) * cos(phi * 15 - time * 1.5f);
    prominence = glm::clamp(prominence * prominence, 0.0f, 1.0f);
    glm::vec3 prominenceColor = glm::vec3(1.0f, 0.3f, 0.1f) * prominence;
    
    // CAPA 4: Corona solar (glow exterior)
    float corona = 1.0f - glm::clamp(length(vertex.originalPos) / 1.2f, 0.0f, 1.0f);
    corona = pow(corona, 3.0f);
    glm::vec3 coronaColor = glm::vec3(1.0f, 1.0f, 0.5f) * corona;
    
    // CAPA 5: Pulsación de energía
    float pulse = sin(time * 3.0f) * 0.1f + 0.9f;
    
    // Combinar todas las capas
    color = baseColor * pulse + spotColor * 0.3f + prominenceColor * 0.4f + coronaColor * 0.2f;
    
    // Efecto de emisión de luz (siempre brillante)
    float emission = 1.5f;
    color *= emission;
    
    // Clamp para evitar overflow
    color = glm::clamp(color, 0.0f, 1.0f);
    
    return Fragment{vertex.position, color, vertex.position.z, 1.0f};
}

// ============== PLANETA ROCOSO TIPO TIERRA (4+ capas) ==============
Fragment earthLikeShader(Vertex& vertex, const Uniforms& uniforms) {
    glm::vec3 color(0.0f);
    
    glm::vec3 norm = glm::normalize(vertex.originalPos);
    float theta = atan2(norm.z, norm.x);
    float phi = acos(norm.y);
    
    // CAPA 1: Continentes vs Océanos
    float continentNoise = fractalNoise(theta * 8, phi * 8, 4);
    bool isLand = continentNoise > 0.3f;
    
    glm::vec3 oceanColor = glm::vec3(0.1f, 0.3f, 0.7f);
    glm::vec3 landColor = glm::vec3(0.3f, 0.5f, 0.2f);
    glm::vec3 baseColor = isLand ? landColor : oceanColor;
    
    // CAPA 2: Elevación y montañas
    if (isLand) {
        float elevation = fractalNoise(theta * 20, phi * 20, 3);
        if (elevation > 0.6f) {
            // Montañas
            baseColor = glm::vec3(0.5f, 0.4f, 0.3f);
            if (elevation > 0.8f) {
                // Picos nevados
                baseColor = glm::vec3(0.9f, 0.9f, 0.95f);
            }
        } else if (elevation < 0.2f) {
            // Desiertos
            baseColor = glm::vec3(0.8f, 0.7f, 0.4f);
        }
    }
    
    // CAPA 3: Nubes atmosféricas
    float cloudNoise = fractalNoise(theta * 15 + uniforms.time * 0.05f, phi * 15, 2);
    if (cloudNoise > 0.5f) {
        float cloudOpacity = (cloudNoise - 0.5f) * 2.0f;
        baseColor = lerpColor(baseColor, glm::vec3(1.0f, 1.0f, 1.0f), cloudOpacity * 0.6f);
    }
    
    // CAPA 4: Casquetes polares
    float polarCap = abs(norm.y);
    if (polarCap > 0.85f) {
        float iceFactor = (polarCap - 0.85f) / 0.15f;
        baseColor = lerpColor(baseColor, glm::vec3(0.95f, 0.95f, 1.0f), iceFactor);
    }
    
    // CAPA 5: Iluminación realista
    glm::vec3 lightDir = glm::normalize(uniforms.lightPos - vertex.worldPos);
    float diffuse = glm::max(glm::dot(vertex.normal, lightDir), 0.0f);
    
    // Atmósfera (scattering)
    float atmosphere = 1.0f - glm::dot(norm, glm::normalize(uniforms.cameraPos - vertex.worldPos));
    atmosphere = pow(atmosphere, 2.0f);
    glm::vec3 atmosphereColor = glm::vec3(0.5f, 0.7f, 1.0f) * atmosphere * 0.3f;
    
    color = baseColor * (diffuse * 0.7f + 0.3f) + atmosphereColor;
    
    return Fragment{vertex.position, color, vertex.position.z, 1.0f};
}

// ============== PLANETA ROCOSO TIPO MARTE (4+ capas) ==============
Fragment marsShader(Vertex& vertex, const Uniforms& uniforms) {
    glm::vec3 color(0.0f);
    
    glm::vec3 norm = glm::normalize(vertex.originalPos);
    float theta = atan2(norm.z, norm.x);
    float phi = acos(norm.y);
    
    // CAPA 1: Color base marciano
    glm::vec3 baseColor = glm::vec3(0.8f, 0.4f, 0.2f);
    
    // CAPA 2: Variaciones del terreno
    float terrainNoise = fractalNoise(theta * 12, phi * 12, 4);
    if (terrainNoise > 0.6f) {
        // Regiones más oscuras (basalto)
        baseColor = glm::vec3(0.4f, 0.2f, 0.1f);
    } else if (terrainNoise < 0.3f) {
        // Regiones más claras (óxido de hierro)
        baseColor = glm::vec3(0.9f, 0.5f, 0.3f);
    }
    
    // CAPA 3: Cráteres de impacto
    float craterNoise = worleyNoise(theta * 30, phi * 30, 0);
    if (craterNoise < 0.3f) {
        baseColor *= 0.6f;  // Centro del cráter más oscuro
    } else if (craterNoise < 0.4f) {
        baseColor *= 1.2f;  // Borde del cráter más claro
    }
    
    // CAPA 4: Casquetes polares de CO2
    if (abs(norm.y) > 0.9f) {
        float polarFactor = (abs(norm.y) - 0.9f) / 0.1f;
        baseColor = lerpColor(baseColor, glm::vec3(0.9f, 0.9f, 0.85f), polarFactor);
    }
    
    // CAPA 5: Tormentas de polvo
    float dustStorm = sin(theta * 5 + uniforms.time * 0.3f) * cos(phi * 3);
    dustStorm = glm::clamp(dustStorm * dustStorm, 0.0f, 1.0f);
    glm::vec3 dustColor = glm::vec3(0.7f, 0.5f, 0.3f) * dustStorm * 0.3f;
    
    // Iluminación
    glm::vec3 lightDir = glm::normalize(uniforms.lightPos - vertex.worldPos);
    float diffuse = glm::max(glm::dot(vertex.normal, lightDir), 0.0f);
    
    color = (baseColor + dustColor) * (diffuse * 0.8f + 0.2f);
    
    return Fragment{vertex.position, color, vertex.position.z, 1.0f};
}

// ============== GIGANTE GASEOSO TIPO JÚPITER (4+ capas) ==============
Fragment jupiterShader(Vertex& vertex, const Uniforms& uniforms) {
    glm::vec3 color(0.0f);
    float time = uniforms.time;
    
    glm::vec3 norm = glm::normalize(vertex.originalPos);
    float latitude = norm.y;  // -1 a 1
    float longitude = atan2(norm.z, norm.x);
    
    // CAPA 1: Bandas principales
    float bandFrequency = 12.0f;
    float band = sin(latitude * bandFrequency + sin(longitude * 2 + time * 0.1f) * 0.5f);
    
    glm::vec3 band1Color = glm::vec3(0.9f, 0.8f, 0.6f);  // Bandas claras
    glm::vec3 band2Color = glm::vec3(0.7f, 0.5f, 0.3f);  // Bandas oscuras
    glm::vec3 bandColor = lerpColor(band1Color, band2Color, (band + 1.0f) * 0.5f);
    
    // CAPA 2: Turbulencias en las bandas
    float turbulence = fractalNoise(
        longitude * 20 + time * 0.05f, 
        latitude * 30 + sin(time * 0.1f) * 2, 
        3
    );
    bandColor *= (0.8f + turbulence * 0.4f);
    
    // CAPA 3: La Gran Mancha Roja
    float spotLat = -0.3f;
    float spotLon = sin(time * 0.02f) * 0.5f;  // Rotación lenta
    float distToSpot = length(glm::vec2(
        latitude - spotLat,
        (longitude - spotLon) * cos(spotLat)  // Corrección por latitud
    ));
    
    if (distToSpot < 0.2f) {
        float spotIntensity = 1.0f - (distToSpot / 0.2f);
        spotIntensity = pow(spotIntensity, 2.0f);
        
        // Vórtice interno de la mancha
        float vortex = sin(distToSpot * 30 - time * 2) * cos(longitude * 10 + time);
        glm::vec3 spotColor = glm::vec3(0.8f, 0.3f, 0.2f) * (1.0f + vortex * 0.3f);
        
        bandColor = lerpColor(bandColor, spotColor, spotIntensity);
    }
    
    // CAPA 4: Pequeñas tormentas
    float stormNoise = worleyNoise(longitude * 40, latitude * 40, time * 0.1f);
    if (stormNoise < 0.2f) {
        glm::vec3 stormColor = glm::vec3(1.0f, 0.9f, 0.8f);
        bandColor = lerpColor(bandColor, stormColor, 1.0f - stormNoise * 5.0f);
    }
    
    // CAPA 5: Variaciones de profundidad atmosférica
    float depth = fractalNoise(longitude * 15, latitude * 10, 2);
    bandColor *= (0.9f + depth * 0.2f);
    
    // Iluminación
    glm::vec3 lightDir = glm::normalize(uniforms.lightPos - vertex.worldPos);
    float diffuse = glm::max(glm::dot(vertex.normal, lightDir), 0.0f);
    
    color = bandColor * (diffuse * 0.7f + 0.3f);
    
    return Fragment{vertex.position, color, vertex.position.z, 1.0f};
}

// ============== GIGANTE GASEOSO TIPO SATURNO (4+ capas) ==============
Fragment saturnShader(Vertex& vertex, const Uniforms& uniforms) {
    glm::vec3 color(0.0f);
    
    glm::vec3 norm = glm::normalize(vertex.originalPos);
    float latitude = norm.y;
    float longitude = atan2(norm.z, norm.x);
    
    // CAPA 1: Bandas más suaves que Júpiter
    float bandFrequency = 8.0f;
    float band = sin(latitude * bandFrequency);
    
    glm::vec3 band1Color = glm::vec3(0.9f, 0.85f, 0.7f);
    glm::vec3 band2Color = glm::vec3(0.8f, 0.75f, 0.6f);
    glm::vec3 bandColor = lerpColor(band1Color, band2Color, (band + 1.0f) * 0.5f);
    
    // CAPA 2: Tormenta hexagonal en el polo norte
    if (latitude > 0.8f) {
        float hexAngle = atan2(norm.z, norm.x) * 3.0f / M_PI;
        float hexPattern = cos(hexAngle * 6.0f);
        if (hexPattern > 0.5f) {
            bandColor = glm::vec3(0.6f, 0.7f, 0.8f);
        }
    }
    
    // CAPA 3: Sutiles variaciones atmosféricas
    float atmosphericVariation = fractalNoise(longitude * 25, latitude * 20, 2);
    bandColor *= (0.95f + atmosphericVariation * 0.1f);
    
    // CAPA 4: Vórtices menores
    float vortexNoise = sin(longitude * 30 + uniforms.time * 0.3f) * 
                        cos(latitude * 25 - uniforms.time * 0.2f);
    if (vortexNoise > 0.7f) {
        glm::vec3 vortexColor = glm::vec3(0.95f, 0.9f, 0.85f);
        bandColor = lerpColor(bandColor, vortexColor, (vortexNoise - 0.7f) * 3.0f);
    }
    
    // Iluminación
    glm::vec3 lightDir = glm::normalize(uniforms.lightPos - vertex.worldPos);
    float diffuse = glm::max(glm::dot(vertex.normal, lightDir), 0.0f);
    
    color = bandColor * (diffuse * 0.8f + 0.2f);
    
    return Fragment{vertex.position, color, vertex.position.z, 1.0f};
}

// ============== GIGANTE HELADO TIPO NEPTUNO (4+ capas) ==============
Fragment neptuneShader(Vertex& vertex, const Uniforms& uniforms) {
    glm::vec3 color(0.0f);
    float time = uniforms.time;
    
    glm::vec3 norm = glm::normalize(vertex.originalPos);
    float latitude = norm.y;
    float longitude = atan2(norm.z, norm.x);
    
    // CAPA 1: Color base azul profundo
    glm::vec3 baseColor = glm::vec3(0.1f, 0.3f, 0.7f);
    
    // CAPA 2: Bandas sutiles
    float bands = sin(latitude * 6.0f + sin(longitude * 3) * 0.3f);
    baseColor *= (0.9f + bands * 0.15f);
    
    // CAPA 3: Gran Mancha Oscura
    float spotLat = 0.2f;
    float spotLon = sin(time * 0.03f) * 0.3f;
    float distToSpot = length(glm::vec2(latitude - spotLat, (longitude - spotLon) * cos(spotLat)));
    
    if (distToSpot < 0.15f) {
        float spotIntensity = 1.0f - (distToSpot / 0.15f);
        glm::vec3 darkSpotColor = glm::vec3(0.05f, 0.1f, 0.3f);
        baseColor = lerpColor(baseColor, darkSpotColor, spotIntensity * 0.7f);
    }
    
    // CAPA 4: Nubes de metano brillantes
    float methaneCloud = fractalNoise(
        longitude * 30 + time * 0.1f,
        latitude * 25,
        2
    );
    if (methaneCloud > 0.6f) {
        glm::vec3 cloudColor = glm::vec3(0.8f, 0.85f, 0.95f);
        baseColor = lerpColor(baseColor, cloudColor, (methaneCloud - 0.6f) * 2.5f);
    }
    
    // CAPA 5: Vientos supersónicos (efecto de rayas)
    float windStreaks = sin(longitude * 50 + latitude * 10 + time * 2.0f);
    windStreaks = pow(abs(windStreaks), 3.0f);
    baseColor *= (1.0f + windStreaks * 0.1f);
    
    // Iluminación
    glm::vec3 lightDir = glm::normalize(uniforms.lightPos - vertex.worldPos);
    float diffuse = glm::max(glm::dot(vertex.normal, lightDir), 0.0f);
    
    color = baseColor * (diffuse * 0.6f + 0.4f);
    
    return Fragment{vertex.position, color, vertex.position.z, 1.0f};
}

// ============== LUNA (3-4 capas) ==============
Fragment moonShader(Vertex& vertex, const Uniforms& uniforms) {
    glm::vec3 color(0.0f);
    
    glm::vec3 norm = glm::normalize(vertex.originalPos);
    float theta = atan2(norm.z, norm.x);
    float phi = acos(norm.y);
    
    // CAPA 1: Color base lunar
    glm::vec3 baseColor = glm::vec3(0.7f, 0.7f, 0.65f);
    
    // CAPA 2: Mares lunares (regiones oscuras de basalto)
    float mareNoise = fractalNoise(theta * 5, phi * 5, 2);
    if (mareNoise < 0.3f) {
        baseColor = glm::vec3(0.3f, 0.3f, 0.35f);
    }
    
    // CAPA 3: Cráteres de impacto
    float craterNoise = worleyNoise(theta * 25, phi * 25, 0);
    if (craterNoise < 0.25f) {
        // Centro del cráter
        baseColor *= 0.5f;
    } else if (craterNoise < 0.35f) {
        // Borde elevado del cráter
        baseColor *= 1.3f;
    }
    
    // CAPA 4: Pequeños detalles y polvo
    float detailNoise = fractalNoise(theta * 50, phi * 50, 3);
    baseColor *= (0.9f + detailNoise * 0.2f);
    
    // Iluminación
    glm::vec3 lightDir = glm::normalize(uniforms.lightPos - vertex.worldPos);
    float diffuse = glm::max(glm::dot(vertex.normal, lightDir), 0.0f);
    
    // Sin atmósfera, contraste más fuerte
    color = baseColor * diffuse;
    
    return Fragment{vertex.position, color, vertex.position.z, 1.0f};
}

// ============== PLANETA OCÉANICO (4+ capas) - BONUS ==============
Fragment oceanPlanetShader(Vertex& vertex, const Uniforms& uniforms) {
    glm::vec3 color(0.0f);
    float time = uniforms.time;
    
    glm::vec3 norm = glm::normalize(vertex.originalPos);
    float theta = atan2(norm.z, norm.x);
    float phi = acos(norm.y);
    
    // CAPA 1: Agua base
    glm::vec3 deepWater = glm::vec3(0.0f, 0.1f, 0.3f);
    glm::vec3 shallowWater = glm::vec3(0.1f, 0.4f, 0.6f);
    
    // CAPA 2: Olas y corrientes
    float wave1 = sin(theta * 20 + time * 1.5f) * cos(phi * 15 - time);
    float wave2 = sin(theta * 35 - time * 2.0f) * sin(phi * 25 + time * 1.2f);
    float waves = (wave1 + wave2) * 0.5f;
    
    glm::vec3 waterColor = lerpColor(deepWater, shallowWater, (waves + 1.0f) * 0.5f);
    
    // CAPA 3: Bioluminiscencia
    float bioNoise = fractalNoise(theta * 40 + time * 0.3f, phi * 40, 2);
    if (bioNoise > 0.7f) {
        glm::vec3 bioColor = glm::vec3(0.2f, 0.8f, 1.0f);
        waterColor += bioColor * (bioNoise - 0.7f) * 2.0f;
    }
    
    // CAPA 4: Tormentas y espuma
    float stormNoise = sin(theta * 10 + time * 0.5f) * cos(phi * 8 - time * 0.3f);
    if (stormNoise > 0.6f) {
        glm::vec3 foamColor = glm::vec3(0.8f, 0.9f, 0.95f);
        waterColor = lerpColor(waterColor, foamColor, (stormNoise - 0.6f) * 2.0f);
    }
    
    // CAPA 5: Reflexión especular del agua
    glm::vec3 lightDir = glm::normalize(uniforms.lightPos - vertex.worldPos);
    glm::vec3 viewDir = glm::normalize(uniforms.cameraPos - vertex.worldPos);
    glm::vec3 halfwayDir = glm::normalize(lightDir + viewDir);
    float specular = pow(glm::max(glm::dot(vertex.normal, halfwayDir), 0.0f), 32.0f);
    
    // Iluminación
    float diffuse = glm::max(glm::dot(vertex.normal, lightDir), 0.0f);
    
    color = waterColor * (diffuse * 0.6f + 0.4f) + glm::vec3(1.0f) * specular * 0.5f;
    
    return Fragment{vertex.position, color, vertex.position.z, 1.0f};
}

// ============== PLANETA VOLCÁNICO (4+ capas) - BONUS ==============
Fragment volcanicPlanetShader(Vertex& vertex, const Uniforms& uniforms) {
    glm::vec3 color(0.0f);
    float time = uniforms.time;
    
    glm::vec3 norm = glm::normalize(vertex.originalPos);
    float theta = atan2(norm.z, norm.x);
    float phi = acos(norm.y);
    
    // CAPA 1: Roca base
    glm::vec3 baseRock = glm::vec3(0.2f, 0.15f, 0.1f);
    
    // CAPA 2: Flujos de lava
    float lavaFlow = fractalNoise(theta * 15 + time * 0.1f, phi * 15, 3);
    glm::vec3 rockColor = baseRock;
    
    if (lavaFlow > 0.5f) {
        // Lava activa
        float lavaIntensity = (lavaFlow - 0.5f) * 2.0f;
        float pulse = sin(time * 5.0f + lavaFlow * 10.0f) * 0.3f + 0.7f;
        glm::vec3 lavaColor = glm::vec3(1.0f, 0.3f, 0.0f) * pulse;
        rockColor = lerpColor(baseRock, lavaColor, lavaIntensity);
    }
    
    // CAPA 3: Cráteres volcánicos
    float craterNoise = worleyNoise(theta * 20, phi * 20, 0);
    if (craterNoise < 0.3f) {
        // Centro del volcán - más brillante
        float heat = 1.0f - (craterNoise / 0.3f);
        glm::vec3 hotColor = glm::vec3(1.0f, 0.5f, 0.1f);
        rockColor = lerpColor(rockColor, hotColor, heat * 0.7f);
    }
    
    // CAPA 4: Ceniza volcánica
    float ashNoise = fractalNoise(theta * 50, phi * 50, 2);
    if (ashNoise > 0.6f) {
        glm::vec3 ashColor = glm::vec3(0.3f, 0.3f, 0.3f);
        rockColor = lerpColor(rockColor, ashColor, (ashNoise - 0.6f) * 2.0f);
    }
    
    // CAPA 5: Emisión de calor
    float heatEmission = pow(lavaFlow, 2.0f) * 0.5f;
    
    // Iluminación
    glm::vec3 lightDir = glm::normalize(uniforms.lightPos - vertex.worldPos);
    float diffuse = glm::max(glm::dot(vertex.normal, lightDir), 0.0f);
    
    color = rockColor * (diffuse * 0.5f + 0.5f + heatEmission);
    
    return Fragment{vertex.position, color, vertex.position.z, 1.0f};
}