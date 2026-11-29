#ifndef EXAMPLE_SHADERS_HPP
#define EXAMPLE_SHADERS_HPP

#include <span>

constexpr std::span<const Renderer::ShaderPack> ExampleRenderer::m_shaderPacks()
{
    static const std::array result =
    {
        ShaderPack::read
        (
            "data/shader/example/orange_fragments.glvs",
            "data/shader/example/orange_fragments.glfs"
        ),
        ShaderPack::read
        (
            "data/shader/example/red_vertices.glvs",
            "data/shader/example/red_vertices.glfs"
        ),
        ShaderPack::read
        (
            "data/shader/example/fragment_color_from_world_object.glvs",
            "data/shader/example/fragment_color_from_world_object.glfs"
        ),
        ShaderPack::read
        (
            "data/shader/example/vertex_color_from_object_data.glvs",
            "data/shader/example/vertex_color_from_object_data.glfs"
        )
    };

    return std::span<const ShaderPack>(result);
}

#endif