#pragma once

#include <filesystem>
#include <glad/gl.h>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <string>

namespace urbanflow {

class Shader {
  public:
    Shader(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath);

    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const;

    void setMat4(const std::string& name, const glm::mat4& value) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;

    [[nodiscard]] GLuint id() const;

  private:
    GLuint programId_ = 0;
};

} // namespace urbanflow
