#include "v4l2_device.hpp"
#include <linux/media-bus-format.h>
#include <linux/v4l2-subdev.h>



#include <fcntl.h>
#include <linux/videodev2.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace q6a {
    namespace {
        int xioctl(int fd, unsigned long request, void* arg)
        {
            int result;
            do result = ioctl(fd, request, arg); while (result < 0 && errno == EINTR);
            return result;
        }
        void check(int result, const char* name)
        {
            if (result < 0) throw std::runtime_error(std::string(name) + ": " + std::strerror(errno));
        }

        uint64_t ceil_div(uint64_t numerator, uint64_t denominator)
        {
            if (denominator == 0)
                throw std::runtime_error("division by zero while calculating sensor timing");
            return numerator / denominator + (numerator % denominator != 0);
        }

        v4l2_query_ext_ctrl query_control(int fd, uint32_t id, const char* name)
        {
            v4l2_query_ext_ctrl query{};
            query.id = id;
            if (xioctl(fd, VIDIOC_QUERY_EXT_CTRL, &query) < 0)
                throw std::runtime_error(std::string("VIDIOC_QUERY_EXT_CTRL ") + name +
                                         ": " + std::strerror(errno));
            return query;
        }

        int64_t get_control(int fd, const v4l2_query_ext_ctrl& query, const char* name)
        {
            v4l2_ext_control control{};
            control.id = query.id;
            v4l2_ext_controls controls{};
            controls.which = V4L2_CTRL_WHICH_CUR_VAL;
            controls.count = 1;
            controls.controls = &control;
            if (xioctl(fd, VIDIOC_G_EXT_CTRLS, &controls) < 0)
                throw std::runtime_error(std::string("VIDIOC_G_EXT_CTRLS ") + name +
                                         ": " + std::strerror(errno));
            return query.type == V4L2_CTRL_TYPE_INTEGER64 ? control.value64 : control.value;
        }

        void set_control(int fd, const v4l2_query_ext_ctrl& query,
                         int64_t value, const char* name)
        {
            if (value < query.minimum || value > query.maximum ||
                (value - query.minimum) % query.step != 0) {
                throw std::runtime_error(
                    std::string(name) + "=" + std::to_string(value) +
                    " is outside the driver range " + std::to_string(query.minimum) +
                    ".." + std::to_string(query.maximum) +
                    " step " + std::to_string(query.step));
            }

            v4l2_ext_control control{};
            control.id = query.id;
            if (query.type == V4L2_CTRL_TYPE_INTEGER64)
                control.value64 = value;
            else
                control.value = static_cast<int32_t>(value);

            v4l2_ext_controls controls{};
            controls.which = V4L2_CTRL_WHICH_CUR_VAL;
            controls.count = 1;
            controls.controls = &control;
            if (xioctl(fd, VIDIOC_S_EXT_CTRLS, &controls) < 0)
                throw std::runtime_error(std::string("VIDIOC_S_EXT_CTRLS ") + name +
                                         ": " + std::strerror(errno));
        }

        void set_subdev_format(const std::string& subdev,
                               uint32_t pad,
                               uint32_t width,
                               uint32_t height)
        {
            const int fd = open(subdev.c_str(), O_RDWR | O_CLOEXEC);
            if (fd < 0)
            throw std::runtime_error("open " + subdev + ": " + std::strerror(errno));

            v4l2_subdev_format format{};
            format.which = V4L2_SUBDEV_FORMAT_ACTIVE;
            format.pad = pad;
            format.format.width = width;
            format.format.height = height;
            format.format.code = MEDIA_BUS_FMT_SGBRG10_1X10;
            format.format.field = V4L2_FIELD_NONE;

            const int result = xioctl(fd, VIDIOC_SUBDEV_S_FMT, &format);
            const int saved_errno = errno;
            close(fd);

            if (result < 0) 
            {
                throw std::runtime_error(
                    "VIDIOC_SUBDEV_S_FMT " + subdev + " pad " + std::to_string(pad) +
                    ": " + std::strerror(saved_errno));
            }

            if (format.format.width != width ||
                format.format.height != height ||
                format.format.code != MEDIA_BUS_FMT_SGBRG10_1X10) {
                throw std::runtime_error(
                    "subdev did not accept requested SGBRG10 format: " + subdev +
                    " pad " + std::to_string(pad));
            }
        }
    }  // namespace

    V4L2Capture::V4L2Capture(const AppConfig& c)
    {
        fd_ = open(c.video_device.c_str(), O_RDWR | O_NONBLOCK | O_CLOEXEC);
        if (fd_ < 0) throw std::runtime_error("open " + c.video_device + ": " + std::strerror(errno));
        v4l2_capability capability{};
        check(xioctl(fd_, VIDIOC_QUERYCAP, &capability), "VIDIOC_QUERYCAP");
        uint32_t caps = capability.capabilities;
        if (caps & V4L2_CAP_DEVICE_CAPS) 
        caps = capability.device_caps;
        if (!(caps & V4L2_CAP_VIDEO_CAPTURE_MPLANE) || !(caps & V4L2_CAP_STREAMING))
        throw std::runtime_error("video node lacks multiplanar streaming capture capability");

        v4l2_format format{};
        format.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        format.fmt.pix_mp.width = c.width;
        format.fmt.pix_mp.height = c.height;
        format.fmt.pix_mp.pixelformat = V4L2_PIX_FMT_SGBRG10P;
        format.fmt.pix_mp.field = V4L2_FIELD_NONE;
        check(xioctl(fd_, VIDIOC_S_FMT, &format), "VIDIOC_S_FMT");
        if (format.fmt.pix_mp.width != c.width || format.fmt.pix_mp.height != c.height || format.fmt.pix_mp.pixelformat != V4L2_PIX_FMT_SGBRG10P || format.fmt.pix_mp.num_planes != 1)
        throw std::runtime_error("driver did not accept requested 3864x2192 pGAA format");
        format_.width = format.fmt.pix_mp.width;
        format_.height = format.fmt.pix_mp.height;
        format_.bytes_per_line = format.fmt.pix_mp.plane_fmt[0].bytesperline;
        format_.size_image = format.fmt.pix_mp.plane_fmt[0].sizeimage;
        format_.pixel_format = format.fmt.pix_mp.pixelformat;
        format_.num_planes = format.fmt.pix_mp.num_planes;

        v4l2_requestbuffers request{};
        request.count = c.buffer_count;
        request.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        request.memory = V4L2_MEMORY_MMAP;
        check(xioctl(fd_, VIDIOC_REQBUFS, &request), "VIDIOC_REQBUFS");
        if (request.count < 2) throw std::runtime_error("driver allocated fewer than two buffers");
        buffers_.resize(request.count);
        for (uint32_t index = 0; index < request.count; ++index) 
        {
            v4l2_buffer buffer{};
            v4l2_plane plane{};
            buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
            buffer.memory = V4L2_MEMORY_MMAP;
            buffer.index = index;
            buffer.length = 1;
            buffer.m.planes = &plane;
            check(xioctl(fd_, VIDIOC_QUERYBUF, &buffer), "VIDIOC_QUERYBUF");
            buffers_[index].length = plane.length;
            buffers_[index].address = mmap(nullptr, plane.length, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, plane.m.mem_offset);
            if (buffers_[index].address == MAP_FAILED) 
            {
                buffers_[index].address = nullptr;
                throw std::runtime_error("mmap: " + std::string(std::strerror(errno)));
            }
        }
        for (uint32_t index = 0; index < buffers_.size(); ++index) 
        requeue(index);
    }

    V4L2Capture::~V4L2Capture()
    {
        stop();
        for (auto& buffer : buffers_) if (buffer.address) munmap(buffer.address, buffer.length);
        if (fd_ >= 0) {
            v4l2_requestbuffers request{};
            request.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
            request.memory = V4L2_MEMORY_MMAP;
            xioctl(fd_, VIDIOC_REQBUFS, &request);
            close(fd_);
        }
    }

    void V4L2Capture::start()
    {
        v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        check(xioctl(fd_, VIDIOC_STREAMON, &type), "VIDIOC_STREAMON");
        streaming_ = true;
    }

    void V4L2Capture::stop()
    {
        if (!streaming_ || fd_ < 0) return;
        v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        xioctl(fd_, VIDIOC_STREAMOFF, &type);
        streaming_ = false;
    }

    bool V4L2Capture::dequeue(CapturedFrame& frame, int timeout_ms)
    {
        pollfd descriptor{};
        descriptor.fd = fd_;
        descriptor.events = POLLIN;
        int result;
        do result = poll(&descriptor, 1, timeout_ms); while (result < 0 && errno == EINTR);
        if (result < 0) throw std::runtime_error("poll: " + std::string(std::strerror(errno)));
        if (result == 0) throw std::runtime_error("V4L2 capture timeout");
        v4l2_buffer buffer{};
        v4l2_plane plane{};
        buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        buffer.memory = V4L2_MEMORY_MMAP;
        buffer.length = 1;
        buffer.m.planes = &plane;
        check(xioctl(fd_, VIDIOC_DQBUF, &buffer), "VIDIOC_DQBUF");
        if (plane.data_offset != 0U)
        {
            throw std::runtime_error(
                "Non-zero V4L2 data_offset is not supported: " +
                std::to_string(plane.data_offset)
            );
        }
        if (buffer.index >= buffers_.size()) throw std::runtime_error("invalid buffer index");
        if (plane.data_offset > buffers_[buffer.index].length ||
            plane.bytesused > buffers_[buffer.index].length - plane.data_offset)
            throw std::runtime_error("V4L2 frame exceeds mapped buffer");
        frame.buffer_index = buffer.index;
        frame.sequence = buffer.sequence;
        frame.timestamp_ns = static_cast<uint64_t>(buffer.timestamp.tv_sec) * 1000000000ULL +
                            static_cast<uint64_t>(buffer.timestamp.tv_usec) * 1000ULL;
        frame.bytes_used = plane.bytesused;
        frame.data_offset = plane.data_offset;
        frame.data = static_cast<const std::uint8_t*>(buffers_[buffer.index].address) + plane.data_offset;
        return true;
    }

    void V4L2Capture::requeue(uint32_t index)
    {
        if (index >= buffers_.size()) throw std::runtime_error("invalid buffer index");
        v4l2_buffer buffer{};
        v4l2_plane plane{};
        buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        buffer.memory = V4L2_MEMORY_MMAP;
        buffer.index = index;
        buffer.length = 1;
        buffer.m.planes = &plane;
        check(xioctl(fd_, VIDIOC_QBUF, &buffer), "VIDIOC_QBUF");
    }

    SensorTiming configure_sensor_timing(const AppConfig& c)
    {
        const int fd = open(c.sensor_subdev.c_str(), O_RDWR | O_CLOEXEC);
        if (fd < 0)
            throw std::runtime_error("open " + c.sensor_subdev + ": " + std::strerror(errno));

        try {
            const auto pixel_rate_query = query_control(fd, V4L2_CID_PIXEL_RATE, "pixel_rate");
            const auto hblank_query = query_control(fd, V4L2_CID_HBLANK, "horizontal_blanking");
            const auto vblank_query = query_control(fd, V4L2_CID_VBLANK, "vertical_blanking");
            const auto gain_query = query_control(fd, V4L2_CID_ANALOGUE_GAIN, "analogue_gain");
            const auto horizontal_flip_query = query_control(fd, V4L2_CID_HFLIP, "horizontal_flip");
            const auto vertical_flip_query = query_control(fd, V4L2_CID_VFLIP ,"vertical_flip");
            const auto test_pattern_query = query_control(fd, V4L2_CID_TEST_PATTERN, "test_pattern");
            const auto exposure_query = query_control(fd, V4L2_CID_EXPOSURE, "exposure");

            const int64_t pixel_rate_value = get_control(fd, pixel_rate_query, "pixel_rate");
            const int64_t hblank_value = get_control(fd, hblank_query, "horizontal_blanking");

            if (pixel_rate_value <= 0 || hblank_value < 0)
                throw std::runtime_error("driver returned invalid sensor timing values");
            const uint64_t pixel_rate = static_cast<uint64_t>(pixel_rate_value);
            const uint64_t line_length = static_cast<uint64_t>(c.width) + static_cast<uint64_t>(hblank_value);
            const uint64_t frame_length = ceil_div(
                pixel_rate * static_cast<uint64_t>(c.frame_rate_den),
                line_length * static_cast<uint64_t>(c.frame_rate_num));
            if (frame_length <= c.height || frame_length - c.height > std::numeric_limits<uint32_t>::max())
                throw std::runtime_error("requested frame rate cannot be represented by VBLANK");

            const uint32_t requested_vblank = static_cast<uint32_t>(frame_length - c.height);

            set_control(fd, vblank_query, requested_vblank, "vertical_blanking");
            set_control(fd, exposure_query, c.exposure, "exposure");
            set_control(fd, gain_query, c.analogue_gain, "analogue_gain");
            set_control(fd, horizontal_flip_query, c.horizontal_flip?1:0, "horizontal_flip");
            set_control(fd, vertical_flip_query, c.vertical_flip?1:0, "vertical_flip");
            set_control(fd, test_pattern_query, c.test_pattern, "test_pattern");
            

            SensorTiming timing;
            timing.pixel_rate = pixel_rate;
            timing.horizontal_blanking = static_cast<uint32_t>(hblank_value);
            timing.vertical_blanking = static_cast<uint32_t>(
                get_control(fd, vblank_query, "vertical_blanking"));
            timing.frame_length_lines = c.height + timing.vertical_blanking;
            timing.exposure_lines = static_cast<uint32_t>(
                get_control(fd, exposure_query, "exposure"));
            timing.analogue_gain = static_cast<uint32_t>(
                get_control(fd, gain_query, "analogue_gain"));
            timing.test_pattern = static_cast<uint32_t>(
                get_control(fd, test_pattern_query, "test_pattern"));
            timing.horizontal_flip = get_control(fd, horizontal_flip_query, "horizontal_flip") != 0;
            timing.vertical_flip = get_control(fd, vertical_flip_query, "vertical_flip") != 0;
            timing.requested_frame_rate =
                static_cast<double>(c.frame_rate_num) / c.frame_rate_den;
            timing.actual_frame_rate = static_cast<double>(pixel_rate) /
                (static_cast<double>(line_length) * timing.frame_length_lines);
            timing.line_time_us =
                static_cast<double>(line_length) * 1000000.0 / pixel_rate;
            timing.exposure_time_us =
                timing.line_time_us * timing.exposure_lines;
            close(fd);
            if (!timing.horizontal_flip && !timing.vertical_flip)
            {
                timing.bayer_pattern = "GBRG";
            }
            else if (timing.horizontal_flip &&
                    timing.vertical_flip)
            {
                timing.bayer_pattern = "GRBG";
            }
            // else if (timing.horizontal_flip)
            // {
            //     timing.bayer_pattern = "BGGR";
            // }
            // else
            // {
            //     timing.bayer_pattern = "RGGB";
            // }
            return timing;
        } 
        catch (...) 
        {
            close(fd);
            throw;
        }
    }


    void configure_subdev_formats(const AppConfig& c)
    {
        set_subdev_format(c.sensor_subdev, c.sensor_source_pad, c.width, c.height);
        set_subdev_format(c.csiphy_subdev, c.csiphy_sink_pad, c.width, c.height);
        set_subdev_format(c.csiphy_subdev, c.csiphy_source_pad, c.width, c.height);
        set_subdev_format(c.csid_subdev, c.csid_sink_pad, c.width, c.height);
        set_subdev_format(c.csid_subdev, c.csid_source_pad, c.width, c.height);
        set_subdev_format(c.vfe_subdev, c.vfe_sink_pad, c.width, c.height);
    }

}  // namespace q6a
