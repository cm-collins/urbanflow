#pragma once

#include "urbanflow/Mesh.hpp"

#include <glm/vec3.hpp>
#include <vector>

namespace urbanflow {

class Shader;

class CityScene {
  public:
    CityScene();

    void update(float deltaTime, bool paused);
    void reset();
    void render(const Shader& shader, bool showViewingBoundary) const;
    [[nodiscard]] bool horizontalGreen() const;

  private:
    struct Vehicle {
        bool horizontal;
        int direction;
        float lane;
        float position;
        float speed;
        glm::vec3 color;
        bool braking = false;
    };

    void drawBox(const Shader& shader, const glm::vec3& center, const glm::vec3& size,
                 const glm::vec3& color) const;
    void drawBuildings(const Shader& shader) const;
    void drawTrafficLights(const Shader& shader) const;
    void drawVehicles(const Shader& shader) const;
    void drawBrakeLights(const Shader& shader) const;

    Mesh cube_;
    std::vector<Vehicle> vehicles_;
    float simulationTime_ = 0.0F;
};

} // namespace urbanflow
