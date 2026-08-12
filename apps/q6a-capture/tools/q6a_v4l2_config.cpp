#include "app_config.hpp"

#include <exception>
#include <iostream>

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::cerr << "usage: " << argv[0] << " CONFIG\n";
        return 2;
    }
    try {
        const auto config = q6a::load_config(argv[1]);
        std::cout << "config=ok sensor=" << config.sensor << " video=" << config.video_device
                  << " size=" << config.width << 'x' << config.height
                  << " fps=" << config.frame_rate_num << '/' << config.frame_rate_den
                  << " exposure=" << config.exposure << " capture_count=" << config.capture_count << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
