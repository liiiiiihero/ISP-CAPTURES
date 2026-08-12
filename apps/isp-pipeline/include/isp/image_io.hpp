#pragma once

#include <filesystem>

#include "isp/types.hpp"

namespace Isp {

void saveRaw16Png(const std::filesystem::path &path, const RawFrame &frame);
void saveRawPreviewPng(const std::filesystem::path &path, const RawFrame &frame);
void saveRgb8Png(const std::filesystem::path &path, const RgbFrame &frame);
void saveRgb16Png(const std::filesystem::path &path, const RgbFrame &frame);

}  // namespace isp
