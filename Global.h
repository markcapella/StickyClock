
#pragma once

/**
 * Global headers, order important.
 *
 */
// Standard C libraries.
#include <chrono>
#include <cstdint>
#include <dirent.h>
#include <fcntl.h>
#include <format>
#include <fstream>
#include <iostream>
#include <mutex>
#include <signal.h>
#include <thread>
#include <unistd.h>
#include <vector>

using namespace std;
typedef chrono::steady_clock Clock;

// Qt libraries.
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPoint>
#include <QPointer>
#include <QRect>
#include <QScrollArea>
#include <QSize>
#include <QString>
#include <QSettings>
#include <QStyleOptionFrame>
#include <QTimer>
#include <QToolTip>

// x11 libraries.
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/Xft/Xft.h>

#include <X11/extensions/shape.h>
#include <X11/extensions/Xcomposite.h>
#include <X11/extensions/Xfixes.h>
#include <X11/extensions/Xrender.h>

// libpng library.
#include <png.h>

// libasan library.
#include <sanitizer/lsan_interface.h>
#include <sys/resource.h>

// Application libraries.
#include "AutoShowHideDelayHints.h"
#include "DesktopPreferenceHints.h"
#include "OpacityHints.h"
#include "FontSizeHints.h"

#include "Button.h"

#include "PinButton.h"
#include "QuitButton.h"
#include "MoveButton.h"
#include "SizeButton.h"

#include "ConfigDialog.h"
#include "ColorButton.h"
#include "AboutDialog.h"
#include "ConfigButton.h"

#include "Canvas.h"
#include "StickyWindow.h"

#include "SettingsHelper.h"
#include "RecentsHelper.h"
#include "OpenboxHelper.h"
#include "DisplayHelper.h"

#include "WinInfo.h"
#include "XHelper.h"

#include "StickyWidgetIII.h"

// Utiliy Macros.
#define newRenderColor(r, g, b, a) \
    { (unsigned short)(((r) * (a)) / 255), \
      (unsigned short)(((g) * (a)) / 255), \
      (unsigned short)(((b) * (a)) / 255), \
      (unsigned short)((a) * 257) }


// Application libraries.
#include "ComboboxDelegate.h"
