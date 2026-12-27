#include "window.hpp"
#include <cmath>

Window::Window
(
    SharedPresent_resources& p_sharedPresent_resources, std::string p_title,
    int p_width, int p_height,
    Window* p_sharedWindow, bool p_autoInit
)
    : m_sharedPresent_resources(p_sharedPresent_resources), m_title(p_title),
      m_width(p_width), m_height(p_height),
      m_sharedWindow(p_sharedWindow)
{
    if(p_autoInit)
    {
        init();
        initPresentation();
    }
}

Window& Window::init()
{
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    float sx = 1.0f, sy = 1.0f;
    glfwGetMonitorContentScale(monitor, &sx, &sy);

    m_glfwWindow = std::unique_ptr<GLFWwindow, std::function<decltype(glfwDestroyWindow)>>
    (
        glfwCreateWindow
        (
            float(m_width) / sx, float(m_height) / sy,
            m_title.c_str(), nullptr, m_sharedWindow ? m_sharedWindow->m_glfwWindow.get() : nullptr
        ),
        &glfwDestroyWindow
    );

    if(!m_glfwWindow)
        throw std::runtime_error("Failed to create GLFW window");
    
    float wsx = 1.0f, wsy = 1.0f;
    glfwGetWindowContentScale(m_glfwWindow.get(), &wsx, &wsy);
    if(std::abs(wsx - sx) > 0.01f || std::abs(wsy - sy) > 0.01f) {
        glfwSetWindowSize(m_glfwWindow.get(),
            static_cast<int>(std::lround(m_width / wsx)),
            static_cast<int>(std::lround(m_height / wsy)));
        glfwPollEvents();
    }

    glfwSetWindowUserPointer(m_glfwWindow.get(), this);

    glfwMakeContextCurrent(m_glfwWindow.get());

    // Load OpenGL function pointers using GLAD
    if(!gladLoadGLContext(&m_gladContext, GLADloadfunc(glfwGetProcAddress)))
        throw std::runtime_error("Failed to initialize GLAD");

    gl().Viewport(0, 0, m_width, m_height);

    // Set the framebuffer size callback to adjust the viewport when the window is resized
    glfwSetFramebufferSizeCallback
    (
        m_glfwWindow.get(),
        [](GLFWwindow* window, int width, int height)
        {
            Window* w = static_cast<Window*>(glfwGetWindowUserPointer(window));
            w->m_width = static_cast<unsigned int>(width);
            w->m_height = static_cast<unsigned int>(height);
            w->gl().Viewport(0, 0, width, height);
            if(w->m_resizeCallback)
                w->m_resizeCallback(width, height);
        }
    );

    return *this;
}

Window& Window::initPresentation()
{
    assert(m_glfwWindow && "GLFW window is not initialized");

    glfwMakeContextCurrent(m_glfwWindow.get());

    // The presentation VBO must be created before configuring these attributes.
    gl().GenVertexArrays(1, &m_presentVAO);
    gl().BindVertexArray(m_presentVAO);
    gl().BindBuffer(GL_ARRAY_BUFFER, m_sharedPresent_resources.m_VBO);

    // Vertex -> position coordinates
    gl().EnableVertexAttribArray(0);
    gl().VertexAttribPointer
    (
        0, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float), (void*)0
    );
    // Vertex -> position on texture coordinates
    gl().EnableVertexAttribArray(1);
    gl().VertexAttribPointer
    (
        1, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float), (void*)(2 * sizeof(float))
    );
    gl().BindVertexArray(0);
    gl().BindBuffer(GL_ARRAY_BUFFER, 0);
    return *this;
}

Window::~Window()
{
    m_renderTargets.clear();

    glfwMakeContextCurrent(m_glfwWindow.get());
    if(m_presentVAO)
    {
        gl().DeleteVertexArrays(1, &m_presentVAO);
        m_presentVAO = 0;
    }

    glfwDestroyWindow(m_glfwWindow.release());
    glfwMakeContextCurrent(nullptr);
}

void Window::setContextCurrent()
{
    glfwMakeContextCurrent(m_glfwWindow.get());
}

bool Window::update_input()
{
    glfwPollEvents();

    if(glfwWindowShouldClose(m_glfwWindow.get()))
        return false;
    return true;
}

void Window::update_output()
{
    glfwMakeContextCurrent(m_glfwWindow.get());
    int framebufferWidth, framebufferHeight;
    glfwGetFramebufferSize(m_glfwWindow.get(), &framebufferWidth, &framebufferHeight);
    if(framebufferWidth > 0 && framebufferHeight > 0)
    {
        gl().BindFramebuffer(GL_FRAMEBUFFER, 0);

        // Clear the screen to black before rendering
        gl().Disable(GL_SCISSOR_TEST);
        gl().Viewport(0, 0, framebufferWidth, framebufferHeight);
        gl().ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        gl().Clear(GL_COLOR_BUFFER_BIT);

        // Prepare the 2D rendering state for presenting the final image
        gl().Disable(GL_DEPTH_TEST);
        gl().Disable(GL_CULL_FACE);
        gl().Enable(GL_BLEND);
        gl().BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        gl().BindVertexArray(m_presentVAO);
        gl().UseProgram(m_sharedPresent_resources.m_Shader);
        gl().Uniform1i(m_sharedPresent_resources.m_uniformLocation_Texture, 0);
        gl().ActiveTexture(GL_TEXTURE0);

        // Draw each render target to the screen
        for(const auto& [name, target] : m_renderTargets)
        {
            if(target.m_width <= 0 || target.m_height <= 0)
                continue;
            
            gl().Viewport(target.m_x, framebufferHeight - target.m_y - target.m_height, target.m_width, target.m_height);
            gl().Enable(GL_SCISSOR_TEST);
            gl().Scissor(target.m_x, framebufferHeight - target.m_y - target.m_height, target.m_width, target.m_height);
            gl().BindTexture(GL_TEXTURE_2D, target.m_renderer->getTexture());
            gl().DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        }

        gl().Disable(GL_SCISSOR_TEST);
        gl().BindVertexArray(0);
        gl().UseProgram(0);
        gl().BindTexture(GL_TEXTURE_2D, 0);
    }
    glfwSwapBuffers(m_glfwWindow.get());
}

bool Window::getState(KEY<bool> key) const
{
    assert(m_glfwWindow && "GLFW window is not initialized");
    if(std::holds_alternative<Window::KEY<bool>::GLFW_KEY>(key.m_key))
        return glfwGetKey(m_glfwWindow.get(), (int)Window::KEY<bool>::GLFW_KEY(key)) == GLFW_PRESS;
    else
        throw std::runtime_error("Unsupported key type");
}