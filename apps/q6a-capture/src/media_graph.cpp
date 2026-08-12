#include "media_graph.hpp"

#include <fcntl.h>
#include <linux/media.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace q6a {
namespace {
int xioctl(int fd, unsigned long request, void* arg)
{
    int result;
    do result = ioctl(fd, request, arg); while (result < 0 && errno == EINTR);
    return result;
}
struct Entity { uint32_t id = 0; uint32_t pads = 0; uint32_t links = 0; };

Entity entity(int fd, const std::string& name)
{
    media_entity_desc desc{};
    desc.id = MEDIA_ENT_ID_FLAG_NEXT;
    while (xioctl(fd, MEDIA_IOC_ENUM_ENTITIES, &desc) == 0) {
        if (name == desc.name) return {desc.id, desc.pads, desc.links};
        desc.id |= MEDIA_ENT_ID_FLAG_NEXT;
    }
    throw std::runtime_error("media entity not found: " + name);
}

void link(int fd, const Entity& source, uint32_t source_pad,
          const Entity& sink, uint32_t sink_pad)
{
    std::vector<media_pad_desc> pads(source.pads);
    std::vector<media_link_desc> links(source.links);
    media_links_enum list{};
    list.entity = source.id;
    list.pads = pads.data();
    list.links = links.data();
    if (xioctl(fd, MEDIA_IOC_ENUM_LINKS, &list) < 0)
        throw std::runtime_error("MEDIA_IOC_ENUM_LINKS: " + std::string(std::strerror(errno)));
    for (const auto& current : links) 
    {
        if (current.source.entity == source.id && current.source.index == source_pad && current.sink.entity == sink.id && current.sink.index == sink_pad) 
        {
            if (current.flags & MEDIA_LNK_FL_ENABLED) return;
            auto setup = current;
            setup.flags |= MEDIA_LNK_FL_ENABLED;
            if (xioctl(fd, MEDIA_IOC_SETUP_LINK, &setup) < 0)
                throw std::runtime_error("MEDIA_IOC_SETUP_LINK: " + std::string(std::strerror(errno)));
            return;
        }
    }
    throw std::runtime_error("requested media link does not exist");
}
}  // namespace

void configure_media_links(const AppConfig& c)
{
    const int fd = open(c.media_device.c_str(), O_RDWR | O_CLOEXEC);
    if (fd < 0) throw std::runtime_error("open " + c.media_device + ": " + std::strerror(errno));
    try {
        const auto sensor = entity(fd, c.sensor_entity);
        const auto csiphy = entity(fd, c.csiphy_entity);
        const auto csid = entity(fd, c.csid_entity);
        const auto vfe = entity(fd, c.vfe_entity);
        link(fd, sensor, c.sensor_source_pad, csiphy, c.csiphy_sink_pad);
        link(fd, csiphy, c.csiphy_source_pad, csid, c.csid_sink_pad);
        link(fd, csid, c.csid_source_pad, vfe, c.vfe_sink_pad);
        close(fd);
    } catch (...) { close(fd); throw; }
}
}  // namespace q6a
