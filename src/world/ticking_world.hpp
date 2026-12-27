#ifndef TICKING_WORLD_HPP
#define TICKING_WORLD_HPP

#include "world.hpp"

class TickingWorld : public World
{
    public:
        virtual void tick() = 0;
};

#endif