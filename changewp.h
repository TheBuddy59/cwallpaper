#pragma once

#include "readwrite.h"

using namespace std;

void killall_wallpapers();

void killall_wallpapers(string monitor);

void kill_wallpaper(active tokill);

void setwallpaper(const State &state, const string &monitor);

void setwallpaper(const active &item);

void exec_cmd(const string command);

void killProcesses(const string &targetBinary,
                   const std::string &targetArg = "");
