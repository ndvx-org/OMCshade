#ifndef COMPILESHADER_HPP
#define COMPILESHADER_HPP

#include <string>
#include <fstream>
#include <glad/gl.h>

inline GLuint compileShader(const GladGLContext& gl, GLenum p_shaderType, const char* p_shaderSource)
{
    GLuint shader = gl.CreateShader(p_shaderType);
    gl.ShaderSource(shader, 1, &p_shaderSource, nullptr);
    gl.CompileShader(shader);
    if
    (!(
        [shader, &gl]() -> bool
        {
            GLint success;
            gl.GetShaderiv(shader, GL_COMPILE_STATUS, &success);
            return success != GL_FALSE;
        }()
    ))
    {
        using namespace std::string_literals;
        char log[2048];
        gl.GetShaderInfoLog(shader, sizeof(log), nullptr, log);
        gl.DeleteShader(shader);
        throw std::runtime_error("Failed to compile shared present shader: "s + log);
    }
    return shader;
};

#endif