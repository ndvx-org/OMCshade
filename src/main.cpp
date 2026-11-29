#include <iostream>

#include "omcshade.hpp"

int main() {
    try
    {
        OMCshade().run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << " (" << typeid(e).name() << ")" << std::endl;
        return -1;
    }
    catch (...)
    {
        std::cerr << "Unknown error occurred." << std::endl;
        return -1;
    }
    return 0;
}