#include "renderer.hpp"

#include "../util/flatten.hpp"

ExampleRenderer::ExampleRenderer
(
    const GladGLContext& p_gl, GLFWwindow* p_glContext,
    int p_width, int p_height,
    ShaderPack p_shaderPack,
    ExampleWorld& p_world
)
    : Renderer(p_gl, p_glContext, p_width, p_height),
    m_world(p_world), m_shaderPack(p_shaderPack)
{
    init();
}

void ExampleRenderer::init()
{
    glfwMakeContextCurrent(glContext);

    m_shaderProgram = m_shaderPack.build(gl);

    // Set up vertex data and buffers and configure vertex attributes
    gl.GenVertexArrays(1, &m_VAO);
    gl.GenBuffers(1, &m_VBO);
    gl.GenBuffers(1, &m_EBO);

    switch(m_world.get_mode())
    {
        case ExampleWorld::ExampleWorldMode::TRIANGLE:
            gl.BindVertexArray(m_VAO);
            gl.BindBuffer(GL_ARRAY_BUFFER, m_VBO);
            gl.BufferData
            (
                GL_ARRAY_BUFFER,
                m_triangle().size() * sizeof(float),
                m_triangle().data(),
                GL_STATIC_DRAW
            );
            break;
        case ExampleWorld::ExampleWorldMode::RECTANGLE:
        case ExampleWorld::ExampleWorldMode::RECTANGLE_WIREFRAME:
            gl.BindVertexArray(m_VAO);

            gl.BindBuffer(GL_ARRAY_BUFFER, m_VBO);
            gl.BufferData
            (
                GL_ARRAY_BUFFER,
                m_rectangle().first.size() * sizeof(float),
                m_rectangle().first.data(),
                GL_STATIC_DRAW
            );
            
            gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBO);
            gl.BufferData
            (
                GL_ELEMENT_ARRAY_BUFFER,
                m_rectangle().second.size() * sizeof(unsigned int),
                m_rectangle().second.data(),
                GL_STATIC_DRAW
            );
            break;
    }
    
    gl.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(0 * sizeof(float)));
    gl.EnableVertexAttribArray(0);

    gl.VertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3 * sizeof(float)));
    gl.EnableVertexAttribArray(1);
}
void ExampleRenderer::destroy()
{
    if(m_shaderProgram)
    {
        gl.DeleteProgram(m_shaderProgram);
        m_shaderProgram = 0;
    }
    if(m_VBO)
    {
        gl.DeleteBuffers(1, &m_VBO);
        m_VBO = 0;
    }
    if(m_EBO)
    {
        gl.DeleteBuffers(1, &m_EBO);
        m_EBO = 0;
    }
    if(m_VAO)
    {
        gl.DeleteVertexArrays(1, &m_VAO);
        m_VAO = 0;
    }
}

void ExampleRenderer::render()
{
    if(m_fbo == 0)
        throw std::runtime_error("Framebuffer is not initialized");

    glfwMakeContextCurrent(glContext);

    gl.BindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    gl.Viewport(0, 0, m_width, m_height);

    gl.Enable(GL_DEPTH_TEST);
    gl.DepthFunc(GL_LESS);

    gl.UseProgram(m_shaderProgram);
    Color worldColor = m_world.get_worldColor();
    gl.Uniform4f(gl.GetUniformLocation(m_shaderProgram, "uColor"), worldColor.r, worldColor.g, worldColor.b, worldColor.a);

    gl.BindVertexArray(m_VAO);

    gl.ClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    gl.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    switch(m_world.get_mode())
    {
        case ExampleWorld::ExampleWorldMode::TRIANGLE:
            gl.DrawArrays(GL_TRIANGLES, 0, m_triangle().size() / 7); // Each vertex has 7 components (x, y, z, r, g, b, a)
            break;
        case ExampleWorld::ExampleWorldMode::RECTANGLE:
            gl.DrawElements(GL_TRIANGLES, m_rectangle().second.size(), GL_UNSIGNED_INT, 0);
            break;
        case ExampleWorld::ExampleWorldMode::RECTANGLE_WIREFRAME:
            gl.PolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            gl.DrawElements(GL_TRIANGLES, m_rectangle().second.size(), GL_UNSIGNED_INT, 0);
            gl.PolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            break;
    }

    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
}

constexpr std::span<const float> ExampleRenderer::m_triangle()
{
    static constexpr auto result = flatten_2d<float>
    ({
        //{ x, y, z, r, g, b, a },
        { -0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f },
        {  0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f },
        {  0.0f,  0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f }
    });
    return result;
}

constexpr std::pair<std::span<const float>, std::span<const unsigned int>> ExampleRenderer::m_rectangle()
{
    static constexpr std::pair result =
    {
        flatten_2d<float>
        ({
            //{ x, y, z, r, g, b, a },
            {0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f},
            {0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f},
            {-0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f},
            {-0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}
        }),
        flatten_2d<unsigned int>
        ({
            {0, 1, 3},
            {1, 2, 3}
        })
    };
    return result;
}