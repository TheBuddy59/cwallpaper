#include "config.h"
#include "readwrite.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
namespace fs = std::filesystem;

Config &Config::getInstance() {
  static Config instance;
  return instance;
}

// use templates via std::format(templateString, arg1, arg2...)
// eg std::format(video_command, id, monitor)
vector<string> Config::get_monitors() {
  fs::path drm_path = ("/sys/class/drm");
  vector<string> vect;
  try {

    for (const auto &entry : fs::directory_iterator(drm_path)) {
      if (entry.is_directory() || entry.is_symlink()) {
        std::string folder_name = entry.path().filename().string();

        // 1. Must start with "card"
        // 2. Must contain a hyphen (is a port connector)
        // 3. MUST NOT contain "Writeback" or "writeback"
        if (folder_name.rfind("card", 0) == 0 &&
            folder_name.find('-') != std::string::npos &&
            folder_name.find("Writeback") == std::string::npos) {

          fs::path status_path = entry.path() / "status";
          if (fs::exists(status_path)) {
            std::ifstream file(status_path);
            std::string status;
            if (file >> status) {
            }
            if (status == "connected") {
              // Separates "card2-eDP-2" into "card2" and port "eDP-2"
              size_t first_hyphen = folder_name.find('-');
              std::string card_id = folder_name.substr(0, first_hyphen);
              std::string port_name = folder_name.substr(first_hyphen + 1);
              vect.push_back(port_name);
            }
          }
        }
      }
    }

  } catch (const fs::filesystem_error &e) {
    std::cerr << "Filesystem error: " << e.what() << "\n";
  }
  return vect;
}

Config::Config()
    : HOME(std::getenv("HOME")),
      wallpaper_engine_path(HOME +
                            "/.steam/steam/steamapps/workshop/content/431960/"),
      video_command(
          "/bin/mpvpaper -o {opts} {display} {path}" /*options,monitor,path*/),
      image_command("/bin/swaybg -o {display} -i {path} -m fill"),
      wallpaper_engine_command("/bin/linux-wallpaperengine {id} {display} "
                               "--fps 30 --layer background"),
      pywal_gen_command(
          "/bin/wal --backend colorthief -i {path} --saturate 0.8 -a 0.8 "
          "-n -p {name} -s -t"),
      pywal_apply_command("/bin/wal --theme {name} -n"),
      mpv_paper_options(
          "-o '--no-osc --no-osd-bar --no-input-default-bindings "
          "--really-quiet --loop-file=inf --no-audio --mute=yes --panscan=1 "
          "--no-resume-playback --vf=fps=24 --hwdec=vaapi --vo=vaapi'"),
      color_pallet_path(HOME + "/.config/wal/colorschemes/dark/") {};

bool Config::loadFile() {
  std::ifstream file(HOME + "/.config/wallpaper-manager/config.conf");
  if (!file.is_open()) {
    return false;
  }
  std::string line;
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#')
      continue;
    std::istringstream is_line(line);
    std::string key;
    if (std::getline(is_line, key, '=')) {
      std::string value;
      if (std::getline(is_line, value)) {
        if (key == "wallpaper_engine_path") {
          wallpaper_engine_path = value;
        } else if (key == "video_command") {
          video_command = value;
        } else if (key == "image_command") {
          image_command = value;
        } else if (key == "wallpaper_engine_command") {
          wallpaper_engine_command = value;
        } else if (key == "pywal_gen_command") {
          pywal_gen_command = value;
        } else if (key == "mpv_paper_options") {
          mpv_paper_options = value;
        } else if (key == "pywal_apply_command") {
          pywal_apply_command = value;
        }
      }
    }
  }
  file.close();
  return true;
}

void Config::init() {
  activemons = read_Active();
  metadata = read_wallpapers();
  monitors = get_monitors();
  colors = get_colors();
  this->loadFile();
}
void Config::setspan() { span = true; }
