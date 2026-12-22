#include <cstdint>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <string>
#include <variant>
#include <vector>
#pragma once

using namespace std;
NLOHMANN_JSON_NAMESPACE_BEGIN

template <typename T, typename... Ts>
void variant_from_json(const nlohmann::json &j, std::variant<Ts...> &data) {
  try {
    data = j.get<T>();
  } catch (...) {
  }
}

template <typename... Ts> struct adl_serializer<std::variant<Ts...>> {
  static void to_json(nlohmann::json &j, const std::variant<Ts...> &data) {
    std::visit([&j](const auto &v) { j = v; }, data);
  }

  static void from_json(const nlohmann::json &j, std::variant<Ts...> &data) {
    (variant_from_json<Ts>(j, data), ...);
  }
};

NLOHMANN_JSON_NAMESPACE_END

nlohmann::json get_colors();

struct State {
  variant<uint64_t, string> path;
  string type;
  string nickname;
  string preview;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(State, path, type, nickname, preview);

struct active {
  uint64_t id;
  string name;
  string type;
  string monitor;
  string path;
};

struct wallspan {
  State state;
  vector<string> monitors;
};

vector<State> read_wallpapers();
void write_wallpapers(const vector<State> &metadata,
                      const vector<active> &active);

vector<State> read_we_projects();

nlohmann::json export_weproj();

vector<active> read_Active();
