#include "urbanflow/Hud.hpp"

#include "urbanflow/Shader.hpp"

#include <array>
#include <cctype>

namespace urbanflow {

namespace {

std::array<unsigned char, 7> glyph(char character) {
    switch (static_cast<char>(std::toupper(static_cast<unsigned char>(character)))) {
    case 'A': return {14, 17, 17, 31, 17, 17, 17};
    case 'B': return {30, 17, 17, 30, 17, 17, 30};
    case 'C': return {14, 17, 16, 16, 16, 17, 14};
    case 'D': return {30, 17, 17, 17, 17, 17, 30};
    case 'E': return {31, 16, 16, 30, 16, 16, 31};
    case 'F': return {31, 16, 16, 30, 16, 16, 16};
    case 'G': return {14, 17, 16, 23, 17, 17, 15};
    case 'H': return {17, 17, 17, 31, 17, 17, 17};
    case 'I': return {14, 4, 4, 4, 4, 4, 14};
    case 'J': return {7, 2, 2, 2, 18, 18, 12};
    case 'K': return {17, 18, 20, 24, 20, 18, 17};
    case 'L': return {16, 16, 16, 16, 16, 16, 31};
    case 'M': return {17, 27, 21, 21, 17, 17, 17};
    case 'N': return {17, 25, 21, 19, 17, 17, 17};
    case 'O': return {14, 17, 17, 17, 17, 17, 14};
    case 'P': return {30, 17, 17, 30, 16, 16, 16};
    case 'Q': return {14, 17, 17, 17, 21, 18, 13};
    case 'R': return {30, 17, 17, 30, 20, 18, 17};
    case 'S': return {15, 16, 16, 14, 1, 1, 30};
    case 'T': return {31, 4, 4, 4, 4, 4, 4};
    case 'U': return {17, 17, 17, 17, 17, 17, 14};
    case 'V': return {17, 17, 17, 17, 17, 10, 4};
    case 'W': return {17, 17, 17, 21, 21, 21, 10};
    case 'X': return {17, 17, 10, 4, 10, 17, 17};
    case 'Y': return {17, 17, 10, 4, 4, 4, 4};
    case 'Z': return {31, 1, 2, 4, 8, 16, 31};
    case '0': return {14, 17, 19, 21, 25, 17, 14};
    case '1': return {4, 12, 4, 4, 4, 4, 14};
    case '2': return {14, 17, 1, 2, 4, 8, 31};
    case '3': return {30, 1, 1, 14, 1, 1, 30};
    case '4': return {2, 6, 10, 18, 31, 2, 2};
    case '5': return {31, 16, 16, 30, 1, 1, 30};
    case '6': return {14, 16, 16, 30, 17, 17, 14};
    case '7': return {31, 1, 2, 4, 8, 8, 8};
    case '8': return {14, 17, 17, 14, 17, 17, 14};
    case '9': return {14, 17, 17, 15, 1, 1, 14};
    case ':': return {0, 4, 4, 0, 4, 4, 0};
    case '-': return {0, 0, 0, 31, 0, 0, 0};
    case '/': return {1, 2, 2, 4, 8, 8, 16};
    case '.': return {0, 0, 0, 0, 0, 12, 12};
    case '+': return {0, 4, 4, 31, 4, 4, 0};
    default: return {0, 0, 0, 0, 0, 0, 0};
    }
}

} // namespace

Hud::Hud() {
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(OverlayVertex), nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(OverlayVertex),
                          reinterpret_cast<void*>(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

Hud::~Hud() {
    if (vbo_ != 0) glDeleteBuffers(1, &vbo_);
    if (vao_ != 0) glDeleteVertexArrays(1, &vao_);
}

void Hud::addRect(int x, int y, int width, int height, float red, float green, float blue,
                  int screenWidth, int screenHeight) const {
    const float left = 2.0F * static_cast<float>(x) / static_cast<float>(screenWidth) - 1.0F;
    const float right = 2.0F * static_cast<float>(x + width) / static_cast<float>(screenWidth) - 1.0F;
    const float top = 1.0F - 2.0F * static_cast<float>(y) / static_cast<float>(screenHeight);
    const float bottom = 1.0F - 2.0F * static_cast<float>(y + height) / static_cast<float>(screenHeight);
    const OverlayVertex topLeft{left, top, red, green, blue};
    const OverlayVertex topRight{right, top, red, green, blue};
    const OverlayVertex bottomRight{right, bottom, red, green, blue};
    const OverlayVertex bottomLeft{left, bottom, red, green, blue};
    vertices_.insert(vertices_.end(), {topLeft, topRight, bottomRight,
                                       topLeft, bottomRight, bottomLeft});
}

void Hud::addText(int x, int y, const std::string& value, float red, float green, float blue,
                  int screenWidth, int screenHeight, int scale) const {
    int cursorX = x;
    for (const char character : value) {
        const auto rows = glyph(character);
        for (int row = 0; row < 7; ++row) {
            for (int column = 0; column < 5; ++column) {
                if ((rows[static_cast<std::size_t>(row)] & (1U << (4 - column))) != 0) {
                    addRect(cursorX + column * scale, y + row * scale, scale - 1, scale - 1,
                            red, green, blue, screenWidth, screenHeight);
                }
            }
        }
        cursorX += 6 * scale;
    }
}

void Hud::render(const Shader& shader, int width, int height, const std::string& projection,
                 const std::string& signal, bool paused, bool boundary,
                 const std::string& demoLabel) const {
    if (width <= 0 || height <= 0) return;
    vertices_.clear();

    constexpr float border = 0.12F;
    constexpr float text = 0.89F;
    constexpr float muted = 0.62F;
    addRect(15, 15, 350, 222, 0.035F, 0.075F, 0.10F, width, height);
    addRect(15, 15, 350, 2, 0.20F, 0.78F, 0.78F, width, height);
    addText(29, 29, "URBANFLOW MVP", 0.36F, 0.89F, 0.89F, width, height);
    addRect(28, 50, 324, 1, border, border, border, width, height);
    addText(29, 61, "CAMERA: " + projection, text, text, text, width, height);
    addText(29, 82, "SIGNAL: " + signal, 0.98F, 0.79F, 0.30F, width, height);
    addText(29, 103, paused ? "TRAFFIC: PAUSED" : "TRAFFIC: RUNNING",
            paused ? 1.0F : 0.45F, paused ? 0.56F : 0.88F, 0.48F, width, height);
    addText(29, 124, "BOUNDARY: " + std::string(boundary ? "ON" : "OFF"),
            boundary ? 0.30F : muted, boundary ? 0.91F : muted, boundary ? 0.96F : muted,
            width, height);
    addText(29, 145, "TOUR: " + demoLabel, text, text, text, width, height);
    addRect(28, 166, 324, 1, border, border, border, width, height);
    addText(29, 176, "DRAG ORBIT   WASD MOVE   WHEEL ZOOM", muted, muted, muted, width, height, 1);
    addText(29, 193, "O/P VIEW   SPACE PAUSE   V BOUNDS", muted, muted, muted, width, height, 1);
    addText(29, 210, "G TOUR   R RESET   ESC QUIT", muted, muted, muted, width, height, 1);

    // A small map relates the square world viewing window to the screen viewport.
    const int insetX = std::max(width - 278, 375);
    const int insetY = std::max(height - 223, 245);
    addRect(insetX, insetY, 263, 208, 0.035F, 0.075F, 0.10F, width, height);
    addRect(insetX, insetY, 263, 2, 0.20F, 0.78F, 0.78F, width, height);
    addText(insetX + 13, insetY + 13, "VIEWING WINDOW", 0.36F, 0.89F, 0.89F, width, height, 1);
    addText(insetX + 13, insetY + 29, "WORLD X/Z: -34 TO +34", text, text, text, width, height, 1);

    const int mapX = insetX + 54;
    const int mapY = insetY + 52;
    const int mapSize = 150;
    addRect(mapX, mapY, mapSize, mapSize, 0.18F, 0.31F, 0.25F, width, height);
    addRect(mapX + 66, mapY, 18, mapSize, 0.15F, 0.18F, 0.20F, width, height);
    addRect(mapX, mapY + 66, mapSize, 18, 0.15F, 0.18F, 0.20F, width, height);
    for (int stripe = 0; stripe < 4; ++stripe) {
        addRect(mapX + 69 + stripe * 4, mapY + 51, 2, 6, 0.92F, 0.86F, 0.69F, width, height);
        addRect(mapX + 69 + stripe * 4, mapY + 93, 2, 6, 0.92F, 0.86F, 0.69F, width, height);
        addRect(mapX + 51, mapY + 69 + stripe * 4, 6, 2, 0.92F, 0.86F, 0.69F, width, height);
        addRect(mapX + 93, mapY + 69 + stripe * 4, 6, 2, 0.92F, 0.86F, 0.69F, width, height);
    }
    const float boundaryColor = boundary ? 0.94F : 0.55F;
    addRect(mapX, mapY, mapSize, 2, 0.18F, boundaryColor, 0.96F, width, height);
    addRect(mapX, mapY + mapSize - 2, mapSize, 2, 0.18F, boundaryColor, 0.96F, width, height);
    addRect(mapX, mapY, 2, mapSize, 0.18F, boundaryColor, 0.96F, width, height);
    addRect(mapX + mapSize - 2, mapY, 2, mapSize, 0.18F, boundaryColor, 0.96F, width, height);
    addText(insetX + 13, insetY + 190, "WORLD MAP  TO  WINDOW VIEWPORT", muted, muted, muted, width, height, 1);

    shader.use();
    glDisable(GL_DEPTH_TEST);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices_.size() * sizeof(OverlayVertex)),
                 vertices_.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices_.size()));
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
}

} // namespace urbanflow
