#ifndef OMCSHADE_HPP
#define OMCSHADE_HPP

#include <vector>
#include <array>
#include <string>
#include <functional>
#include <thread>
#include <chrono>
#include <ranges>

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "window.hpp"
#include "render/renderer.hpp"
#include "util/flatten.hpp"
#include "render/shaderutil.hpp"

class OMCshade
{
    private:
        ExampleWorld m_mainWorld;
        Window m_mainWindow;
        std::shared_ptr<ExampleRenderer> m_mainRenderer = nullptr;
        using clock = std::chrono::steady_clock;

        // Game loop settings
        int m_ticksPerSecond = 60;
        int m_maxFramesPerSecond = 60;

        constexpr std::chrono::microseconds tickDuration() const
        {
            return std::chrono::microseconds(static_cast<int>(1'000'000 / m_ticksPerSecond));
        }

        constexpr std::chrono::microseconds frameDuration() const
        {
            return std::chrono::microseconds(static_cast<int>(1'000'000 / m_maxFramesPerSecond));
        }

        static constexpr std::string_view m_sharedPresent_VertexShaderSource();
        static constexpr std::string_view m_sharedPresent_FragmentShaderSource();
        static constexpr std::span<const float> m_rendererOutput_QuadVertices();
    public:
        OMCshade();
        ~OMCshade();
        void run();

        OMCshade& tps(int p_ticksPerSecond);
        OMCshade& fps(int p_maxFramesPerSecond);
        int tps() const;
        int fps() const;

        SharedPresent_resources m_sharedPresent_resources;
};

#endif // OMCSHADE_HPP