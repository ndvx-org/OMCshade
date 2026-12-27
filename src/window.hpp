#ifndef WINDOW_HPP
#define WINDOW_HPP

#include <map>
#include <string>
#include <memory>
#include <functional>
#include <variant>
#include <cassert>
#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "render/renderer.hpp"

class OMCshade;

struct SharedPresent_resources
{
    friend class OMCshade;
    friend class Window;
    private:
        GLuint m_Program = 0;
        GLuint m_Shader = 0;
        GLuint m_VBO = 0;
        GLint m_uniformLocation_Texture = -1;
};

class Window
{
    private:
        SharedPresent_resources& m_sharedPresent_resources;
        Window* m_sharedWindow;
        std::unique_ptr<GLFWwindow, std::function<decltype(glfwDestroyWindow)>> m_glfwWindow = nullptr;
        GladGLContext m_gladContext;
        std::string m_title;
        unsigned int m_width;
        unsigned int m_height;
        std::function<void(unsigned int, unsigned int)> m_resizeCallback;

        GLuint m_presentVAO = 0;
    public:
        Window
        (
            SharedPresent_resources& p_sharedPresent_resources, std::string p_title,
            int p_width, int p_height,
            Window* p_sharedWindow = nullptr, bool p_autoInit = true
        );

        Window& init();
        Window& initPresentation();
        ~Window();

        struct RenderTarget
        {
            std::shared_ptr<Renderer> m_renderer;
            // The position of the top-left corner of the render target, relative to the window size, in pixels.
            int m_x;
            int m_y;
            // The size of the render target
            unsigned int m_width;
            unsigned int m_height;
        };
        std::map<std::string, RenderTarget> m_renderTargets;

        std::pair<unsigned int, unsigned int> windowSize() const
        {
            return {m_width, m_height};
        }
        void windowSize(int p_width, int p_height)
        {
            m_width = p_width;
            m_height = p_height;
            glfwSetWindowSize(m_glfwWindow.get(), m_width, m_height);
        }
        void setResizeCallback(std::function<void(int, int)> p_resizeCallback)
        {
            m_resizeCallback = p_resizeCallback;
        }
        auto getResizeCallback() const
        {
            return m_resizeCallback;
        }

        bool update_input();
        void update_output();

        const GladGLContext& gl() const { return m_gladContext; }
        GLFWwindow* glfwWindow() const { return m_glfwWindow.get(); }
        void setContextCurrent();
        /*
        * A key is an identifier for a specific input.
        * This can be a keyboard key, mouse button, but also mouse position
        * or any other input that can be queried.
        */
        template<typename T> struct KEY;
        bool getState(KEY<bool> key) const;
};

template<> struct Window::KEY<bool>
{
        struct GLFW_KEY
        {
            int m_key;
            explicit constexpr GLFW_KEY(int p_key) : m_key(p_key) {}
            explicit constexpr operator int() const { return m_key; }
        };
        using key_t = std::variant<GLFW_KEY>;
        const key_t m_key;
        constexpr KEY(GLFW_KEY p_key) : m_key(p_key) {}
        constexpr operator GLFW_KEY() const { return std::get<GLFW_KEY>(m_key); }
        constexpr static KEY ESCAPE() { return GLFW_KEY(GLFW_KEY_ESCAPE); }
};

#endif // WINDOW_HPP