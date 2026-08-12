#include "isp/image_io.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>

namespace Isp {
    namespace {

    void ensureWrite(bool success, const std::filesystem::path &path)
    {
        if (!success) {
            throw std::runtime_error("Failed to write image: " + path.string());
        }
    }

    std::uint8_t toByte(float value)
    {
        const float scaled = std::clamp(value, 0.0F, 1.0F) * 255.0F;
        return static_cast<std::uint8_t>(std::lround(scaled));
    }
    std::uint16_t to16(float value)
    {
        const float scaled = std::clamp(value,0.0F,1.0F)*65535.0F;
        return static_cast<std::uint16_t>(std::lround(scaled));

    }

    }  // namespace

    void saveRaw16Png(const std::filesystem::path &path, const RawFrame &frame)
    {
        cv::Mat image(
            static_cast<int>(frame.height),
            static_cast<int>(frame.width),
            CV_16UC1,
            const_cast<std::uint16_t *>(frame.pixels.data())
        );
        ensureWrite(cv::imwrite(path.string(), image), path);
    }

    void saveRawPreviewPng(const std::filesystem::path &path, const RawFrame &frame)
    {
        cv::Mat image(
            static_cast<int>(frame.height),
            static_cast<int>(frame.width),
            CV_16UC1,
            const_cast<std::uint16_t *>(frame.pixels.data())
        );
        cv::Mat preview;
        image.convertTo(preview, CV_8UC1, 255.0 / static_cast<double>(frame.white_level));
        ensureWrite(cv::imwrite(path.string(), preview), path);
    }

    void saveRgb8Png(const std::filesystem::path &path, const RgbFrame &frame)
    {
        cv::Mat image(
            static_cast<int>(frame.height),
            static_cast<int>(frame.width),
            CV_8UC3
        );

        for (std::size_t y = 0; y < frame.height; ++y) 
        {
            cv::Vec3b *row = image.ptr<cv::Vec3b>(static_cast<int>(y));
            for (std::size_t x = 0; x < frame.width; ++x) 
            {
                const RgbPixel &source = frame.at(y, x);
                row[x] = cv::Vec3b(toByte(source.b), toByte(source.g), toByte(source.r));
            }
        }
        ensureWrite(cv::imwrite(path.string(), image), path);
    }

    void saveRgb16Png(const std::filesystem::path &path, const RgbFrame &frame)
    {
        cv::Mat image(
            static_cast<int>(frame.height),
            static_cast<int>(frame.width),
            CV_16UC3

        );
        for (std::size_t y = 0; y<frame.height; y++)
        {
            cv::Vec3w *row = image.ptr<cv::Vec3w>(static_cast<int>(y));
            for (std::size_t x = 0; x < frame.width; x++)
            {
                const RgbPixel &source = frame.at(y,x);
                row[x] = cv::Vec3w(to16(source.b),to16(source.g),to16(source.r));                
            }
        }
        ensureWrite(cv::imwrite(path.string(),image),path);
    }

}  // namespace isp
