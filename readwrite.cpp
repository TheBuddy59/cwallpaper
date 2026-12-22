#include "readwrite.h"
#include "config.h"
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <ostream>
#include <string>
#include <sys/types.h>
#include <variant>
#include <vector>

using namespace std;
using json = nlohmann::json;
namespace fs = filesystem;

json export_weproj() {
  vector<State> projs = read_we_projects();
  json item = json::array();
  for (auto &proj : projs) {
    item.push_back(proj);
  }
  cout << item.dump() << endl;
  return item;
}

nlohmann::json get_colors() {
  if (!std::filesystem::exists(
          Config::getInstance().HOME +
          "/.config/wallpaper-manager/active_theme.json")) {
    return json{{"checksum", "None"},
                {"wallpaper", "None"},
                {"alpha", 100},
                {"special",
                 {{"background", "#073642"},
                  {"foreground", "#fdf6e3"},
                  {"cursor", "#dc322f"}}},
                {"colors",
                 {{"color0", "#073642"},
                  {"color1", "#dc322f"},
                  {"color2", "#859900"},
                  {"color3", "#b58900"},
                  {"color4", "#268bd2"},
                  {"color5", "#d33682"},
                  {"color6", "#2aa198"},
                  {"color7", "#eee8d5"},
                  {"color8", "#6c7c80"},
                  {"color9", "#dc322f"},
                  {"color10", "#859900"},
                  {"color11", "#b58900"},
                  {"color12", "#268bd2"},
                  {"color13", "#d33682"},
                  {"color14", "#2aa198"},
                  {"color15", "#eee8d5"}}}};
    ;
  } else {
    ifstream indata(Config::getInstance().HOME +
                    "/.config/wallpaper-manager/active_theme.json");
    if (!indata.is_open()) {
      cerr << "Failed to open config" << endl;
    }
    try {
      return json::parse(indata);
    } catch (json::parse_error &e) {
      cerr << "json error, missing or incorrect field: " << e.what() << endl;
    }
  }
  return json{{"checksum", "None"},
              {"wallpaper", "None"},
              {"alpha", 100},
              {"special",
               {{"background", "#073642"},
                {"foreground", "#fdf6e3"},
                {"cursor", "#dc322f"}}},
              {"colors",
               {{"color0", "#073642"},
                {"color1", "#dc322f"},
                {"color2", "#859900"},
                {"color3", "#b58900"},
                {"color4", "#268bd2"},
                {"color5", "#d33682"},
                {"color6", "#2aa198"},
                {"color7", "#eee8d5"},
                {"color8", "#6c7c80"},
                {"color9", "#dc322f"},
                {"color10", "#859900"},
                {"color11", "#b58900"},
                {"color12", "#268bd2"},
                {"color13", "#d33682"},
                {"color14", "#2aa198"},
                {"color15", "#eee8d5"}}}};
  ;
}

vector<active> read_Active() {
  vector<active> activevect;
  json activedata;
  string path = Config::getInstance().HOME;
  // read file as json
  ifstream MetadataFile(path + "/.config/wallpaper-manager/metadata.json");
  if (!MetadataFile.is_open()) {
    cerr << "Failed to open config" << endl;
  }
  try {
    activedata = json::parse(MetadataFile)["activedata"].get<json>();
  } catch (const json::parse_error &e) {
    cerr << "Parse error: " << e.what() << endl;
  }
  MetadataFile.close();
  try {
    for (const auto &item : activedata.items()) {
      if (item.key().find("span_") != variant_npos) {
        wallspan sp;
        sp.state = item.value()["state"].get<State>();
        sp.monitors = item.value()["monitors"].get<vector<string>>();
      } else {
        active temp;
        temp.monitor = item.key();
        temp.type = item.value()["type"].get<string>();
        if (temp.type == "wallpaperengine") {
          temp.id = item.value()["id"].get<uint64_t>();
          temp.path = "";
        } else {
          temp.id = 0;
          temp.path = item.value()["path"].get<string>();
        }
        temp.name = item.value()["name"].get<string>();
        activevect.push_back(temp);
      }
    }
  } catch (json::parse_error &e) {
    cerr << "json error, missing or incorrect field: " << e.what() << endl;
  }
  return activevect;
}

vector<State> read_wallpapers() {
  // define variables
  vector<State> metadata;
  json json_data;
  string path = Config::getInstance().HOME;
  // read file as json
  ifstream MetadataFile(path + "/.config/wallpaper-manager/metadata.json");
  if (!MetadataFile.is_open()) {
    cerr << "Failed to open config" << endl;
  }
  try {
    json_data = json::parse(MetadataFile)["data"].get<json>();
  } catch (const json::parse_error &e) {
    cerr << "Parse error: " << e.what() << endl;
  }
  MetadataFile.close();
  // start parsing
  try {
    for (auto &item : json_data) {
      State s;
      if (item.contains("path")) {
        s.path = item["path"].get<string>();
      } else if (item.contains("id")) {
        s.path = item["id"].get<uint64_t>();
      } else {
        item["null"].get<int>();
      }
      s.type = item["type"].get<string>();
      s.nickname = item["nickname"].get<string>();
      if (item.contains("preview")) {
        s.preview = item["preview"].get<string>();
      }
      metadata.push_back(s);
    }
  } catch (json::parse_error &e) {
    cerr << "json error, missing or incorrect field: " << e.what() << endl;
  }
  return metadata;
}

void write_wallpapers(const vector<State> &metadata,
                      const vector<active> &activedata) {
  string output = "{\n  \"activedata\":{\n";
  for (size_t i = 0; i < activedata.size(); i++) {
    json j_item;
    j_item["id"] = activedata[i].id;
    j_item["name"] = activedata[i].name;
    j_item["type"] = activedata[i].type;
    j_item["path"] = activedata[i].path;
    output += "\"" + activedata[i].monitor + "\"" + ":" + j_item.dump();
    if (i < activedata.size() - 1) {
      output += ",\n";
    } else if (Config::getInstance().wallspans.size() > 0) {
      output += ",\n";
      for (const auto &wallspan : Config::getInstance().wallspans) {
        json j_item;
        j_item["state"] = wallspan.state;
        j_item["monitors"] = wallspan.monitors;
        output += "\"" + string("span_") + wallspan.state.nickname + "\"" +
                  ":" + j_item.dump();
      }
    } else {
      output += "\n";
    }
  }
  output += "},\n \"data\":[\n";

  for (size_t i = 0; i < metadata.size(); ++i) {
    const auto &item = metadata[i];

    // 1. Create a temporary json object for just this one item
    json j_item;
    j_item["type"] = item.type;
    j_item["nickname"] = item.nickname;
    j_item["preview"] = item.preview;

    // 2. Safely extract the variant
    if (holds_alternative<string>(item.path)) {
      j_item["path"] = get<string>(item.path);
    } else if (holds_alternative<uint64_t>(item.path)) {
      j_item["id"] = get<uint64_t>(item.path);
    }

    // 3. Dump the single item with an indentation of 4 spaces
    // We add a helper prefix to indent the entire block inside our main array
    // string
    output += "    " + j_item.dump(4);

    // 4. Handle trailing commas: add a comma if it's NOT the last item
    if (i < metadata.size() - 1) {
      output += ",\n";
    } else {
      output += "\n";
    }
  }

  output += "]\n}";

  // Optional: Save it directly back to the file
  string path = Config::getInstance().HOME;
  ofstream OutFile(path + "/.config/wallpaper-manager/metadata.json");
  if (OutFile.is_open()) {
    OutFile << output;
    OutFile.close();
  }
  Config::getInstance().colors = get_colors();
}

vector<State> read_we_projects() {
  vector<State> papers;
  string we_path = Config::getInstance().wallpaper_engine_path;
  json json_data;
  if (!fs::exists(we_path) || !fs::is_directory(we_path)) {
    std::cerr << "Root directory does not exist or is not a folder.\n";
  }
  for (auto &project : fs::directory_iterator(we_path)) {
    if (filesystem::is_regular_file(project.path().string() +
                                    "/project.json")) {
      ifstream projectfile(project.path().string() + "/project.json");
      if (!projectfile.is_open()) {
        continue;
      }
      try {
        json_data = json::parse(projectfile);
      } catch (const json::parse_error &e) {
        cerr << "Parse error: " << e.what() << endl;
        continue;
      }
      projectfile.close();
      if (json_data.contains("dependency")) {
        continue;
      }
      State temp;
      string type = json_data["type"].get<string>();
      if (type != "scene" && type != "video" && type != "Scene" &&
          type != "Video") {
        continue;
      }
      temp.nickname = json_data["title"].get<string>();
      temp.path = static_cast<uint64_t>(std::stoull(project.path().filename()));
      temp.preview = we_path +
                     (holds_alternative<uint64_t>(temp.path)
                          ? to_string(get<uint64_t>(temp.path))
                          : get<string>(temp.path)) +
                     "/" + json_data["preview"].get<string>();
      temp.type = "wallpaperengine";
      papers.push_back(temp);
    }
  }

  return papers;
}