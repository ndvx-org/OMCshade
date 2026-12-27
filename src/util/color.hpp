#ifndef COLOR_HPP
#define COLOR_HPP

class Color
{
    public:
        float r;
        float g;
        float b;
        float a;

        constexpr Color(float p_r, float p_g, float p_b, float p_a = 1.0f)
            : r(p_r), g(p_g), b(p_b), a(p_a){}
};

#endif