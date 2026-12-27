#include "omcshade.hpp"

#include "util/flatten.hpp"

#include <thread>

OMCshade::OMCshade()
    : m_mainWorld(ExampleWorld::ExampleWorldMode::TRIANGLE),
      m_mainWindow(this->m_sharedPresent_resources, "OMCshade", 800, 600, nullptr, false)
{

    if(!glfwInit())
        throw std::runtime_error("Failed to initialize GLFW");
    m_mainWindow.init();

    m_mainWindow.setContextCurrent();
    const GladGLContext& gl = m_mainWindow.gl();

    Renderer::ShaderPack sharedPresentShaderPack(m_sharedPresent_VertexShaderSource(), m_sharedPresent_FragmentShaderSource());
    m_sharedPresent_resources.m_Shader = sharedPresentShaderPack.build(gl);

    m_sharedPresent_resources.m_uniformLocation_Texture = gl.GetUniformLocation(m_sharedPresent_resources.m_Shader, "uTexture");

    gl.GenBuffers(1, &m_sharedPresent_resources.m_VBO);
    gl.BindBuffer(GL_ARRAY_BUFFER, m_sharedPresent_resources.m_VBO);
    gl.BufferData
    (
        GL_ARRAY_BUFFER,
        m_rendererOutput_QuadVertices().size() * sizeof(float),
        m_rendererOutput_QuadVertices().data(),
        GL_STATIC_DRAW
    );
    gl.BindBuffer(GL_ARRAY_BUFFER, 0);
    
    m_mainWindow.initPresentation();

    // Build the renderer for the main window
    m_mainRenderer = std::make_shared<ExampleRenderer>
    (
        gl,
        m_mainWindow.glfwWindow(),
        m_mainWindow.windowSize().first,
        m_mainWindow.windowSize().second,
        ExampleRenderer::m_shaderPacks()[3],
        m_mainWorld
    );

    m_mainWindow.m_renderTargets["main_renderer"] = Window::RenderTarget
    (
        m_mainRenderer,
        0, 0,
        m_mainWindow.windowSize().first, m_mainWindow.windowSize().second
    );

    m_mainWindow.setResizeCallback
    (
        [&mainRenderer = m_mainRenderer, &mainWindow = m_mainWindow](int width, int height)
        {
            if(mainRenderer)
                mainRenderer->resize(width, height);

            mainWindow.m_renderTargets["main_renderer"].m_x = 0;
            mainWindow.m_renderTargets["main_renderer"].m_y = 0;
            mainWindow.m_renderTargets["main_renderer"].m_width = width;
            mainWindow.m_renderTargets["main_renderer"].m_height = height;
        }
    );
}

OMCshade::~OMCshade()
{
    if(m_sharedPresent_resources.m_VBO)
    {
        m_mainWindow.gl().DeleteBuffers(1, &m_sharedPresent_resources.m_VBO);
        m_sharedPresent_resources.m_VBO = 0;
    }
    if(m_sharedPresent_resources.m_Shader)
    {
        m_mainWindow.gl().DeleteProgram(m_sharedPresent_resources.m_Shader);
        m_sharedPresent_resources.m_Shader = 0;
    }
    m_sharedPresent_resources.m_uniformLocation_Texture = -1;
}

OMCshade& OMCshade::tps(int p_ticksPerSecond)
{
    m_ticksPerSecond = p_ticksPerSecond;
    return *this;
}
OMCshade& OMCshade::fps(int p_maxFramesPerSecond)
{
    m_maxFramesPerSecond = p_maxFramesPerSecond;
    return *this;
}
int OMCshade::tps() const
{
    return m_ticksPerSecond;
}
int OMCshade::fps() const
{
    return m_maxFramesPerSecond;
}

void OMCshade::run()
{
    // The first tick and frame should happen immediately, so we set the next tick and frame to now.
    auto nextTick = clock::now();
    auto nextFrame = nextTick;

    while(true)
    {
        const auto now = clock::now();

        if(now >= nextTick)
        {
            // Tick logic
            nextTick += tickDuration();

            m_mainWorld.tick();
        }

        if(now >= nextFrame)
        {
            // Frame logic
            nextFrame += frameDuration();

            // First, update the input.
            if(!m_mainWindow.update_input())
                break;
            // Then, react to the input and render the output.
            if(m_mainWindow.getState(Window::KEY<bool>::ESCAPE()) == true)
                break;
            m_mainRenderer->render();
            // Finally, update the output.
            m_mainWindow.update_output();
        }

        std::this_thread::sleep_until(std::min(nextTick, nextFrame));
    }
}

constexpr std::string_view OMCshade::m_sharedPresent_VertexShaderSource()
{
    return R"(
#version 450 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;
out vec2 vUV;
void main()
{
    vUV = aUV;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
    )";
}
constexpr std::string_view OMCshade::m_sharedPresent_FragmentShaderSource()
{
    return R"(
#version 450 core
in vec2 vUV;
out vec4 FragColor;
uniform sampler2D uTexture;

void main()
{
    FragColor = texture(uTexture, vUV);
}
    )";
}

constexpr std::span<const float> OMCshade::m_rendererOutput_QuadVertices()
{
    static constexpr auto result = flatten_2d<float>({
        { -1.0f, -1.0f, 0.0f, 0.0f },
        {  1.0f, -1.0f, 1.0f, 0.0f },
        { -1.0f,  1.0f, 0.0f, 1.0f },
        {  1.0f,  1.0f, 1.0f, 1.0f }
    });
    return result;
}