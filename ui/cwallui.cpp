#include "cwallui.h"
#include <LayerShellQt/window.h>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyle>
#include <QVBoxLayout>
#include <QWindow>
#include <qdebug.h>
#include <qlabel.h>
#include <qnamespace.h>
#include <qpa/qplatformnativeinterface.h>
#include <qsize.h>
#include <qsizepolicy.h>
#include <qwidget.h>

ShellWindow::ShellWindow(QWidget *parent) : QWidget(parent) {
  this->setAttribute(Qt::WA_TranslucentBackground);
  this->setWindowFlags(Qt::FramelessWindowHint);
  this->setStyleSheet("QWidget {"
                      "  background-color: red;"
                      "  border-radius: 15px;"
                      "}");
  this->createWinId();
  this->resize(1200, 820);
  QWindow *winHandle = this->windowHandle();

  if (winHandle) {
    LayerShellQt::Window *layerWindow = LayerShellQt::Window::get(winHandle);
    if (layerWindow) {
      layerWindow->setLayer(LayerShellQt::Window::LayerBottom);
      layerWindow->setKeyboardInteractivity(
          LayerShellQt::Window::KeyboardInteractivityOnDemand);
      layerWindow->setAnchors(LayerShellQt::Window::Anchors(0));
      layerWindow->setDesiredSize(QSize(1200, 820));
    }
  }
  QVBoxLayout *mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(0, 0, 0, 0);
  QWidget *container = new QWidget(this);
  container->setObjectName("MainContainer");
  container->setStyleSheet("QWidget#MainContainer {"
                           "  background-color: red;"
                           "  border-radius: 15px;"
                           "}");

  mainLayout->addWidget(container);

  // main gridview starts here
  QVBoxLayout *containerLayout = new QVBoxLayout(container);
  containerLayout->setContentsMargins(5, 5, 5, 5);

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
      "    background: #00adb5;"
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
  QWidget *hoveredWidget = qobject_cast<QWidget *>(watched);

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
        return true;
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
    }
    if (event->type() == QEvent::HoverLeave) {
      return true;
    }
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
  for (const auto &wallpaper : m_userWallpapers) {
    QWidget *card = new QWidget();
    card->setFixedSize(274, 205);
    card->setObjectName("CardContainer");
    card->setFocusPolicy(Qt::StrongFocus);
    card->setStyleSheet("QWidget#CardContainer {"
                        "  background-color: #313244;"
                        "  border-radius: 10px;"
                        "}"
                        "QWidget#CardContainer[selected='true'] {"
                        "  background-color: #111204;"
                        "}");

    card->setProperty("selected", false);
    card->installEventFilter(this);
    card->setAttribute(Qt::WA_Hover, true);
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

  // 1. Calculate the position of the child widget relative to the scroll area's
  // inner widget
  QWidget *scrollWidget = scrollArea->widget();
  if (!scrollWidget)
    return;

  // Map the top-left corner of the target widget to the coordinate system of
  // the container content
  QPoint childPos = childWidget->mapTo(scrollWidget, QPoint(0, 0));

  // 2. Determine target positions centered or aligned within the viewport
  // Adjust these formulas if you prefer custom margins like the default 50px in
  // ensureWidgetVisible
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
