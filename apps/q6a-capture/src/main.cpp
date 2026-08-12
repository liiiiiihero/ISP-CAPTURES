#include "app_config.hpp"
#include "capture_session.hpp"

#include <exception>
#include <iostream>

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::cerr << "usage: " << argv[0] << " CONFIG\n";
        return 2;
    }
    try 
    {
        q6a::run_capture(q6a::load_config(argv[1]));
        return 0;
    } 
    catch (const std::exception& error) 
    {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
