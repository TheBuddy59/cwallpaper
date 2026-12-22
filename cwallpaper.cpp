#include "changewp.h"
#include "config.h"
#include "readwrite.h"
#include "ui/cwallui.h"
#include <QApplication>
#include <QtEnvironmentVariables>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <string>
#include <sys/types.h>
#include <variant>
#include <vector>

using namespace std;
using json = nlohmann::json;

void print_metadata_pretty(vector<State> data) {
  for (const auto &entry : data) {
    cout << "========================================\n";
    cout << "Nickname : " << entry.nickname << "\n";
    cout << "Type     : " << entry.type << "\n";

    // 1. Print the polymorphic 'path/id' variant safely
    cout << "Path/ID  : ";
    if (std::holds_alternative<string>(entry.path)) {
      cout << std::get<string>(entry.path) << " (string)\n";
    } else if (std::holds_alternative<uint64_t>(entry.path)) {
      cout << std::get<uint64_t>(entry.path) << " (int)\n";
    } else {
      cout << "None\n";
    }
    cout << "\n";
    cout << "Preview img: " + entry.preview;
    cout << "\n";
  }
  cout << "========================================\n";
}

void print_metadata(vector<State> data) {
  json item = json::array();
  for (auto &data : data) {
    item.push_back(data);
  }
  cout << item.dump();
}

int main(int argc, char *argv[]) {
  Config::getInstance().init();
  int i = 1;
  if (i == argc) {
    // Force native Wayland layer shell rendering
    Config::getInstance().init();
    Config::getInstance().loadFile();
    qputenv("QT_QPA_PLATFORM", "wayland");
    QApplication app(argc, argv);
    vector<string> monitors = Config::getInstance().monitors;
    std::vector<active> activeWallpapers = read_Active();
    std::vector<State> userwallpapers = read_wallpapers();
    std::vector<State> wallpaper_engine = read_we_projects();

    userwallpapers.reserve(userwallpapers.size() + wallpaper_engine.size());
    userwallpapers.insert(userwallpapers.end(),
                          std::make_move_iterator(wallpaper_engine.begin()),
                          std::make_move_iterator(wallpaper_engine.end()));
    wallpaper_engine.clear();
    ShellWindow window;

    window.getWallpapers(userwallpapers, activeWallpapers);
    window.show();

    return app.exec();
  }
  while (i < argc) {
    if (strcmp(argv[i], "-p") == 0) {
      cout << "{\n \"useradded\": ";
      print_metadata(Config::getInstance().metadata);
      cout << ",\n \"wallpaperegine\": ";
      export_weproj();
      cout << "}" << endl;
      i += 1; // Advance past "-p"
    } else if (strcmp(argv[i], "-h") == 0) {
      cout << "usage: cwallpaper <option>" << endl;
      cout << "options:\n -i: init/autostart\n -p: print wallpapers\n -a "
              "id/nickname: set the specified wallpaper on all monitors\n -s "
              "id/nickname monitor: set the specified wallpaper on specific "
              "monitor \n"
              "--span, span one wallpaper on multiple displays, place before "
              "and use with -s/-a\n"
              "-k: kill all active wallpaper instances\n"
           << endl;
      cout << "example:\n cwallpaper -s hyprlandwall2 DP-1" << endl;

      exit(0);
    } else if (strcmp(argv[i], "--span") == 0) {
      Config::getInstance().setspan();
      continue;
    } else if (strcmp(argv[i], "-s") == 0) {
      // Safety check: ensure there is at least an ID/nickname argument
      // following "-s"
      if (i + 1 >= argc) {
        cerr << "Error: -s requires an ID or nickname." << endl;
        exit(1);
      }

      size_t pos = 0;
      i += 1; // Move to the ID/Nickname
      uint64_t id;
      try {
        id = stoull(argv[i], &pos);
      } catch (const invalid_argument &e) {
      };
      if (pos == string(argv[i]).length()) {
        vector<State> projects = read_we_projects();
        auto stat =
            find_if(projects.begin(), projects.end(), [id](const State &stol) {
              if (const auto *val = std::get_if<uint64_t>(&stol.path)) {
                return *val == id;
              }
              return false;
            });
        bool monitor_exists = true;
        vector<string> monitors;
        while (monitor_exists) {
          if (stat != projects.end()) {
            // Safety check: check if the NEXT argument (the monitor) exists
            if (i + 1 >= argc) {
              cerr << "no monitor" << endl;
              exit(1);
            }
            i += 1; // Move to the monitor argument

            if (find(Config::getInstance().monitors.begin(),
                     Config::getInstance().monitors.end(),
                     argv[i]) != Config::getInstance().monitors.end()) {
              monitors.push_back(string(argv[i]));
            }
          }
          setwallpaper(*stat, monitors);
        }
      } else {
        string name = argv[i];
        auto stat0 = find_if(
            Config::getInstance().metadata.begin(),
            Config::getInstance().metadata.end(), [name](const State &stol0) {
              return stol0.nickname == name; // Simplified clean string match
            });
        if (stat0 != Config::getInstance().metadata.end()) {
          // Safety check: check if the NEXT argument (the monitor) exists
          if (i + 1 >= argc) {
            cerr << "no monitor" << endl;
            exit(1);
          }
          i += 1; // Move to the monitor argument

          if (find(Config::getInstance().monitors.begin(),
                   Config::getInstance().monitors.end(),
                   argv[i]) != Config::getInstance().monitors.end()) {
            string str(argv[i]);
            setwallpaper(*stat0, {str});
          }
        } else {
          cerr << "not a name of wallpaper" << endl;
          exit(1);
        }
      }
      i += 1; // Move past the last processed piece of the "-s" sequence
    } else if (strcmp(argv[i], "-a") == 0) {
      if (i + 1 >= argc) {
        // This remains out of absolute necessity to prevent a segmentation
        // fault
        cerr << "Error: -a requires an ID or nickname." << endl;
        exit(1);
      }

      size_t pos = 0;
      i += 1; // Move to the ID/Nickname argument

      uint64_t id = 0;
      bool is_numeric = false;

      try {
        id = stoull(argv[i], &pos);
        is_numeric = (pos == string(argv[i]).length());
      } catch (const invalid_argument &e) {
        // COMPLETELY SILENT: We don't print anything because it's just a text
        // nickname
        is_numeric = false;
      } catch (const out_of_range &e) {
        // COMPLETELY SILENT: Disregard numbers that overflow the integer size
        // boundaries
        is_numeric = false;
      }

      if (is_numeric) {
        vector<State> projects = read_we_projects();
        auto stat =
            find_if(projects.begin(), projects.end(), [id](const State &stol) {
              if (const auto *val = std::get_if<uint64_t>(&stol.path)) {
                return *val == id;
              }
              return false;
            });

        if (stat != projects.end()) {
          for (const string &str : Config::getInstance().monitors) {
            setwallpaper(*stat, {str});
          }
        }
      } else {
        string name = argv[i];
        auto stat0 = find_if(
            Config::getInstance().metadata.begin(),
            Config::getInstance().metadata.end(),
            [name](const State &stol0) { return stol0.nickname == name; });

        if (stat0 != Config::getInstance().metadata.end()) {
          for (const string &str : Config::getInstance().monitors) {
            setwallpaper(*stat0, {str});
          }
        }
      }

      i += 1;
    } else if (strcmp(argv[i], "-i") == 0) {
      killall_wallpapers();
      for (active &st : Config::getInstance().activemons) {
        if (find(Config::getInstance().monitors.begin(),
                 Config::getInstance().monitors.end(),
                 st.monitor.c_str()) != Config::getInstance().monitors.end()) {
          setwallpaper(st);
        }
      }
      i += 1;
    } else if (strcmp(argv[i], "-k") == 0) {
      killall_wallpapers();
      i += 1;
    } else {
      cout << "usage: cwallpaper <option>" << endl;
      cout << "options:\n -i: init/autostart\n -p: print wallpapers\n -a "
              "id/nickname: set the specified wallpaper on all monitors\n -s "
              "id/nickname monitor: set the specified wallpaper on specific "
              "monitor \n"
              "--span, span one wallpaper on multiple displays, place before "
              "and use with -s/-a\n"
              "-k: kill all active wallpaper instances\n"
           << endl;
      cout << "example:\n cwallpaper -s hyprlandwall2 DP-1" << endl;
      exit(0);
    }
  }
  write_wallpapers(Config::getInstance().metadata,
                   Config::getInstance().activemons);
  return 0; // FIX: Correctly placed
            // outside the loop block!
}