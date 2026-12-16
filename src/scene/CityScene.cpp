#include "urbanflow/CityScene.hpp"

#include "urbanflow/Shader.hpp"

#include <array>
#include <cmath>
#include <vector>
#include <glm/gtc/matrix_transform.hpp>

namespace urbanflow {

namespace {

std::vector<Vertex> makeCubeVertices() {
    constexpr float n = -0.5F;
    constexpr float p = 0.5F;
    struct Face {
        std::array<glm::vec3, 4> corners;
        glm::vec3 normal;
    };
    const std::array<Face, 6> faces{{
        {{{{p, n, n}, {p, n, p}, {p, p, p}, {p, p, n}}}, {1, 0, 0}},
        {{{{n, n, p}, {n, n, n}, {n, p, n}, {n, p, p}}}, {-1, 0, 0}},
        {{{{n, p, n}, {p, p, n}, {p, p, p}, {n, p, p}}}, {0, 1, 0}},
        {{{{n, n, p}, {p, n, p}, {p, n, n}, {n, n, n}}}, {0, -1, 0}},
        {{{{p, n, p}, {n, n, p}, {n, p, p}, {p, p, p}}}, {0, 0, 1}},
        {{{{n, n, n}, {p, n, n}, {p, p, n}, {n, p, n}}}, {0, 0, -1}},
    }};

    std::vector<Vertex> vertices;
    vertices.reserve(36);
    for (const auto& face : faces) {
        for (const int index : {0, 1, 2, 0, 2, 3}) {
            const auto& point = face.corners[static_cast<std::size_t>(index)];
            vertices.push_back({point.x, point.y, point.z, face.normal.x, face.normal.y,
                                face.normal.z});
        }
    }
    return vertices;
}

} // namespace

CityScene::CityScene() : cube_(makeCubeVertices()) {
    reset();
}

void CityScene::reset() {
    simulationTime_ = 0.0F;
    vehicles_ = {{true, 1, -1.15F, -20.0F, 6.0F, {0.90F, 0.25F, 0.16F}},
                 {true, -1, 1.15F, 18.0F, 5.3F, {0.15F, 0.48F, 0.92F}},
                 {true, 1, -1.15F, -31.0F, 5.0F, {0.95F, 0.68F, 0.14F}},
                 {true, -1, 1.15F, 31.0F, 6.3F, {0.26F, 0.73F, 0.49F}},
                 {false, 1, 1.15F, -28.0F, 5.8F, {0.65F, 0.34F, 0.82F}},
                 {false, -1, -1.15F, 26.0F, 5.4F, {0.91F, 0.39F, 0.58F}},
                 {false, 1, 1.15F, -15.0F, 4.8F, {0.18F, 0.72F, 0.78F}},
                 {false, -1, -1.15F, 14.0F, 6.1F, {0.83F, 0.82F, 0.76F}}};
}

bool CityScene::horizontalGreen() const {
    return std::fmod(simulationTime_, 16.0F) < 8.0F;
}

void CityScene::update(float deltaTime, bool paused) {
    if (paused) {
        return;
    }

    simulationTime_ += deltaTime;
    const bool horizontalSignalGreen = horizontalGreen();
    for (auto& vehicle : vehicles_) {
        const float requestedPosition = vehicle.position + vehicle.direction * vehicle.speed * deltaTime;
        float next = requestedPosition;
        const bool green = vehicle.horizontal ? horizontalSignalGreen : !horizontalSignalGreen;
        const float stopLine = vehicle.direction > 0 ? -5.6F : 5.6F;
        const bool crossingStopLine = vehicle.direction > 0
                                          ? vehicle.position <= stopLine && next > stopLine
                                          : vehicle.position >= stopLine && next < stopLine;
        if (!green && crossingStopLine) {
            next = stopLine;
        }

        float nearestLeaderGap = 1000.0F;
        float leaderPosition = vehicle.position;
        for (const auto& other : vehicles_) {
            if (&other == &vehicle || other.horizontal != vehicle.horizontal ||
                other.direction != vehicle.direction || std::abs(other.lane - vehicle.lane) > 0.1F) {
                continue;
            }
            const float gap = static_cast<float>(vehicle.direction) * (other.position - vehicle.position);
            if (gap > 0.0F && gap < nearestLeaderGap) {
                nearestLeaderGap = gap;
                leaderPosition = other.position;
            }
        }
        if (nearestLeaderGap < 1000.0F && nearestLeaderGap <= 7.0F) {
            const float safePosition = leaderPosition - static_cast<float>(vehicle.direction) * 3.1F;
            const bool wouldCatchUp = vehicle.direction > 0 ? next > safePosition : next < safePosition;
            if (wouldCatchUp) {
                next = vehicle.direction > 0 ? std::min(next, safePosition)
                                             : std::max(next, safePosition);
            }
        }
        vehicle.braking = std::abs(next - requestedPosition) > 0.001F;
        if (vehicle.direction > 0 && next > 36.0F) {
            next = -36.0F;
        } else if (vehicle.direction < 0 && next < -36.0F) {
            next = 36.0F;
        }
        vehicle.position = next;
    }
}

void CityScene::drawBox(const Shader& shader, const glm::vec3& center, const glm::vec3& size,
                        const glm::vec3& color) const {
    glm::mat4 model(1.0F);
    model = glm::translate(model, center);
    model = glm::scale(model, size);
    shader.setMat4("model", model);
    shader.setVec3("objectColor", color);
    cube_.draw();
}

void CityScene::drawBuildings(const Shader& shader) const {
    constexpr std::array<float, 4> positions{{-25.0F, -14.0F, 14.0F, 25.0F}};
    constexpr std::array<glm::vec3, 6> colors{{
        {0.76F, 0.37F, 0.26F}, {0.83F, 0.66F, 0.39F}, {0.38F, 0.55F, 0.68F},
        {0.68F, 0.48F, 0.68F}, {0.40F, 0.65F, 0.54F}, {0.76F, 0.72F, 0.61F}}};
    int buildingIndex = 0;
    for (const float x : positions) {
        for (const float z : positions) {
            const float height = 6.0F + static_cast<float>((buildingIndex * 7) % 11);
            const glm::vec3 color = colors[static_cast<std::size_t>(buildingIndex) % colors.size()];
            drawBox(shader, {x, height * 0.5F, z}, {8.0F, height, 8.0F}, color);
            drawBox(shader, {x, height + 0.08F, z}, {8.25F, 0.16F, 8.25F},
                    {0.28F, 0.34F, 0.39F});

            // Simple lit windows on the street-facing facade.
            for (int row = 0; row < static_cast<int>(height / 2.8F); ++row) {
                for (int column = -1; column <= 1; ++column) {
                    const float windowY = 1.7F + row * 2.35F;
                    const glm::vec3 windowColor = ((row + column + buildingIndex) % 4 == 0)
                                                      ? glm::vec3(0.96F, 0.76F, 0.35F)
                                                      : glm::vec3(0.30F, 0.65F, 0.77F);
                    drawBox(shader, {x + column * 2.0F, windowY, z + 4.04F},
                            {0.9F, 1.15F, 0.08F}, windowColor);
                }
            }
            ++buildingIndex;
        }
    }
}

void CityScene::drawTrafficLights(const Shader& shader) const {
    const bool horizontalGreenNow = horizontalGreen();
    for (const float x : {-6.0F, 6.0F}) {
        for (const float z : {-6.0F, 6.0F}) {
            drawBox(shader, {x, 1.8F, z}, {0.16F, 3.6F, 0.16F}, {0.25F, 0.29F, 0.30F});
            drawBox(shader, {x, 3.1F, z}, {0.65F, 1.1F, 0.55F}, {0.12F, 0.14F, 0.15F});
            const bool horizontalIsThisSignal = (x * z) < 0.0F;
            const bool green = horizontalIsThisSignal ? horizontalGreenNow : !horizontalGreenNow;
            drawBox(shader, {x, 3.32F, z}, {0.28F, 0.27F, 0.29F},
                    green ? glm::vec3(0.22F, 0.07F, 0.06F) : glm::vec3(0.98F, 0.17F, 0.10F));
            drawBox(shader, {x, 2.88F, z}, {0.28F, 0.27F, 0.29F},
                    green ? glm::vec3(0.16F, 0.80F, 0.34F) : glm::vec3(0.08F, 0.22F, 0.11F));
        }
    }
}

void CityScene::drawVehicles(const Shader& shader) const {
    for (const auto& vehicle : vehicles_) {
        const glm::vec3 center = vehicle.horizontal ? glm::vec3(vehicle.position, 0.62F, vehicle.lane)
                                                    : glm::vec3(vehicle.lane, 0.62F, vehicle.position);
        const glm::vec3 bodySize = vehicle.horizontal ? glm::vec3(2.3F, 0.85F, 1.15F)
                                                      : glm::vec3(1.15F, 0.85F, 2.3F);
        drawBox(shader, center, bodySize, vehicle.color);
        const glm::vec3 cabinSize = vehicle.horizontal ? glm::vec3(1.15F, 0.55F, 0.92F)
                                                      : glm::vec3(0.92F, 0.55F, 1.15F);
        drawBox(shader, center + glm::vec3(0.0F, 0.63F, 0.0F), cabinSize,
                {0.62F, 0.79F, 0.84F});
    }
}

void CityScene::drawBrakeLights(const Shader& shader) const {
    for (const auto& vehicle : vehicles_) {
        const glm::vec3 center = vehicle.horizontal ? glm::vec3(vehicle.position, 0.62F, vehicle.lane)
                                                    : glm::vec3(vehicle.lane, 0.62F, vehicle.position);
        const float intensity = vehicle.braking ? 1.0F : 0.30F;
        const glm::vec3 lightColor{intensity, 0.035F, 0.025F};
        if (vehicle.horizontal) {
            const float rearX = center.x - static_cast<float>(vehicle.direction) * 1.19F;
            for (const float side : {-0.34F, 0.34F}) {
                drawBox(shader, {rearX, 0.52F, center.z + side}, {0.10F, 0.22F, 0.18F}, lightColor);
            }
        } else {
            const float rearZ = center.z - static_cast<float>(vehicle.direction) * 1.19F;
            for (const float side : {-0.34F, 0.34F}) {
                drawBox(shader, {center.x + side, 0.52F, rearZ}, {0.18F, 0.22F, 0.10F}, lightColor);
            }
        }
    }
}

void CityScene::render(const Shader& shader, bool showViewingBoundary) const {
    drawBox(shader, {0.0F, -0.18F, 0.0F}, {76.0F, 0.25F, 76.0F}, {0.26F, 0.43F, 0.34F});

    // Asphalt and sidewalks form a clear four-way intersection.
    drawBox(shader, {0.0F, -0.025F, 0.0F}, {76.0F, 0.12F, 8.4F}, {0.16F, 0.19F, 0.21F});
    drawBox(shader, {0.0F, -0.02F, 0.0F}, {8.4F, 0.13F, 76.0F}, {0.16F, 0.19F, 0.21F});
    for (const float offset : {-5.0F, 5.0F}) {
        drawBox(shader, {0.0F, 0.0F, offset}, {76.0F, 0.18F, 1.3F}, {0.67F, 0.65F, 0.56F});
        drawBox(shader, {offset, 0.0F, 0.0F}, {1.3F, 0.18F, 76.0F}, {0.67F, 0.65F, 0.56F});
    }

    // Lane markers, stop bars, and crosswalks make the road layout readable from above.
    for (int i = -17; i <= 17; ++i) {
        const float mark = static_cast<float>(i) * 2.0F;
        if (std::abs(mark) > 6.0F) {
            drawBox(shader, {mark, 0.055F, 0.0F}, {1.0F, 0.025F, 0.10F}, {0.91F, 0.86F, 0.68F});
            drawBox(shader, {0.0F, 0.055F, mark}, {0.10F, 0.025F, 1.0F}, {0.91F, 0.86F, 0.68F});
        }
    }
    for (const float side : {-1.0F, 1.0F}) {
        for (int stripe = -3; stripe <= 3; ++stripe) {
            const float across = stripe * 0.9F;
            drawBox(shader, {side * 6.7F, 0.07F, across}, {0.55F, 0.03F, 0.62F},
                    {0.88F, 0.88F, 0.82F});
            drawBox(shader, {across, 0.07F, side * 6.7F}, {0.62F, 0.03F, 0.55F},
                    {0.88F, 0.88F, 0.82F});
        }
    }
    for (const float x : {-5.3F, 5.3F}) {
        drawBox(shader, {x, 0.08F, 0.0F}, {0.18F, 0.04F, 8.2F}, {0.94F, 0.83F, 0.34F});
        drawBox(shader, {0.0F, 0.08F, x}, {8.2F, 0.04F, 0.18F}, {0.94F, 0.83F, 0.34F});
    }

    drawBuildings(shader);
    drawTrafficLights(shader);
    drawVehicles(shader);
    drawBrakeLights(shader);

    if (showViewingBoundary) {
        const glm::vec3 boundaryColor{0.16F, 0.86F, 0.91F};
        for (const float side : {-34.0F, 34.0F}) {
            drawBox(shader, {side, 0.16F, 0.0F}, {0.18F, 0.12F, 68.0F}, boundaryColor);
            drawBox(shader, {0.0F, 0.16F, side}, {68.0F, 0.12F, 0.18F}, boundaryColor);
        }
    }
}

} // namespace urbanflow
