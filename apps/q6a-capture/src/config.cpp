#include "app_config.hpp"

  #include <charconv>
  #include <fstream>
  #include <stdexcept>
  #include <unordered_set>

  namespace q6a {
  namespace {

  std::string trim(std::string s)
  {
      const auto first = s.find_first_not_of(" \t\r\n");
      if (first == std::string::npos) {
          return {};
      }

      const auto last = s.find_last_not_of(" \t\r\n");
      return s.substr(first, last - first + 1);
  }

  uint32_t uint_value(const std::string& key, const std::string&
  value)
  {
      uint32_t result = 0;

      const auto parsed =
          std::from_chars(value.data(), value.data() +
          value.size(), result);

      if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size()) 
        {
            throw std::runtime_error("invalid integer for '" + key + "': " + value);
        }

      return result;
  }

  bool bool_value(const std::string& key, const std::string& value)
  {
      if (value == "0" || value == "false")
       {
          return false;
      }

      if (value == "1" || value == "true") 
      {
          return true;
      }

      throw std::runtime_error(
          "invalid boolean for '" + key +
          "': expected 0/1 or false/true, got " + value);
  }


  void assign(AppConfig& c,
              const std::string& key,
              const std::string& value)
  {
      static const std::unordered_set<std::string> keys = {
          "sensor",
          "sensor_entity",
          "sensor_subdev",
          "csiphy_subdev",
          "csid_subdev",
          "vfe_subdev",
          "media_device",
          "video_device",
          "csiphy_entity",
          "csid_entity",
          "vfe_entity",
          "sensor_source_pad",
          "csiphy_sink_pad",
          "csiphy_source_pad",
          "csid_sink_pad",
          "csid_source_pad",
          "vfe_sink_pad",
          "width",
          "height",
          "sensor_code",
          "raw_format",
          "video_format",
          "timing_mode",
          "frame_rate_num",
          "frame_rate_den",
          "horizontal_blanking",
          "vertical_blanking",
          "vertical_flip",
          "horizontal_flip",
          "test_pattern",
          "exposure",
          "analogue_gain",
          "buffer_count",
          "skip_frames",
          "capture_count",
          "output_directory"
      };

      if (keys.find(key) == keys.end()) 
      {
          throw std::runtime_error("unknown configuration key: " + key);
      }

      if (key == "sensor") 
      {
          c.sensor = value;
      } 
      else if (key == "sensor_entity") 
      {
          c.sensor_entity = value;
      } 
      else if (key == "sensor_subdev") 
      {
          c.sensor_subdev = value;
      } 
      else if (key == "csiphy_subdev") 
      {
          c.csiphy_subdev = value;
      } 
      else if (key == "csid_subdev") 
      {
          c.csid_subdev = value;
      } 
      else if (key == "vfe_subdev") 
      {
          c.vfe_subdev = value;
      } 
      else if (key == "media_device") 
      {
          c.media_device = value;
      } 
      else if (key == "video_device") 
      {
          c.video_device = value;
      } 
      else if (key == "csiphy_entity") 
      {
          c.csiphy_entity = value;
      } 
      else if (key == "csid_entity") 
      {
          c.csid_entity = value;
      } 
      else if (key == "vfe_entity") 
      {
          c.vfe_entity = value;
      } 
      else if (key == "sensor_source_pad") 
      {
          c.sensor_source_pad = uint_value(key, value);
      } 
      else if (key == "csiphy_sink_pad") 
      {
          c.csiphy_sink_pad = uint_value(key, value);
      } 
      else if (key == "csiphy_source_pad") 
      {
          c.csiphy_source_pad = uint_value(key, value);
      } 
      else if (key == "csid_sink_pad") 
      {
          c.csid_sink_pad = uint_value(key, value);
      } 
      else if (key == "csid_source_pad") 
      {
          c.csid_source_pad = uint_value(key, value);
      } 
      else if (key == "vfe_sink_pad") 
      {
          c.vfe_sink_pad = uint_value(key, value);
      } 
      else if (key == "width") 
      {
          c.width = uint_value(key, value);
      } 
      else if (key == "height") 
      {
          c.height = uint_value(key, value);
      } 
      else if (key == "sensor_code") 
      {
          c.sensor_code = value;
      } 
      else if (key == "raw_format") 
      {
          c.raw_format = value;
      } 
      else if (key == "video_format") 
      {
          c.video_format = value;
      } 
      else if (key == "timing_mode") 
      {
          c.timing_mode= value;
      } 
      else if (key == "frame_rate_num") 
      {
          c.frame_rate_num = uint_value(key, value);
      } 
      else if (key == "frame_rate_den") 
      {
          c.frame_rate_den = uint_value(key, value);
      } 
      else if (key == "horizontal_blanking") 
      {
          c.horizontal_blanking = uint_value(key, value) ;
      }
      
      else if (key == "vertical_blanking") 
      {
          c.vertical_blanking = uint_value(key, value) ;
      }
      else if (key == "exposure") 
      {
          c.exposure = uint_value(key, value);
      } 
      else if (key == "analogue_gain") 
      {
          c.analogue_gain = uint_value(key, value);
      } 
      else if (key == "horizontal_flip") 
      {
          c.horizontal_flip = bool_value(key, value) ;
      }
      else if (key == "vertical_flip") 
      {
          c.vertical_flip = bool_value(key, value) ;
      }
      else if (key == "test_pattern") 
      {
          c.test_pattern = uint_value(key, value) ;
      }
      else if (key == "buffer_count") 
      {
          c.buffer_count = uint_value(key, value);
      } 
      else if (key == "skip_frames") 
      {
          c.skip_frames = uint_value(key, value);
      } 
      else if (key == "capture_count") 
      {
          c.capture_count = uint_value(key, value);
      } 
      else if (key == "output_directory") 
      {
          c.output_directory = value;
      }
  
    

  }

  }  // namespace

  AppConfig load_config(const std::string& path)
  {
      std::ifstream input(path);

      if (!input) {
          throw std::runtime_error(
              "failed to open config: " + path);
      }

      AppConfig config;
      std::unordered_set<std::string> seen_keys;
      std::string line;
      std::size_t line_number = 0;

      while (std::getline(input, line)) {
          ++line_number;

          const auto comment = line.find('#');
          if (comment != std::string::npos) {
              line.erase(comment);
          }

          line = trim(line);

          if (line.empty()) {
              continue;
          }

          const auto separator = line.find('=');

          if (separator == std::string::npos) {
              throw std::runtime_error(
                  "config line " + std::to_string(line_number) +
                  " is missing '='");
          }

          const std::string key =
              trim(line.substr(0, separator));

          const std::string value =
              trim(line.substr(separator + 1));

          if (key.empty() || value.empty()) 
          {
              throw std::runtime_error( "config line " + std::to_string(line_number) + " has empty key/value");
          }

          if (!seen_keys.insert(key).second) 
          {
              throw std::runtime_error( "duplicate configuration key: " + key);
          }
          assign(config, key, value);
      }

      validate_config(config);
      return config;
  }

  void validate_config(const AppConfig& c)
  {
      if (c.sensor.empty() ||
          c.sensor_entity.empty() ||
          c.sensor_subdev.empty() ||
          c.csiphy_subdev.empty() ||
          c.csid_subdev.empty() ||
          c.vfe_subdev.empty() ||
          c.media_device.empty() ||
          c.video_device.empty() ||
          c.csiphy_entity.empty() ||
          c.csid_entity.empty() ||
          c.vfe_entity.empty() ||
          c.width == 0 ||
          c.height == 0 ||
          c.frame_rate_num == 0 ||
          c.frame_rate_den == 0 ||
          c.exposure == 0 ||
          c.buffer_count < 2 ||
          c.capture_count == 0 ||
          c.output_directory.empty()) 
        {
          throw std::runtime_error("configuration is incomplete");
        }
        if (c.sensor_code != "SGBRG10_1X10" ||
            c.raw_format != "SGBRG10_CSI2P" ||
            c.video_format != "pGAA") {
            throw std::runtime_error("this build supports only IMX415 SGBRG10/pGAA RAW");
        }

        if (c.width != 3864 || c.height != 2192) 
        {
            throw std::runtime_error("this build requires 3864x2192");
        }
        if(c.vertical_flip != c.horizontal_flip)
        {
            throw std::runtime_error("camera mode wrong");
        }
        if(c.timing_mode!="frame_rate" && c.timing_mode != "blanking")
        {
            throw std::runtime_error("timing_mode must be frame_rate or blanking");
        }
        if (c.buffer_count > 32 ||
            c.frame_rate_num > 1000000 ||
            c.frame_rate_den > 1000000 ||
            c.capture_count > 100000 ||
            c.skip_frames > 100000) 
        {
            throw std::runtime_error("configuration value exceeds safe limit");
        }
  }

  }  // namespace q6a
