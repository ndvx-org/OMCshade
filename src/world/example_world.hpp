#ifndef EXAMPLE_WORLD_HPP
#define EXAMPLE_WORLD_HPP

#include <cmath>

#include "ticking_world.hpp"
#include "../util/color.hpp"

class ExampleWorld : public TickingWorld
{
    private:
        int m_tickCount = 0;
    public:
        enum class ExampleWorldMode : char8_t
        {
            TRIANGLE,
            RECTANGLE,
            RECTANGLE_WIREFRAME
        };
        const ExampleWorldMode m_mode;

        ExampleWorld(ExampleWorldMode p_mode = ExampleWorldMode::TRIANGLE)
            : m_mode(p_mode) {}

        void tick() override;

        Color get_worldColor() const noexcept
        {
            return Color(0.0f, (std::sin(m_tickCount / 100.0f) / 2.0f) + 0.5f, 0.0f, 1.0f);
        }

        ExampleWorldMode get_mode() const noexcept
        {
            return m_mode;
        }
};

#endif