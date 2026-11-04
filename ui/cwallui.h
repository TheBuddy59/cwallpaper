#pragma once
#include "readwrite.h"
#include <QGridLayout>
#include <QScrollArea>
#include <QWidget>
#include <vector>

class ShellWindow : public QWidget {
  Q_OBJECT

public:
  explicit ShellWindow(QWidget *parent = nullptr);
  virtual ~ShellWindow() = default;

  void getWallpapers(std::vector<State> userWallpapers,
                     std::vector<active> activeWallpapers);

private:
  void initWaylandLayerShell();
  std::vector<State> m_userWallpapers;
  std::vector<active> m_activeWallpapers;
  QScrollArea *m_scrollArea = nullptr;
  void smoothEnsureWidgetVisible(QScrollArea *scrollArea, QWidget *childWidget,
                                 int durationMs = 500);
  QGridLayout *m_gridLayout;
  // Track which widget is currently selected
  void selectNewCard(QWidget *newCard); // Helper function to handle switching
  QWidget *currentSelectedCard = nullptr;
  bool eventFilter(QObject *watched, QEvent *event);
};