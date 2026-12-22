#include "changewp.h"
#include "colorpallet.h"
#include "config.h"
#include "readwrite.h"
#include <algorithm>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <dirent.h>
#include <fstream>
#include <glob.h>
#include <iostream>
#include <signal.h>
#include <sstream>
#include <string>
#include <sys/types.h>
#include <unistd.h>
#include <variant>
#include <vector>

void setwallpaper(const State &state, const vector<string> &monitors) {
  killall_wallpapers(monitors);
  pid_t pid = fork();
  if (pid < 0) {
    cout << "oom" << endl;
    exit(1);
  } else if (pid == 0) {
    pid_t pid = fork();
    if (pid < 0) {
      cout << "oom" << endl;
    } else if (pid > 0) {
      _exit(0);
    } else if (pid == 0) {
      setsid();
      vector<string> command_list;
      istringstream stream;
      string word;
      if (state.type == "image") {
        for (const auto &monitor : monitors) {
          stream = istringstream(Config::getInstance().image_command);
          while (stream >> word) {
            if (word == "{display}") {
              command_list.push_back(monitor);
            } else if (word == "{path}") {
              if (holds_alternative<string>(state.path)) {
                command_list.push_back(get<string>(state.path));
              } else {
                cerr << "wrong type" << endl;
                exit(1);
              }
            } else {
              command_list.push_back(word);
            }
          }
        }
      } else if (state.type == "video") {
        stream = istringstream(Config::getInstance().video_command);
        for (const auto &monitor : monitors) {
          while (stream >> word) {
            if (word == "{opts}") {
              command_list.push_back(Config::getInstance().mpv_paper_options);
            } else if (word == "{display}") {
              command_list.push_back(monitor);
            } else if (word == "{path}" &&
                       holds_alternative<string>(state.path)) {
              command_list.push_back(get<string>(state.path));
            } else {
              command_list.push_back(word);
            }
          }
        }
      } else {
        if (holds_alternative<uint64_t>(state.path)) {
          stream =
              istringstream(Config::getInstance().wallpaper_engine_command);
        } else {
          cerr << "type unsupported" << endl;
          exit(1);
        }

        while (stream >> word) {
          if (word == "{id}") {
            command_list.push_back(to_string(get<uint64_t>(state.path)));
          } else if (word == "{display}") {
            if (!Config::getInstance().span) {
              for (uint x = 0; x < monitors.size(); x++) {
                command_list.push_back("--screen-root");
                command_list.push_back(monitors[x]);
              }
            } else {
              command_list.push_back("--screen-span");
              string temp;
              for (uint x = 0; x < monitors.size(); x++) {
                if (x == 0) {
                  temp += monitors[x];
                } else {
                  temp += ("," + monitors[x]);
                }
              }
              command_list.push_back(temp);
            }
          } else {
            command_list.push_back(word);
          }
        }
      }

      applyColorPallet(state);
      vector<char *> argv;
      for (auto &str : command_list) {
        argv.push_back(&str[0]);
      }
      argv.push_back(nullptr);
      if (!argv.empty() && argv[0] != nullptr) {
        execvp(argv[0], argv.data());
      }
    }
  }
  if (!Config::getInstance().span) {
    for (const auto &monitor : monitors) {
      active temp;
      temp.type = state.type;
      if (holds_alternative<string>(state.path)) {
        temp.path = get<string>(state.path);
        temp.id = 0;
      } else {
        temp.id = get<uint64_t>(state.path);
        temp.path = "";
      }
      temp.monitor = monitor;
      temp.name = state.nickname;
      auto it = std::find_if(
          Config::getInstance().activemons.begin(),
          Config::getInstance().activemons.end(),
          [&temp](const active &a) { return a.monitor == temp.monitor; });

      if (it != Config::getInstance().activemons.end()) {
        *it = temp; // replace the old active with temp
      } else {
        Config::getInstance().activemons.push_back(
            temp); // no match, add new entry
      }
    }
  } else {
    wallspan sp;
    sp.state = state;
    sp.monitors = monitors;
    Config::getInstance().wallspans.clear();
    Config::getInstance().wallspans.push_back(sp);
  }
}

void setwallpaper(const active &item) {
  State temp;
  temp.nickname = item.name;
  if (item.type == "wallpaperengine") {
    temp.path = item.id;
  } else {
    temp.path = item.path;
  }
  temp.type = item.type;
  setwallpaper(temp, {item.monitor});
}

void exec_cmd(const string command) {
  vector<string> tokens;
  stringstream ss(command);
  string token;
  while (ss >> token) {
    tokens.push_back(token);
  }
  if (tokens.empty()) {
    cerr << "Error: no_cmd" << endl;
    return;
  }
  vector<char *> argv;
  for (auto &t : tokens) {
    argv.push_back(&t[0]);
  }
  argv.push_back(nullptr);

  pid_t pid = fork();
  if (pid < 0) {
    cerr << "fork failed, are we out of memory?" << endl;
  } else if (pid == 0) {
    setsid();
    execv(argv[0], argv.data());
    std::cerr << "process failed to run" << endl;
    std::exit(1);
  }
  cout << "fin";
  return;
}

void killall_wallpapers() {
  killProcesses("linux-wallpaperengine");
  killProcesses("swaybg");
  killProcesses("mpvpaper");
}

void killall_wallpapers(vector<string> monitors) {
  for (const auto &monitor : monitors) {
    killProcesses("linux-wallpaperengine", monitor);
    killProcesses("swaybg", monitor);
    killProcesses("mpvpaper", monitor);
  }
}

void kill_wallpaper(active tokill) {
  killProcesses(tokill.type == "wallpaperengine" ? "linux-wallpaperengine"
                : tokill.type == "video"         ? "mpvpaper"
                                                 : "swaybg",
                tokill.monitor);
}

// Helper to check if a directory entry name is purely numeric (a PID)
bool isPid(const std::string &str) {
  return !str.empty() && std::all_of(str.begin(), str.end(), ::isdigit);
}

// Struct to hold separated process identity information
struct ProcessDetails {
  std::string binaryName;
  std::vector<std::string> args;
};

// Reads full argv from /proc/[pid]/cmdline and parses binary name and
// individual arguments
ProcessDetails getProcessDetails(const std::string &pid) {
  ProcessDetails details;
  std::ifstream cmdlineFile("/proc/" + pid + "/cmdline", std::ios::binary);
  if (!cmdlineFile) {
    return details;
  }

  std::string arg;
  bool isFirst = true;

  // /proc/[pid]/cmdline is null-separated ('\0') between each argument
  while (std::getline(cmdlineFile, arg, '\0')) {
    if (isFirst) {
      // Extract just the filename/basename from argv[0]
      size_t lastSlash = arg.find_last_of('/');
      if (lastSlash != std::string::npos) {
        details.binaryName = arg.substr(lastSlash + 1);
      } else {
        details.binaryName = arg;
      }
      isFirst = false;
    } else {
      details.args.push_back(arg);
    }
  }
  return details;
}

void killProcesses(const std::string &targetBinary,
                   const std::string &targetArg) {
  DIR *dir = opendir("/proc");
  if (!dir) {
    std::perror("Failed to open /proc");
    return;
  }

  struct dirent *entry;
  int killedCount = 0;

  while ((entry = readdir(dir)) != nullptr) {
    if (entry->d_type == DT_DIR && isPid(entry->d_name)) {
      std::string pidStr = entry->d_name;
      ProcessDetails proc = getProcessDetails(pidStr);

      // 1. Check if the binary name matches
      if (proc.binaryName == targetBinary) {

        // 2. Check if any of the process arguments contain the targeted
        // substring
        bool argMatchFound = false;
        if (targetArg != "") {
          for (const auto &argument : proc.args) {
            if (argument.find(targetArg) != std::string::npos) {
              argMatchFound = true;
              break;
            }
          }
        } else {
          argMatchFound = true;
        }
        if (argMatchFound) {
          pid_t pid = std::stoi(pidStr);
          if (pid == getpid())
            continue; // Prevent self-termination

          if (kill(pid, SIGKILL) == 0) {
            std::cout << "Successfully killed PID " << pid << " ("
                      << proc.binaryName << ") containing argument \""
                      << targetArg << "\"\n";
            killedCount++;
          } else {
            std::perror(("Failed to kill PID " + pidStr).c_str());
          }
        }
      }
    }
  }
  closedir(dir);
  std::cout << "Action complete. Total processes signaled: " << killedCount
            << "\n";
}