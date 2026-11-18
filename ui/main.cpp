#include "config.h"
#include "cwallui.h"
#include <QApplication>
#include <iterator>
#include <vector>

#include "readwrite.h"

int main(int argc, char *argv[]) {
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