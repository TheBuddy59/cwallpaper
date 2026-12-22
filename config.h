#pragma once
#include "readwrite.h"
#include <string>

class Config {
public:
  Config(const Config &) = delete;
  Config &operator=(const Config &);
  static Config &getInstance();
  bool loadFile();

  vector<string> get_monitors();

  std::string HOME;
  std::string wallpaper_engine_path;
  std::string video_command;
  std::string image_command;
  std::string wallpaper_engine_command;
  std::string pywal_gen_command;
  std::string pywal_apply_command;
  std::string mpv_paper_options;
  std::string color_pallet_path;
  vector<active> activemons;
  vector<State> metadata;
  vector<string> monitors;
  vector<wallspan> wallspans;
  nlohmann::json colors;
  bool span = false;
  void init();
  void setspan();

private:
  Config();
};