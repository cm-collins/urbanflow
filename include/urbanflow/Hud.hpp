#pragma once

#include <glad/gl.h>

#include <string>
#include <vector>

namespace urbanflow {

class Shader;

class Hud {
  public:
    Hud();
    ~Hud();

    Hud(const Hud&) = delete;
    Hud& operator=(const Hud&) = delete;

    void render(const Shader& shader, int width, int height, const std::string& projection,
                const std::string& signal, bool paused, bool boundary,
                const std::string& demoLabel) const;

  private:
    struct OverlayVertex {
        float x;
        float y;
        float red;
        float green;
        float blue;
    };

    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    mutable std::vector<OverlayVertex> vertices_;

    void addRect(int x, int y, int width, int height, float red, float green, float blue,
                 int screenWidth, int screenHeight) const;
    void addText(int x, int y, const std::string& value, float red, float green, float blue,
                 int screenWidth, int screenHeight, int scale = 2) const;
};

} // namespace urbanflow
