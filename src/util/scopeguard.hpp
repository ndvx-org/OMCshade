#ifndef SCOPEGUARD_HPP
#define SCOPEGUARD_HPP

#include <functional>

class ScopeGuard
{
    private:
        std::function<void()> m_fun;
    public:
        explicit ScopeGuard(std::function<void()> p_fun) : m_fun(p_fun) {}
        ~ScopeGuard()
        {
            if(m_fun)
                m_fun();
        }
};

#endif