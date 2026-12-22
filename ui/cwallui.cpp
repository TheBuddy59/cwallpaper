#include "cwallui.h"
#include "config.h"
#include "readwrite.h"
#include <LayerShellQt/window.h>
#include <QCheckBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyle>
#include <QVBoxLayout>
#include <QWindow>
#include <changewp.h>
#include <colorpallet.h>
#include <qboxlayout.h>
#include <qcheckbox.h>
#include <qdebug.h>
#include <qlabel.h>
#include <qnamespace.h>
#include <qobject.h>
#include <qpa/qplatformnativeinterface.h>
#include <qpushbutton.h>
#include <qscrollarea.h>
#include <qsize.h>
#include <qsizepolicy.h>
#include <qwidget.h>
#include <unistd.h>

ShellWindow::ShellWindow(QWidget *parent) : QWidget(parent) {
  this->setAttribute(Qt::WA_TranslucentBackground);
  this->setWindowFlags(Qt::FramelessWindowHint);
  this->setStyleSheet("QWidget {"
                      "  background-color: transparent;"
                      "  border-radius: 15px;"
                      "}");
  this->createWinId();
  this->resize(1200, 820);
  QWindow *winHandle = this->windowHandle();

  if (winHandle) {
    LayerShellQt::Window *layerWindow = LayerShellQt::Window::get(winHandle);
    if (layerWindow) {
      layerWindow->setLayer(LayerShellQt::Window::LayerTop);
      layerWindow->setKeyboardInteractivity(
          LayerShellQt::Window::KeyboardInteractivityOnDemand);
      layerWindow->setAnchors(LayerShellQt::Window::Anchors(0));
      layerWindow->setDesiredSize(QSize(1200, 820));
      layerWindow->setWantsToBeOnActiveScreen(true);
    }
  }
  QVBoxLayout *mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(0, 0, 0, 0);
  QWidget *container = new QWidget(this);
  container->setObjectName("MainContainer");
  QString color(string(Config::getInstance()
                           .colors["special"]
                           .get<nlohmann::json>()["background"]
                           .get<string>())
                    .substr(1)
                    .c_str());
  container->setStyleSheet("QWidget#MainContainer {"
                           "  background-color: #ff" +
                           color +
                           ";"
                           "  border-radius: 15px;"
                           "}");

  mainLayout->addWidget(container);

  // main gridview starts here
  QVBoxLayout *containerLayout = new QVBoxLayout(container);
  containerLayout->setContentsMargins(5, 5, 5, 5);

  QScrollArea *monitorscroll = new QScrollArea(container);
  monitorscroll->setObjectName("Horizontal_scroll");
  monitorscroll->setWidgetResizable(true);
  monitorscroll->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
  monitorscroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  monitorscroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  monitorscroll->viewport()->installEventFilter(this);
  QWidget *moncont = new QWidget(monitorscroll);
  moncont->setObjectName(QString::fromStdString("monitorsel"));
  moncont->setStyleSheet(
      "QWidget#monitorsel {"
      "  background-color: " +
      QString::fromStdString(Config::getInstance()
                                 .colors["colors"]
                                 .get<nlohmann::json>()["color8"]
                                 .get<string>()) +
      ";"
      "  border-radius: 10px;"
      "}");
  moncont->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

  QHBoxLayout *monitor_box = new QHBoxLayout(moncont);
  monitor_box->setContentsMargins(0, 0, 0, 0);
  monitor_box->setSizeConstraint(QLayout::SetMinAndMaxSize);
  monitorscroll->setWidget(moncont);
  monitorscroll->setFixedHeight(24);

  if (Config::getInstance().monitors.size() > 1) {
    for (int x = 0; x < Config::getInstance().monitors.size(); x++) {
      QCheckBox *cbox = new QCheckBox(
          QString::fromStdString(Config::getInstance().monitors.at(x)),
          moncont);
      cbox->setObjectName(QString::fromStdString("monitorcheck"));
      cbox->installEventFilter(this);
      cbox->setStyleSheet(
          "QCheckBox#monitorcheck{"
          "color: #cdd6f4;"
          "font-size: 14px;"
          "font-weight: bold;"
          "background: transparent;"
          "border-radius: 10px;"
          "}"
          "QCheckBox::indicator {"
          "    background-color: #2e3440;" // Dark grey/blue background for the
                                           // box
          "    border: 2px solid #4c566a;" // Border color around the box
          "    border-radius: 4px;"        // Rounded corners
          "    width: 16px;"               // Width of the box
          "    height: 16px;"              // Height of the box
          "}"
          "QCheckBox::indicator:hover {"
          "    border: 2px solid #81a1c1;" // Highlight color on hover
          "}"
          "QCheckBox::indicator:checked {"
          "    background-color: #88c0d0;" // Background color when checked
          "}");
      monitor_box->addWidget(cbox);
    }
    m_monitor_box = monitor_box;
  } else {
    QLabel *monLabel = new QLabel(
        QString::fromStdString(Config::getInstance().monitors[0]), moncont);
    monLabel->setStyleSheet(
        "QLabel{"
        "color: " +
        QString::fromStdString(Config::getInstance()
                                   .colors["special"]
                                   .get<nlohmann::json>()["foreground"]
                                   .get<string>()) +
        ";"
        "font-size: 14px;"
        "font-weight: bold;"
        "background: transparent;"
        "border-radius: 10px;"
        "}");
    monitor_box->addWidget(monLabel);
  }
  QPushButton *exit = new QPushButton(moncont);
  exit->setObjectName("exit");
  exit->setText("Exit");
  exit->installEventFilter(this);
  exit->setMinimumWidth(50);
  exit->setStyleSheet(
      "QPushButton#exit{"
      "color: #cdd6f4;"
      "background-color: #3e4450;" // Dark grey/blue
                                   // background for the box
      "border: 2px solid;"
      "border-color #4c566a;" // Border color around the box
      "border-radius: 4px;"   // Rounded corners
      "width: 16px;"          // Width of the box
      "height: 16px;"         // Height of the box
      "}"
      "QPushButton#exit:hover {"
      "    background-color: #2e3440;" // Highlight color on hover
      "}"
      "QPushButton#exit:pressed {"
      "    background-color: #000000;" // Background color when checked
      "}");
  monitor_box->addWidget(exit);
  containerLayout->addWidget(monitorscroll);

  QScrollArea *m_scrollArea = new QScrollArea(container);
  m_scrollArea->setWidgetResizable(
      true); // Forces the grid to scale fluidly with contents
  m_scrollArea->setStyleSheet(
      "QScrollArea { background: transparent; border: none; }"
      "QScrollBar:vertical {"
      "    background: #2b2b2b;"
      "    width: 10px;"
      "    border-radius: 5px;"
      "}"
      "QScrollBar::handle:vertical {"
      "    background: " +
      QString::fromStdString(Config::getInstance()
                                 .colors["special"]
                                 .get<nlohmann::json>()["cursor"]
                                 .get<string>()) +
      ";"
      "    border-radius: 5px;"
      "}"
      "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
      "    height: 0px;"
      "}");
  containerLayout->addWidget(m_scrollArea);

  // underlying canvas surface
  QWidget *scrollContent = new QWidget();
  scrollContent->setStyleSheet("background: transparent;");
  m_scrollArea->setWidget(scrollContent);

  // main grid layout engine
  m_gridLayout = new QGridLayout(scrollContent);
  m_gridLayout->setSpacing(
      20); // Uniform spacing pixels between grid rows/columns
  m_gridLayout->setAlignment(Qt::AlignTop | Qt::AlignLeft);
  ShellWindow::m_scrollArea = m_scrollArea;
  // main gridview ends here
}

bool ShellWindow::eventFilter(QObject *watched, QEvent *event) {
  cardWidget *hoveredWidget = qobject_cast<cardWidget *>(watched);

  if (hoveredWidget && hoveredWidget->objectName() == "CardContainer") {
    if (event->type() == QEvent::HoverEnter) {
      selectNewCard(hoveredWidget);
      hoveredWidget->setFocus();
      return true;
    }
    if (event->type() == QEvent::KeyPress) {
      QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
      int index = m_gridLayout->indexOf(hoveredWidget);
      if (index == -1)
        return QWidget::eventFilter(watched, event);

      int row, column, rowSpan, colSpan;
      m_gridLayout->getItemPosition(index, &row, &column, &rowSpan, &colSpan);

      int targetRow = row;
      int targetCol = column;
      const int maxColumns = 4;

      switch (keyEvent->key()) {
      case Qt::Key_Escape:
        _exit(0);
        break;
      case Qt::Key_Left:
        targetCol--;
        if (targetCol < 0) {
          if (targetRow > 0) {
            targetRow--;
            targetCol = maxColumns - 1;
          } else
            return true;
        }
        break;
      case Qt::Key_Right:
        targetCol++;
        if (targetCol >= maxColumns) {
          targetRow++;
          targetCol = 0;
        }
        break;
      case Qt::Key_Up:
        if (targetRow > 0)
          targetRow--;
        else
          return true;
        break;
      case Qt::Key_Down:
        targetRow++;
        break;
      case Qt::Key_Return:
      case Qt::Key_Enter:
        qDebug() << "Wallpaper Selected via Keyboard Enter key!";
        if (Config::getInstance().monitors.size() > 1) {
          for (int x = 0; x < m_monitor_box->count(); x++) {
            QCheckBox *item =
                qobject_cast<QCheckBox *>(m_monitor_box->itemAt(x)->widget());
            if (item && item->isChecked()) {
              setwallpaper(hoveredWidget->getState(),
                           {item->text().toStdString()});
              write_wallpapers(Config::getInstance().metadata,
                               Config::getInstance().activemons);
            }
          }
        } else {
          setwallpaper(hoveredWidget->getState(),
                       {Config::getInstance().monitors[0]});
          write_wallpapers(Config::getInstance().metadata,
                           Config::getInstance().activemons);
        }
      default:
        return QWidget::eventFilter(watched, event);
      }

      QLayoutItem *targetItem =
          m_gridLayout->itemAtPosition(targetRow, targetCol);
      if (targetItem && targetItem->widget()) {
        QWidget *nextCard = targetItem->widget();
        selectNewCard(nextCard);
        nextCard->setFocus();
        if (m_scrollArea) {
          smoothEnsureWidgetVisible(m_scrollArea, nextCard);
        }
      }
      return true; // Key handled completely
    } else if (event->type() == QEvent::MouseButtonPress) {
      // 2. Cast the generic QEvent to a QMouseEvent
      auto *mouseEvent = static_cast<QMouseEvent *>(event);

      // 3. Verify if it was a Left Click
      if (mouseEvent->button() == Qt::LeftButton) {
        qDebug() << "Left click detected on object:" << watched->objectName();

        if (Config::getInstance().monitors.size() > 1) {
          for (int x = 0; x < m_monitor_box->count(); x++) {
            QCheckBox *item =
                qobject_cast<QCheckBox *>(m_monitor_box->itemAt(x)->widget());
            if (item && item->isChecked()) {
              setwallpaper(hoveredWidget->getState(),
                           {item->text().toStdString()});
              write_wallpapers(Config::getInstance().metadata,
                               Config::getInstance().activemons);
            }
          }
        } else {
          setwallpaper(hoveredWidget->getState(),
                       {Config::getInstance().monitors[0]});
          write_wallpapers(Config::getInstance().metadata,
                           Config::getInstance().activemons);
        }
        return false;
      }
    }
    if (event->type() == QEvent::HoverLeave) {
      return true;
    }
  } else {
    QPushButton *label = qobject_cast<QPushButton *>(watched);
    if (label) {
      if (event->type() == QEvent::MouseButtonPress) {
        // 2. Cast the generic QEvent to a QMouseEvent
        auto *mouseEvent = static_cast<QMouseEvent *>(event);

        // 3. Verify if it was a Left Click
        if (mouseEvent->button() == Qt::LeftButton) {
          _exit(0);
          return false;
        }
      }
    } else if (event->type() == QEvent::Wheel) {
      qDebug() << watched->objectName();
      if (auto *scrollArea = qobject_cast<QScrollArea *>(watched->parent())) {
        if (scrollArea->objectName() == "Horizontal_scroll") {
          auto *wheelEvent = static_cast<QWheelEvent *>(event);
          QScrollBar *hBar = scrollArea->horizontalScrollBar();

          // 1. Try Wayland/Touchpad high-precision pixel scrolling first
          QPoint pixelDelta = wheelEvent->pixelDelta();
          if (!pixelDelta.isNull()) {
            // Wayland touchpad scrolling typically outputs inverted matching
            // vectors. We consume the vertical component (y) to scroll
            // horizontally.
            hBar->setValue(hBar->value() - pixelDelta.y());
            event->accept();
            return true;
          }

          // 2. Fallback for traditional discrete mouse wheels
          QPoint angleDelta = wheelEvent->angleDelta();
          if (angleDelta.y() != 0) {
            // Standard mouse wheel steps are multiples of 120.
            // Dividing by 4 gives a smooth ~30px scroll stride per step
            // click.
            int scrollStep = angleDelta.y() / 4;
            hBar->setValue(hBar->value() - scrollStep);
            event->accept();
            return true;
          }
        }
      }
    }
    return QWidget::eventFilter(watched, event);
  }
  return QWidget::eventFilter(watched, event);
}
void ShellWindow::selectNewCard(QWidget *newCard) {
  if (currentSelectedCard == newCard)
    return;
  if (currentSelectedCard) {
    currentSelectedCard->setProperty("selected", false);
    currentSelectedCard->style()->unpolish(currentSelectedCard);
    currentSelectedCard->style()->polish(currentSelectedCard);
    currentSelectedCard->update();
  }
  currentSelectedCard = newCard;
  if (currentSelectedCard) {
    currentSelectedCard->setProperty("selected", true);
    currentSelectedCard->style()->unpolish(currentSelectedCard);
    currentSelectedCard->style()->polish(currentSelectedCard);
    currentSelectedCard->update();
  }
}

void ShellWindow::getWallpapers(std::vector<State> userWallpapers,
                                std::vector<active> activeWallpapers) {
  m_userWallpapers = userWallpapers;
  m_activeWallpapers = activeWallpapers;

  QLayoutItem *child;
  while ((child = m_gridLayout->takeAt(0)) != nullptr) {
    if (child->widget()) {
      child->widget()->deleteLater();
    }
    delete child;
  }

  const int columns = 4;
  int row = 0;
  int col = 0;
  for (auto &wallpaper : m_userWallpapers) {
    // cardWidget *card = new cardWidget();
    cardWidget *card = new cardWidget();
    card->setFixedSize(274, 205);
    card->setObjectName("CardContainer");
    card->setFocusPolicy(Qt::StrongFocus);
    card->setStyleSheet("cardWidget#CardContainer {"
                        "  background-color: #313244;"
                        "  border-radius: 10px;"
                        "}"
                        "cardWidget#CardContainer[selected='true'] {"
                        "  background-color: #111204;"
                        "}");
    card->setProperty("selected", false);
    card->installEventFilter(this);
    card->setAttribute(Qt::WA_Hover, true);
    card->setState(wallpaper);
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(8, 8, 8, 8);
    cardLayout->setSpacing(5);
    // thumbnails
    QLabel *imageLabel = new QLabel(card);
    imageLabel->setFixedSize(259, 150);
    imageLabel->setStyleSheet("border-radius: 6px; background-color: #11111b;");
    imageLabel->setAlignment(Qt::AlignCenter);

    QString previewPath = QString::fromStdString(wallpaper.preview);
    QPixmap pix(previewPath);
    if (!pix.isNull()) {
      imageLabel->setPixmap(pix.scaled(imageLabel->size(),
                                       Qt::KeepAspectRatioByExpanding,
                                       Qt::SmoothTransformation));
    } else {
      imageLabel->setText("No Preview");
      imageLabel->setStyleSheet("color: #a6adc8; font-size: 12px;");
    }
    cardLayout->addWidget(imageLabel);
    // text
    QLabel *textLabel =
        new QLabel(QString::fromStdString(wallpaper.nickname), card);
    textLabel->setStyleSheet("color: #cdd6f4; font-size: 14px; font-weight: "
                             "bold; background: transparent;");
    textLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    cardLayout->addWidget(textLabel);
    m_gridLayout->addWidget(card, row, col);
    col++;
    if (col >= columns) {
      col = 0;
      row++;
    }
  }

  return;
}

void ShellWindow::initWaylandLayerShell() {
  this->show();

  QWindow *window = this->windowHandle();
  if (window) {
    QPlatformNativeInterface *native = qApp->platformNativeInterface();

    void *surface = native->nativeResourceForWindow("surface", window);
    if (surface) {
    }
  }
}

#include <QPropertyAnimation>
#include <QScrollArea>
#include <QScrollBar>
#include <QWidget>

void ShellWindow::smoothEnsureWidgetVisible(QScrollArea *scrollArea,
                                            QWidget *childWidget,
                                            int durationMs) {
  if (!scrollArea || !childWidget)
    return;

  // 1. Calculate the position of the child widget relative to the scroll
  // area's inner widget
  QWidget *scrollWidget = scrollArea->widget();
  if (!scrollWidget)
    return;

  // Map the top-left corner of the target widget to the coordinate system
  // of the container content
  QPoint childPos = childWidget->mapTo(scrollWidget, QPoint(0, 0));

  // 2. Determine target positions centered or aligned within the viewport
  // Adjust these formulas if you prefer custom margins like the default
  // 50px in ensureWidgetVisible
  int targetX = childPos.x() -
                (scrollArea->viewport()->width() - childWidget->width()) / 2;
  int targetY = childPos.y() -
                (scrollArea->viewport()->height() - childWidget->height()) / 2;

  // Clamp the target values to the valid scroll bar ranges
  QScrollBar *hBar = scrollArea->horizontalScrollBar();
  QScrollBar *vBar = scrollArea->verticalScrollBar();

  targetX = qBound(hBar->minimum(), targetX, hBar->maximum());
  targetY = qBound(vBar->minimum(), targetY, vBar->maximum());

  // 3. Create and configure animations for the scrollbars
  // We animate the "value" property of each QScrollBar
  if (hBar->value() != targetX) {
    QPropertyAnimation *animX =
        new QPropertyAnimation(hBar, "value", scrollArea);
    animX->setDuration(durationMs);
    animX->setStartValue(hBar->value());
    animX->setEndValue(targetX);
    animX->setEasingCurve(QEasingCurve::OutCubic); // Smooth deceleration curve
    animX->start(QAbstractAnimation::DeleteWhenStopped);
  }

  if (vBar->value() != targetY) {
    QPropertyAnimation *animY =
        new QPropertyAnimation(vBar, "value", scrollArea);
    animY->setDuration(durationMs);
    animY->setStartValue(vBar->value());
    animY->setEndValue(targetY);
    animY->setEasingCurve(QEasingCurve::OutSine);
    animY->start(QAbstractAnimation::DeleteWhenStopped);
  }
}

cardWidget::cardWidget(QWidget *parent) : QWidget(parent) {
  this->setAttribute(Qt::WA_StyledBackground, true);
}