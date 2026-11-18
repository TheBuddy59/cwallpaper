#include "config.h"
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

bool deleteColorPallet(const std::string &name) {
  std::string filename =
      Config::getInstance().color_pallet_path + name + ".json";
  std::filesystem::remove(filename);
  return true;
}

void purgeSandboxFolder() {
  const std::filesystem::path sandbox_path = "/tmp/wal_sandbox";

  try {
    // Only attempt deletion if the target path exists
    if (std::filesystem::exists(sandbox_path)) {
      // remove_all recursively deletes all subfolders, templates, and files
      std::uintmax_t deleted_count = std::filesystem::remove_all(sandbox_path);

      std::cout << "[CLEANUP] Sandbox directory successfully purged. Removed "
                << deleted_count << " files/directories.\n"
                << std::endl;
    } else {
      std::cout << "[CLEANUP] Sandbox path does not exist. Nothing to clear.\n";
    }
  } catch (const std::filesystem::filesystem_error &e) {
    // Catches OS edge cases, like permission conflicts or sudden file locks
    std::cerr << "[CLEANUP ERROR] Failed to safely delete sandbox: " << e.what()
              << "\n"
              << std::endl;
  }
}

bool createColorPallet(const std::string &path, const std::string &name) {
  pid_t pid = fork();

  if (pid < 0) {
    return false;
  } else if (pid == 0) {
    setenv("XDG_CACHE_HOME", std::string("/tmp/wal_sandbox").c_str(), 1);
    std::vector<std::string> command_list;
    std::istringstream stream(Config::getInstance().pywal_gen_command);
    std::string word;

    while (stream >> word) {
      if (word == "{path}") {
        command_list.push_back(path);
      } else if (word == "{name}") {
        command_list.push_back(name);
      } else {
        command_list.push_back(word);
      }
    }

    // convert vector to argv
    std::vector<char *> argv;
    for (auto &str : command_list) {
      argv.push_back(&str[0]);
    }
    argv.push_back(nullptr);
    if (!argv.empty() && argv[0] != nullptr) {
      execvp(argv[0], argv.data());
      std::perror("Failed to run pywal");
    }
    return true;
  } else {
    int status;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status)) {
      int exit_code = WEXITSTATUS(status);
      if (exit_code == 0) {
        purgeSandboxFolder();
        if (!std::filesystem::exists(Config::getInstance().HOME +
                                     "/.config/wallpaper-manager/" + name +
                                     "/")) {
          std::filesystem::create_directory(Config::getInstance().HOME +
                                            "/.config/wallpaper-manager/" +
                                            name + "/");
        }
        if (!std::filesystem::exists(Config::getInstance().HOME +
                                     "/.config/wallpaper-manager/" + name +
                                     "/colorscheme.json")) {
          std::filesystem::create_symlink(
              Config::getInstance().color_pallet_path + "/" + name + ".json",
              Config::getInstance().HOME + "/.config/wallpaper-manager/" +
                  name + "/colorscheme.json");
        }
        if (!path.empty()) {
          std::filesystem::create_symlink(
              path, Config::getInstance().HOME + "/.config/wallpaper-manager/" +
                        name + "/preview");
        }
        return true;
      } else {
        std::cerr << "pywall exited with error: " << exit_code << "\n";
      }
    } else if (WIFSIGNALED(status)) {
      std::cerr << "pywall killed by system signal unexpectedly";
    }
    purgeSandboxFolder();
    return false;
  }
}

bool applyColorPallet(const State &name, bool retry = true) {
  pid_t pid = fork();

  if (pid < 0) {
    return false;
  } else if (pid == 0) {
    std::vector<std::string> command_list;
    std::istringstream stream(Config::getInstance().pywal_apply_command);
    std::string word;

    while (stream >> word) {
      if (word == "{name}") {
        command_list.push_back(name.nickname);
      } else {
        command_list.push_back(word);
      }
    }
    std::vector<char *> argv;
    for (auto &str : command_list) {
      argv.push_back(&str[0]);
    }
    argv.push_back(nullptr);
    if (!argv.empty() && argv[0] != nullptr) {
      execvp(argv[0], argv.data());
      std::perror("Failed to run pywal");
    }
    return true;
  } else {
    int status;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status)) {
      int exit_code = WEXITSTATUS(status);
      if (exit_code == 0) {
        std::filesystem::remove(Config::getInstance().HOME +
                                "/.config/wallpaper-manager/active_theme.json");
        std::filesystem::create_symlink(
            Config::getInstance().color_pallet_path + "/" + name.nickname +
                ".json",
            Config::getInstance().HOME +
                "/.config/wallpaper-manager/active_theme.json");
        return true;
      } else if (exit_code == 1) {
        std::cerr << "pywall exited with error: " << exit_code << "\n";
        if (retry) {
          cerr << "trying to re/gen color profile" << endl;
          createColorPallet(name.preview, name.nickname);
          applyColorPallet(name, false);
        }
      } else {
        std::cerr << "pywall exited with error: " << exit_code << "\n";
      }
    } else if (WIFSIGNALED(status)) {
      std::cerr << "pywall killed by system signal unexpectedly";
    }
    return false;
  }
}