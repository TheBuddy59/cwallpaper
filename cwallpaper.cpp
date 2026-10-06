#include "changewp.h"
#include "colorpallet.h"
#include "config.h"
#include "readwrite.h"
#include <cstdint>
#include <iostream>
#include <nlohmann/json.hpp>
#include <string>
#include <sys/types.h>
#include <variant>
#include <vector>

using namespace std;
using json = nlohmann::json;

void print_metadata(vector<State> data) {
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

int main() {
  Config::getInstance().init();
  Config::getInstance().loadFile();
  cout << Config::getInstance().metadata[0].nickname << " "
       << &Config::getInstance().monitors << endl;
  // setwallpaper(read_we_projects()[5], Config::getInstance().monitors[0]);
  // setwallpaper(Config::getInstance().activemons[0]);
  // write_wallpapers(Config::getInstance().metadata,
  //                  Config::getInstance().activemons);
  export_weproj();
  return 0;
}