#ifndef RENDERER_HPP
#define RENDERER_HPP

#include <array>
#include <stdexcept>
#include <span>
#include <optional>
#include <map>
#include <string>
#include <filesystem>
#include <fstream>
#include <variant>

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "../util/flatten.hpp"
#include "shaderutil.hpp"
#include "../world/example_world.hpp"

class Renderer
{
    public:
        class ShaderPack
        {
            private:
                const std::variant<std::string, std::string_view> vertexShaderSource;
                const std::variant<std::string, std::string_view> fragmentShaderSource;
            public:
                constexpr ShaderPack(const std::string& p_vertexShaderSource, const std::string& p_fragmentShaderSource)
                    : vertexShaderSource(p_vertexShaderSource), fragmentShaderSource(p_fragmentShaderSource) {};

                constexpr ShaderPack(const std::string_view& p_vertexShaderSource, const std::string_view& p_fragmentShaderSource)
                    : vertexShaderSource(p_vertexShaderSource), fragmentShaderSource(p_fragmentShaderSource) {};
                
                static ShaderPack read(const std::filesystem::path& p_vertexShaderPath, const std::filesystem::path& p_fragmentShaderPath)
                {
                    std::ifstream vertexShaderFile(p_vertexShaderPath);
                    std::ifstream fragmentShaderFile(p_fragmentShaderPath);

                    if(!vertexShaderFile.is_open())
                        throw std::runtime_error("Failed to open vertex shader file: " + p_vertexShaderPath.string());
                    if(!fragmentShaderFile.is_open())
                        throw std::runtime_error("Failed to open fragment shader file: " + p_fragmentShaderPath.string());

                    std::string vertexShaderSource((std::istreambuf_iterator<char>(vertexShaderFile)), std::istreambuf_iterator<char>());
                    std::string fragmentShaderSource((std::istreambuf_iterator<char>(fragmentShaderFile)), std::istreambuf_iterator<char>());
                    
                    vertexShaderFile.close();
                    fragmentShaderFile.close();

                    return ShaderPack(vertexShaderSource, fragmentShaderSource);
                }
                constexpr GLuint build(const GladGLContext& gl) const
                {
                    // Compile shaders and link shader program
                    GLuint vertexShader = compileShader(gl, GL_VERTEX_SHADER, vs().data());
                    GLuint fragmentShader = compileShader(gl, GL_FRAGMENT_SHADER, fs().data());

                    GLuint shaderProgram = gl.CreateProgram();
                    gl.AttachShader(shaderProgram, vertexShader);
                    gl.AttachShader(shaderProgram, fragmentShader);
                    gl.LinkProgram(shaderProgram);

                    gl.DeleteShader(vertexShader);
                    gl.DeleteShader(fragmentShader);

                    if
                    (!(
                        [&shaderProgram, &gl]() -> bool
                        {
                            GLint success;
                            gl.GetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
                            return success != GL_FALSE;
                        }()
                    ))
                    {
                        using namespace std::string_literals;
                        char log[2048];
                        gl.GetProgramInfoLog(shaderProgram, sizeof(log), nullptr, log);
                        gl.DeleteProgram(shaderProgram);
                        throw std::runtime_error("Failed to link shared present shader: "s + log);
                    }

                    return shaderProgram;
                }
                constexpr std::string_view vs() const noexcept
                {
                    if(std::holds_alternative<std::string>(vertexShaderSource))
                        return std::get<std::string>(vertexShaderSource);
                    else
                        return std::get<std::string_view>(vertexShaderSource);
                }
                constexpr std::string_view fs() const noexcept
                {
                    if(std::holds_alternative<std::string>(fragmentShaderSource))
                        return std::get<std::string>(fragmentShaderSource);
                    else
                        return std::get<std::string_view>(fragmentShaderSource);
                }
        };
    protected:
        const GladGLContext& gl;
        GLFWwindow* glContext;
        GLuint m_fbo = 0;
        GLuint m_texture = 0;
        GLuint m_rbo = 0;
        int m_width;
        int m_height;

        void init()
        {
            /*
            * First, check that the State is valid so we don't have to throw exceptions
            * after we've already allocated resources.
            * The only exception that we might throw after this point is the case where the FBO is incomplete,
            * which is a runtime error that we can't check for beforehand.
            */
            if(!glContext)
                throw std::invalid_argument("GLFW window context is null");

            glfwMakeContextCurrent(glContext);
            // Create the texture to render to
            gl.GenTextures(1, &m_texture);
            gl.BindTexture(GL_TEXTURE_2D, m_texture);
            gl.TexImage2D
            (
                GL_TEXTURE_2D, 0, GL_RGBA8,
                m_width, m_height, 0,
                GL_RGBA, GL_UNSIGNED_BYTE,
                nullptr
            );
            gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            gl.BindTexture(GL_TEXTURE_2D, 0);

            // Create the Depth-Stencil Renderbuffer
            gl.GenRenderbuffers(1, &m_rbo);
            gl.BindRenderbuffer(GL_RENDERBUFFER, m_rbo);
            gl.RenderbufferStorage
            (
                GL_RENDERBUFFER, GL_DEPTH24_STENCIL8,
                m_width, m_height
            );
            gl.BindRenderbuffer(GL_RENDERBUFFER, 0);

            // Create the Framebuffer
            gl.GenFramebuffers(1, &m_fbo);
            gl.BindFramebuffer(GL_FRAMEBUFFER, m_fbo);
            gl.FramebufferTexture2D
            (
                GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                GL_TEXTURE_2D, m_texture, 0
            );
            gl.FramebufferRenderbuffer
            (
                GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
                GL_RENDERBUFFER, m_rbo
            );

            GLenum status = gl.CheckFramebufferStatus(GL_FRAMEBUFFER);
            gl.BindFramebuffer(GL_FRAMEBUFFER, 0);

            if(status != GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("Framebuffer is incomplete (" + std::to_string(status) + ")");
            
        }

        /*
        * Destroys the resources allocated by the Renderer.
        * This is safe to call multiple times, and is called by the destructor.
        * After calling this, the Renderer is no longer valid and should not be used.
        */
        void destroy()
        {
            if(m_fbo)
            {
                gl.DeleteFramebuffers(1, &m_fbo);
                m_fbo = 0;
            }
            if(m_rbo)
            {
                gl.DeleteRenderbuffers(1, &m_rbo);
                m_rbo = 0;
            }
            if(m_texture)
            {
                gl.DeleteTextures(1, &m_texture);
                m_texture = 0;
            }
        }
        /*
        * Reinitializes the Renderer.
        * This will destroy the current resources and create new ones.
        */
        void reinit()
        {
            destroy();
            init();
        };
    public:
        Renderer(const GladGLContext& p_gl, GLFWwindow* p_glContext, int p_width, int p_height)
            : gl(p_gl), glContext(p_glContext), m_width(p_width), m_height(p_height)
        {
            if(m_width <= 0 || m_height <= 0)
                throw std::invalid_argument("Width and height must be positive integers");
            
            init();
        };
        virtual ~Renderer()
        {
            destroy();
        };

        virtual void resize(int p_width, int p_height)
        {
            if(p_width <= 0 || p_height <= 0 || (p_width == m_width && p_height == m_height))
                return; // Ignore invalid, zero, or unchanged sizes
            m_width = p_width;
            m_height = p_height;
            reinit();
        }

        virtual void render() = 0;

        GLuint getTexture() const noexcept { return m_texture; }
        int getWidth() const noexcept { return m_width; }
        int getHeight() const noexcept { return m_height; }

};

class ExampleRenderer : public Renderer
{
    public:
        ExampleRenderer
        (
            const GladGLContext& p_gl, GLFWwindow* p_glContext,
            int p_width, int p_height,
            ShaderPack p_shaderPack,
            ExampleWorld& p_world
        );
        
        void render() override;

        constexpr static std::span<const ShaderPack> m_shaderPacks();
    protected:
        static constexpr std::span<const float> m_triangle();
        static constexpr std::pair<std::span<const float>, std::span<const unsigned int>> m_rectangle();

        unsigned int m_VBO = 0;
        unsigned int m_VAO = 0;
        unsigned int m_EBO = 0;
        unsigned int m_shaderProgram = 0;

        const ExampleWorld& m_world;
        const ShaderPack m_shaderPack;
};

#endif // RENDERER_HPP

#include "example_shaders.hpp"