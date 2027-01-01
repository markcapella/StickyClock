
#include "Global.h"

/**
 * StickyWindow class wraps an x11 Window object.
 */
StickyWindow::StickyWindow() {

    // Init visual transparency & TrueColor 32.
    mIsVisuallyTransparent = initVisualTransparency();
    if (!mIsVisuallyTransparent) {
        QMessageBox::information(NULL, APP_NAME, "Visual transparency "
            "unavailable with this Desktop, FATAL.");
        cout << endl << XCOLOR_RED << APP_NAME << ": Visual "
            "transparency unavailable with this Desktop, FATAL." <<
            XCOLOR_NORMAL << endl;
        return;
    }

    // Define any X11 message Atoms.
    mCloseAppMessage = XInternAtom(mDisplay, "WM_DELETE_WINDOW", False);
    mConfigDialogUpdated = XInternAtom(mDisplay,
        CONFIG_DIALOG_UPDATED_EVENT.c_str(), False);

    // Create & set base x11 window.
    createX11Window();

    // Create control buttons.
    createAllWindowButtons();

    // Instantiate widget canvas.
    mCanvas = new Canvas(getX11Window(), mVisualInfoStruct.visual,
        mColorMap);

    // Create autoshow controls timer.
    mAutoShowControlsTimer = make_unique<QTimer>();
    mAutoShowControlsTimer->setTimerType(Qt::PreciseTimer);
    mAutoShowControlsTimer->setInterval(5);
    QObject::connect(mAutoShowControlsTimer.get(), &QTimer::timeout,
        [this] () {
        checkAutoShowCorner();
    });

    // Create autohide controls timer.
    mAutoHideControlsTimer = make_unique<QTimer>();
    mAutoShowControlsTimer->setInterval(150);
    mAutoHideControlsTimer->setSingleShot(true);
    QObject::connect(mAutoHideControlsTimer.get(), &QTimer::timeout,
        [this] () {
        setConfigModeOff();
    });

    // Then set control buttons visibility.
    updateAutoShowControlsTimer();
    updateAutoHideControlsTimer();
}

/**
 * StickyWindow destructor, cleanup Window object.
 */
StickyWindow::~StickyWindow() {
    lock_guard<recursive_mutex> lock(mButtonsMutLock);

    delete mCanvas;

    const int BUTTONS_SIZE = mButtons.size();
    for (int i = 0; i < BUTTONS_SIZE; i++) {
        delete mButtons[i];
    }
    mButtons.clear();

    // Uninit all.
    if (mIsVisuallyTransparent) {
        XFreeColormap(mDisplay, mColorMap);
    }

    if (mX11Window != None) {
        XUnmapWindow(mDisplay, mX11Window);
        XDestroyWindow(mDisplay, mX11Window);
        mX11Window = None;
    }
}

/**
 * Overriden show() method ensures we stay on bottom
 * when window is "stuck", window border state != visible.
 */
void
StickyWindow::show() {
    XMapWindow(mDisplay, mX11Window);
}

/**
 * Overriden draw() method ensures we have a transparent
 * window with PinButton visible on mouse hover.
 */
void
StickyWindow::draw() {
    const XRenderPictFormat* RENDER_FORMAT =
        XRenderFindVisualFormat(mDisplay, mVisualInfoStruct.visual);
    Picture renderPic = XRenderCreatePicture(mDisplay, mX11Window,
        RENDER_FORMAT, 0, nullptr);

    // If drawing on wrong desktop, erase instead.
    const int VISIBLE_DESKTOP = mXHelper->getVisibleDesktop();
    const int PREFERRED_DESKTOP = mSettingsHelper->
        getIntSetting(SettingsHelper::PREFERRED_DESKTOP);
    if (VISIBLE_DESKTOP != -1 && PREFERRED_DESKTOP != -1 &&
        (VISIBLE_DESKTOP != PREFERRED_DESKTOP)) {
        eraseWindow();
        return;
    }

    // Erase entire window before draw while
    // resizing to avoid screen artifacts.
    if (mIsSizingWindow) {
        XRenderFillRectangle(mDisplay, PictOpSrc, renderPic,
            &TRANSPARENT_RCOLOR, 0, 0, mSettingsHelper->
            getWindowWidth(), mSettingsHelper->getWindowHeight());
    }

    // Draw Widget canvas, Control buttons & pin button.
    mCanvas->drawCanvas();
    drawAllWindowButtons();

    // Cleanup & done.
    XRenderFreePicture(mDisplay, renderPic);
    XFlush(mDisplay);
}

/**
 * Erase window method.
 */
void
StickyWindow::eraseWindow() {
    const XRenderPictFormat* RENDER_FORMAT =
        XRenderFindVisualFormat(mDisplay, mVisualInfoStruct.visual);
    Picture renderPic = XRenderCreatePicture(mDisplay, mX11Window,
        RENDER_FORMAT, 0, nullptr);

    XRenderFillRectangle(mDisplay, PictOpSrc, renderPic,
        &TRANSPARENT_RCOLOR, 0, 0, mSettingsHelper->
        getWindowWidth(), mSettingsHelper->getWindowHeight());

    // Cleanup & done.
    XRenderFreePicture(mDisplay, renderPic);
    XFlush(mDisplay);
}

/**
 * Overriden hide() method.
 */
void
StickyWindow::hide() {
}

/**
 * Overriden resize() method ensures we remember window
 * position & size on restarts.
 *
 * Adjusts clickable button positions & their Input
 * Shape Regions to the new locations.
 */
void
StickyWindow::resize(const int xPos, const int yPos,
    const int width, const int height) {

    mSettingsHelper->setWindowXPos(xPos);
    mSettingsHelper->setWindowYPos(yPos);
    mSettingsHelper->setWindowWidth(width);
    mSettingsHelper->setWindowHeight(height);

    // Reset position hints on resize.
    XSizeHints* hints = XAllocSizeHints();
    if (hints) {
        hints->flags = USPosition | PMinSize;
        hints->x = xPos;
        hints->y = yPos;
        hints->min_width = (int)
            mSettingsHelper->getWindowMinimumWidth();
        hints->min_height = (int)
            mSettingsHelper->getWindowMinimumHeight();
        XSetWMNormalHints(mDisplay, mX11Window, hints);
        XFree(hints);
    }

    draw();
}

/**
 * Main X11 event cycle Handler.
 */
void
StickyWindow::run() {
    while (true) {

        // Openbox needs help.
        mOpenboxHelper->ensureOnTopOrOnBottomForOpenbox(mX11Window);

        // Process xEvents, close when requested.
        if (handleX11EventQueue()) {
            break;
        }

        // Draw App canvas.
        if (mCanvas->updateCanvas()) {
            draw();
        }

        // Support ConfigDialog loop.
        QCoreApplication::processEvents();
    }
}

/**
 * This method returns StickyWindows internal x11 window.
 */
Window
StickyWindow::getX11Window() const {
    if (!mX11Window) {
        cout << XCOLOR_RED << APP_NAME << ": Is referencing mX11Window "
            "before its been assigned." << XCOLOR_NORMAL << endl;
    }

    return mX11Window;
}

/**
 * Create a new X11 window with appropriate decorations.
 */
Window
StickyWindow::createX11Window() {
    // Determine if Widget first time run.
    const bool INITIAL_RUN = QPoint(mSettingsHelper->getWindowXPos(),
        mSettingsHelper->getWindowYPos()) == INVALID_POINT;

    // Initial setup for Widget first time run.
    if (INITIAL_RUN) {
        defineWindowOnFirstRun();
        defineWindowCanvasPosition();
    }

    // Create window @ position & size.
    XSetWindowAttributes wAttrs;
    wAttrs.colormap = mColorMap;
    wAttrs.border_pixel = 0;
    wAttrs.event_mask = OBSERVABLE_EVENTS;

    mX11Window = XCreateWindow(mDisplay, RootWindow(mDisplay,
        mVisualInfoStruct.screen), mSettingsHelper->getWindowXPos(),
        mSettingsHelper->getWindowYPos(), mSettingsHelper->
        getWindowWidth(), mSettingsHelper->getWindowHeight(), 1,
        mVisualInfoStruct.depth, InputOutput, mVisualInfoStruct.visual,
        CWColormap | CWEventMask | CWBorderPixel, &wAttrs);

    if (!mX11Window) {
        cout << endl << XCOLOR_RED << APP_NAME << ": X11 failed to "
            "create a window - Fatal." << XCOLOR_NORMAL << endl;
        return mX11Window;
    }

    // Filter events we care to see in event loop.
    XSelectInput(mDisplay, mX11Window, OBSERVABLE_EVENTS);
    XSelectInput(mDisplay, DefaultRootWindow(mDisplay),
        PropertyChangeMask);
    XSetWMProtocols(mDisplay, mX11Window, &mCloseAppMessage, 1);

    // Set procID on our window, for RecentsHelper().
    mXHelper->setWindowPID(mX11Window);

    // Set window Size Hints, position & minimum size.
    XSizeHints* hints = XAllocSizeHints();
    if (hints) {
        hints->flags = USPosition | PMinSize;
        hints->x = mSettingsHelper->getWindowXPos();
        hints->y = mSettingsHelper->getWindowYPos();
        hints->min_width = (int) mSettingsHelper->
            getWindowMinimumWidth();
        hints->min_height = (int) mSettingsHelper->
            getWindowMinimumHeight();
        XSetWMNormalHints(mDisplay, mX11Window, hints);
        XFree(hints);
    }

    // Set the window title.
    const QString FIRST_RECENTS_NAME =
        mRecentsHelper->RECENTS_NAMES[0];
    const QString APP_RECENT_NAME =
        mRecentsHelper->getAppRecentsName();

    QString TITLE = QString(APP_NAME);
    if (APP_RECENT_NAME != FIRST_RECENTS_NAME) {
        TITLE += " " + APP_RECENT_NAME;
    }
    mWindowTitle = strdup(TITLE.toUtf8().constData());
    XSetStandardProperties(mDisplay, mX11Window, mWindowTitle,
        mWindowTitle, None, nullptr, 0, nullptr);
    free(mWindowTitle);

    // Ensure we're placed on all desktops. We appear to be
    // "on" or "off" a desktop through logical show/hides.
    mXHelper->setWindowDesktop(mX11Window, -1);

    // Ensure window opens on valid remembered desktop.
    rangeCheckPreferredDesktopSetting();

    // Set "StickyWindow" type, show window, set config state.
    setStickyWindowType();
    show();
    setWindowStickPosition(mX11Window);

    // Apply strict configuration to the window. Awesome WM
    // specifically needs this.
    XWindowChanges changes;
    changes.x = mSettingsHelper->getWindowXPos();
    changes.y = mSettingsHelper->getWindowYPos();
    changes.width = mSettingsHelper->getWindowWidth();
    changes.height = mSettingsHelper->getWindowHeight();
    XConfigureWindow(mDisplay, mX11Window,
        CWX | CWY | CWWidth | CWHeight, &changes);
    XFlush(mDisplay);

    // Done!
    return mX11Window;
}

/**
 * Determine centered position & size for first run.
 */
void
StickyWindow::defineWindowOnFirstRun() {
    const int SCREEN_WIDTH = WidthOfScreen(
        DefaultScreenOfDisplay(mDisplay));
    const int SCREEN_HEIGHT = HeightOfScreen(
        DefaultScreenOfDisplay(mDisplay));

    mSettingsHelper->setWindowWidth(mSettingsHelper->getCanvasWidth());
    mSettingsHelper->setWindowHeight(mSettingsHelper->getCanvasHeight());

    mSettingsHelper->setWindowXPos((SCREEN_WIDTH -
        mSettingsHelper->getWindowWidth()) / 2);
    mSettingsHelper->setWindowYPos((SCREEN_HEIGHT -
        mSettingsHelper->getWindowHeight()) / 2);
}

/**
 * Set window type as Dock. Awesome WM uses
 * _NET_WM_WINDOW_TYPE_SPLASH.
 */
void
StickyWindow::setStickyWindowType() {
    // Just for Awesome WM.
    const QString THIS_WM = mXHelper->getWindowManagerName().c_str();
    const QString AWESOME_WM = "awesome";

    if (THIS_WM == AWESOME_WM) {
        const Atom STICKY_WINDOW_TYPE = XInternAtom(mDisplay,
            "_NET_WM_WINDOW_TYPE_SPLASH", false);
        mXHelper->setWindowType(mX11Window, STICKY_WINDOW_TYPE);
        return;
    }

    // The default.
    const Atom STICKY_WINDOW_TYPE = XInternAtom(mDisplay,
        "_NET_WM_WINDOW_TYPE_DOCK", false);
    mXHelper->setWindowType(mX11Window, STICKY_WINDOW_TYPE);
}

/**
 * Set window to stay on bottom or float as normal
 * based on configState.
 */
void
StickyWindow::setWindowStickPosition(const Window window) {
    const bool PREFER_ONTOP = mSettingsHelper->getBoolSetting(
        SettingsHelper::ON_TOP_INSTEAD);

    // Ensure below is explicitly turned off before enabling above.
    if (PREFER_ONTOP) {
        mXHelper->makeWindowStayOnBottom(window, false);
        mXHelper->makeWindowStayOnTop(window, true);
    } else {
        // Ensure above is explicitly turned off before enabling below.
        mXHelper->makeWindowStayOnTop(window, false);
        mXHelper->makeWindowStayOnBottom(window, true);
    }

    mOpenboxHelper->setWindowOnTopOrOnBottomForOpenbox(window);
}

/**
 * Callback method for Autohide controls timer.
 */
void
StickyWindow::setConfigModeOff() {
    // If visibility already off, we're done.
    const bool CONFIG_MODE = mSettingsHelper->getConfigMode();
    if (!CONFIG_MODE) {
        return;
    }

    // Set visibility off, & done.
    mSettingsHelper->setConfigMode(false);
    updateAutoHideControlsTimer();
}

/**
 * This method defines the Control buttons.
 */
void
StickyWindow::createAllWindowButtons() {
    lock_guard<recursive_mutex> lock(mButtonsMutLock);

    mPinButton = new PinButton(mSettingsHelper->
        getWindowWidth() - 2 * Button::BUTTON_WIDTH, 0);

    mQuitButton = new QuitButton(mSettingsHelper->
        getWindowWidth() - Button::BUTTON_WIDTH, 0);
    mConfigButton = new ConfigButton(0, mSettingsHelper->
        getWindowHeight() - Button::BUTTON_HEIGHT);
    mMoveButton = new MoveButton(0, 0);

    mSizeButton = new SizeButton(mSettingsHelper->
        getWindowWidth() - Button::BUTTON_WIDTH, mSettingsHelper->
        getWindowHeight() - Button::BUTTON_HEIGHT);

    // Pin Button First.
    mButtons.push_back(mPinButton);

    // All others.
    mButtons.push_back(mQuitButton);
    mButtons.push_back(mConfigButton);
    mButtons.push_back(mMoveButton);
    mButtons.push_back(mSizeButton);
}

/**
 * This method updates the defined Control buttons.
 */
void
StickyWindow::updateAllWindowButtons() {
    mPinButton->setX(mSettingsHelper->
        getWindowWidth() - 2 * Button::BUTTON_WIDTH);
    mPinButton->setY(0);

    mQuitButton->setX(mSettingsHelper->
        getWindowWidth() - Button::BUTTON_WIDTH);
    mQuitButton->setY(0);

    mConfigButton->setX(0);
    mConfigButton->setY(mSettingsHelper->getWindowHeight() -
        Button::BUTTON_HEIGHT);

    mMoveButton->setX(0);
    mMoveButton->setY(0);

    mSizeButton->setX(mSettingsHelper->
        getWindowWidth() - Button::BUTTON_WIDTH);
    mSizeButton->setY(mSettingsHelper->
        getWindowHeight() - Button::BUTTON_HEIGHT);
}

/**
 * Draw all visible buttons & set underlying input shapes.
 */
void
StickyWindow::drawAllWindowButtons() {
    lock_guard<recursive_mutex> lock(mButtonsMutLock);

    vector<XRectangle> rects;
    for (Button* button : mButtons) {
        const XRectangle INPUT_REGION { .x = (short) button->getX(),
            .y = (short) button->getY(), .width = (unsigned short)
            button->getWidth(), .height = (unsigned short)
            button->getHeight()
        };
        rects.push_back(INPUT_REGION);

        if (button->isVisible()) {
            button->draw(getX11Window());
        }
    }
    XShapeCombineRectangles(mDisplay, mX11Window, ShapeInput,
        0, 0, rects.data(), rects.size(), ShapeSet, Unsorted);

    XFlush(mDisplay);
}

/**
 * Start or stop the AutoShow controls timer.
 */
void
StickyWindow::updateAutoShowControlsTimer() {
    mAutoShowCornerEntered = false;
    mAutoShowCornerActivated = false;

    if (!mSettingsHelper->getBoolSetting(
        SettingsHelper::AUTOSHOW_CONTROLS)) {
        mAutoShowControlsTimer->stop();
        return;
    }

    mAutoShowControlsTimer->start();
}

/**
 * Expose controls when the selected screen corner
 * has been reached for the configured delay.
 */
void
StickyWindow::checkAutoShowCorner() {
    // Ignore corner activation while dragging or resizing.
    if (mIsMouseClicked) {
        mAutoShowCornerEntered = false;
        mAutoShowCornerActivated = false;
        return;
    }

    // Get current root window cursor position.
    Window rootWindow = None, childWindow = None;
    int rootX = 0, rootY = 0;
    int windowX = 0, windowY = 0;
    unsigned int pointerMask = 0;
    if (!XQueryPointer(mDisplay, DefaultRootWindow(mDisplay),
        &rootWindow, &childWindow, &rootX, &rootY, &windowX, &windowY,
        &pointerMask)) {
        mAutoShowCornerEntered = false;
        mAutoShowCornerActivated = false;
        return;
    }

    // Determine selected corner.
    const QString CORNER = mSettingsHelper->getStringSetting(
        SettingsHelper::AUTOSHOW_CORNER);

    const bool IS_LEFT = CORNER.endsWith("Left", Qt::CaseInsensitive);
    const bool IS_RIGHT = CORNER.endsWith("Right", Qt::CaseInsensitive);
    const bool IS_TOP = CORNER.startsWith("Top", Qt::CaseInsensitive);
    const bool IS_BOTTOM = CORNER.startsWith("Bottom",
        Qt::CaseInsensitive);

    // Check whether cursor is inside the selected corner.
    const int SCREEN_WIDTH = DisplayWidth(mDisplay, DefaultScreen(
        mDisplay));
    const int SCREEN_HEIGHT = DisplayHeight(mDisplay, DefaultScreen(
        mDisplay));

    const bool AT_LEFT = rootX <= 1;
    const bool AT_RIGHT = rootX >= SCREEN_WIDTH - 2;
    const bool AT_TOP = rootY <= 1;
    const bool AT_BOTTOM = rootY >= SCREEN_HEIGHT - 2;

    const bool IN_CORNER =
        ((IS_LEFT && AT_LEFT) || (IS_RIGHT && AT_RIGHT)) &&
        ((IS_TOP && AT_TOP) || (IS_BOTTOM && AT_BOTTOM));
    if (!IN_CORNER) {
        mAutoShowCornerEntered = false;
        mAutoShowCornerActivated = false;
        return;
    }

    // Don't repeatedly activate while remaining in the corner.
    if (mAutoShowCornerActivated) {
        return;
    }

    // Start dwell-time measurement on corner entry.
    if (!mAutoShowCornerEntered) {
        mAutoShowCornerEntered = true;
        mAutoShowCornerEnteredAt = chrono::steady_clock::now();
    }

    // Wait for configured delay.
    const int DELAY_MS = mSettingsHelper->getIntSetting(
        SettingsHelper::AUTOSHOW_DELAY) * 1000;

    const long long ELAPSED_MS = chrono::duration_cast<
        chrono::milliseconds>(chrono::steady_clock::now() -
            mAutoShowCornerEnteredAt).count();
    if (ELAPSED_MS < DELAY_MS) {
        return;
    }

    // Expose controls through the existing visibility system.
    mAutoShowCornerActivated = true;
    if (!mSettingsHelper->getConfigMode()) {
        mSettingsHelper->setConfigMode(true);
        updateAutoHideControlsTimer();
        draw();
    }
}

/**
 * Set visibility state of the four corner control buttons on
 * or off based on ConfigMode and update auto hide timer.
 */
void
StickyWindow::updateAutoHideControlsTimer() {
    lock_guard<recursive_mutex> lock(mButtonsMutLock);

    // Pin button = 0, controls start @ 1;
    const bool CONFIG_MODE = mSettingsHelper->getConfigMode();
    for (int i = 0; i < mButtons.size(); i++) {
        mButtons[i]->setVisible(CONFIG_MODE);
    }

    // If not Config mode, stop autohide timer & done.
    if (!CONFIG_MODE) {
        mAutoHideControlsTimer->stop();
        return;
    }

    // If using autohide Config buttons, start timer.
    if (mSettingsHelper->getBoolSetting(SettingsHelper::
        AUTOHIDE_CONTROLS)) {
        const int DELAY_MS = mSettingsHelper->getIntSetting(
            SettingsHelper::AUTOHIDE_DELAY) * 1000;
        mAutoHideControlsTimer->start(DELAY_MS);
    }
}

/**
 * Press hovered button, & return it's position.
 */
QPoint
StickyWindow::pressHoveredButton(const QPoint position) {
    lock_guard<recursive_mutex> lock(mButtonsMutLock);

    const int BUTTONS_COUNT = mButtons.size();
    for (int i = 0; i < BUTTONS_COUNT; i++) {
        if (mButtons[i]->getQRect().contains(position)) {
            mButtons[i]->setPressed(true);
            return QPoint(mButtons[i]->getX(),
                mButtons[i]->getY());
        }
    }
    return INVALID_POINT;
}

/**
 * Return draggable status of pressed button.
 */
bool
StickyWindow::isPressedButtonDraggable() {
    lock_guard<recursive_mutex> lock(mButtonsMutLock);

    const int BUTTONS_COUNT = mButtons.size();
    for (int i = 0; i < BUTTONS_COUNT; i++) {
        if (mButtons[i]->isPressed()) {
            return mButtons[i]->isDraggable();
        }
    }

    return false;
}

/**
 * Return sizeable status of pressed button.
 */
bool
StickyWindow::isPressedButtonSizable() {
    lock_guard<recursive_mutex> lock(mButtonsMutLock);

    const int BUTTONS_COUNT = mButtons.size();
    for (int i = 0; i < BUTTONS_COUNT; i++) {
        if (mButtons[i]->isPressed()) {
            return mButtons[i]->isSizeable();
        }
    }

    return false;
}

/**
 * Click previously pressed, hovered button.
 */
void
StickyWindow::clickPressedHoveredButton(const QPoint position) {
    lock_guard<recursive_mutex> lock(mButtonsMutLock);

    const int BUTTONS_COUNT = mButtons.size();
    for (int i = 0; i < BUTTONS_COUNT; i++) {
        if (mButtons[i]->getQRect().contains(position)) {
            if (mButtons[i]->isPressed()) {
                if (i == 0) {
                    clickPressedPinButton();
                    return;
                }
                mButtons[i]->click(mX11Window);
                return;
            }
        }
    }
}

/**
 * If Pin button clicked, toggle config mode.
 */
void
StickyWindow::clickPressedPinButton() {
    // Toggle current to new mode.
    const bool CONFIG_MODE = mSettingsHelper->getConfigMode();
    const bool NEW_CONFIG_MODE = !CONFIG_MODE;
    mSettingsHelper->setConfigMode(NEW_CONFIG_MODE);

    updateAutoHideControlsTimer();
}

/**
 * Unpress all UI Buttons.
 */
void
StickyWindow::unPressAllWindowButtons() {
    lock_guard<recursive_mutex> lock(mButtonsMutLock);

    const int BUTTONS_COUNT = mButtons.size();
    for (int i = 0; i < BUTTONS_COUNT; i++) {
        mButtons[i]->setPressed(false);
    }
}

/**
 * Define Canvas position inside Window.
 */
void
StickyWindow::defineWindowCanvasPosition() {
    mSettingsHelper->setCanvasXPos(0);
    mSettingsHelper->setCanvasYPos(0);
}

/**
 * Define Canvas size inside Window.
 */
void
StickyWindow::defineWindowCanvasSize() {
    mSettingsHelper->setCanvasWidth(mSettingsHelper->getWindowWidth());
    mSettingsHelper->setCanvasHeight(mSettingsHelper->getWindowHeight());
}

/**
 * Main X11 Event handler.
 */
bool
StickyWindow::handleX11EventQueue() {
    // Event loop, until window close.
    XEvent event;
    while (XPending(mDisplay)) {
        XNextEvent(mDisplay, &event);

       switch (event.type) {

            // Detect root window or desktop property changes.
            case PropertyNotify:
                // Our window's desktop assignment changed.
                if (event.xproperty.window == mX11Window &&
                    event.xproperty.atom == XInternAtom(mDisplay,
                        "_NET_WM_DESKTOP", False)) {
                    handleWindowDesktopChange();
                    break;
                }
                // For root window changes.
                if (event.xproperty.window == DefaultRootWindow(mDisplay)) {
                    // VISIBLE DESKTOP change.
                    if (event.xproperty.atom == XInternAtom(mDisplay,
                        "_NET_CURRENT_DESKTOP", False)) {
                        handleDesktopChange();
                        draw();
                        break;
                    }

                    // MAXIMUM DESKTOPS parm change.
                    if (event.xproperty.atom == XInternAtom(mDisplay,
                        "_NET_NUMBER_OF_DESKTOPS", False)) {
                        rangeCheckPreferredDesktopSetting();
                        updateActiveConfigDialog();
                        draw();
                        break;
                    }
                }
                break;

            // ClientMsg says window close.
            case ClientMessage:
                // Our window wants close.
                if (static_cast<Atom>(event.xclient.data.l[0]) ==
                    mCloseAppMessage) {
                    return true;
                }
                // Our window needs updating with Config changes.
                if (event.xclient.message_type == mConfigDialogUpdated) {
                    receiveConfigDialogUpdatedEvent();
                }
                break;

            // Type = Expose.
            case Expose:
                draw();
                break;

            // Type = UnmapNotify.
            case UnmapNotify:
                hide();
                break;

            // Type = MapNotify.
            case MapNotify:
                show();
                break;

            // Type = 22; ConfigureNotify.
            case ConfigureNotify:
                XTranslateCoordinates(mDisplay, event.xconfigure.window,
                    RootWindow(mDisplay, DefaultScreen(mDisplay)), 0, 0,
                        &mTranslatePosX, &mTranslatePosY,
                            &mTranslateWindow);
                resize(mTranslatePosX, mTranslatePosY,
                    event.xconfigure.width, event.xconfigure.height);
                break;

            case MotionNotify: {
                // Are we moving or sizing the window?
                if (mIsMouseClicked) {
                    if (isPressedButtonDraggable()) {
                        dragWindowToPoint(QPoint(event.xmotion.x_root,
                            event.xmotion.y_root));
                        break;
                    }
                    if (isPressedButtonSizable()) {
                        resizeWindowToPoint(QPoint(event.xmotion.x_root,
                            event.xmotion.y_root));
                        break;
                    }
                    break;
                }

                // Set visibility of hovered control button
                // during mouse movement in window.
                setHoveredButtonVisible(event);
                break;
            }

            case ButtonPress:
                // Raise or lower Font size on controls scroll.
                if (event.xbutton.button == Button4) {
                    increaseFontSize();
                    updateActiveConfigDialog();
                    draw();
                    break;
                }
                if (event.xbutton.button == Button5) {
                    decreaseFontSize();
                    updateActiveConfigDialog();
                    draw();
                    break;
                }

                // Grab the cursor on entry.
                mIsMouseClicked = true;

                XGrabPointer(mDisplay, mX11Window, False,
                    ButtonPressMask | ButtonReleaseMask |
                    PointerMotionMask, GrabModeAsync,
                    GrabModeAsync, None, None, CurrentTime);

                // Save click position, clicked button position,
                // and the offset of the two for the drag button
                // and for the move button.
                mClickedWindowPosition = QPoint(event.xbutton.x,
                    event.xbutton.y);
                mClickedButtonPosition = pressHoveredButton(
                    mClickedWindowPosition);
                if (mClickedButtonPosition == INVALID_POINT) {
                    break;
                }

                // Drag offset relative to top left button corner.
                mDragMoveButtonOffset = QPoint(
                    event.xbutton.x - mClickedButtonPosition.x(),
                    event.xbutton.y - mClickedButtonPosition.y());

                // Resize offset relative to bottom right button corner.
                mDragResizeButtonOffset = QPoint(
                    event.xbutton.x - mClickedButtonPosition.x() -
                        Button::BUTTON_WIDTH,
                    event.xbutton.y - mClickedButtonPosition.y() -
                        Button::BUTTON_HEIGHT
                );
                break;

            case ButtonRelease:
                // Ignore controls scroll on ButtonRelease.
                if (event.xbutton.button == Button4 ||
                    event.xbutton.button == Button5) {
                    break;
                }

                // Release the cursor on exit.
                XUngrabPointer(mDisplay, CurrentTime);

                // If still hovering a control, release a click.
                clickPressedHoveredButton(QPoint(
                    event.xbutton.x, event.xbutton.y));

                if (mIsMovingWindow) {
                    mIsMovingWindow = false;
                    maybeAdjustWindowOverhang();
                }

                if (mIsSizingWindow) {
                    defineWindowCanvasPosition();
                    defineWindowCanvasSize();
                    updateAllWindowButtons();
                    mIsSizingWindow = false;
                    draw();
                }

                unPressAllWindowButtons();
                mIsMouseClicked = false;
                break;

            // Set visibility of hovered control button
            // when first hovered in window.
            case EnterNotify: {
                setHoveredButtonVisible(event);
                break;
            }

            // Reset control button visibility when
            // no longer hovered in window.
            case LeaveNotify: {
                unsetHoveredButtonVisibility();
                break;
            }
        }
    }
    return false;
}

/**
 * Handles visible desktop changes.
 */
void
StickyWindow::handleDesktopChange() {

    // const int VISIBLE_DESKTOP = mXHelper->getVisibleDesktop();
    // cout << "Visible desktop now : " << VISIBLE_DESKTOP << "." << endl;
}

/**
 * Handles window desktop assignment changes.
 */
void
StickyWindow::handleWindowDesktopChange() {

    mOpenboxHelper->ensureWindowOnAllDesktops(mX11Window);
}

/**
 * Ensure window opens on valid remembered desktop.
 */
void
StickyWindow::rangeCheckPreferredDesktopSetting() {
    // If we have no preferred desktop, no changes.
    const int PREFERRED_DESKTOP = mSettingsHelper->
        getIntSetting(SettingsHelper::PREFERRED_DESKTOP);
    if (PREFERRED_DESKTOP == -1) {
        return;
    }

    // If preferred desktop no longer exists, set preferred to all.
    const int BOUNDED_PREFERRED_DESKTOP = PREFERRED_DESKTOP + 1;
    const int MAX_OS_DESKTOPS = mXHelper->getMaximumDesktops();
    if (BOUNDED_PREFERRED_DESKTOP > MAX_OS_DESKTOPS) {
        mSettingsHelper->setIntSetting(
            SettingsHelper::PREFERRED_DESKTOP, -1);
    }
}

/**
 * Update the Config Dialog if it's active &
 * the UI needs updating.
 */
void
StickyWindow::updateActiveConfigDialog() {
    lock_guard<recursive_mutex> lock(mButtonsMutLock);

    const int BUTTONS_COUNT = mButtons.size();
    for (int i = 0; i < BUTTONS_COUNT; i++) {
        if (mButtons[i]->hasDialog()) {
            mButtons[i]->updateDialog();
            return;
        }
    }
}

/**
 * Receives an event from Qt ConfigDialog that it has
 * completed with new user config settings.
 */
void
StickyWindow::receiveConfigDialogUpdatedEvent() {

    maybeAdjustWindowOverhang();

    updateAutoShowControlsTimer();
    updateAutoHideControlsTimer();

    setWindowStickPosition(mX11Window);
    rangeCheckPreferredDesktopSetting();

    updateFontSizeOnChange();

    draw();
}

/**
 * Perform window drag.
 */
void
StickyWindow::dragWindowToPoint(const QPoint position) {
    mIsMovingWindow = true;

    const bool ALLOW_DRAG_THRU_DESKTOPS = mSettingsHelper->
        getBoolSetting(SettingsHelper::ALLOW_DESKTOP_DRAG);
    const int VISIBLE_DESKTOP = mXHelper->getVisibleDesktop();
    const bool HAS_DESKTOP_PREFERENCE = mSettingsHelper->
        getIntSetting(SettingsHelper::PREFERRED_DESKTOP) != -1;
    const int SCREEN_WIDTH = WidthOfScreen(
        DefaultScreenOfDisplay(mDisplay));
    const int KICK_DISTANCE = 2;

    // Create updatable position.
    QPoint dragPosition = position;

    // Check for drag left thru desktops, update position.
    if ((dragPosition.x() <= 0) && ALLOW_DRAG_THRU_DESKTOPS) {
        int desktop = VISIBLE_DESKTOP - 1;
        if (desktop < 0) {
            desktop = mXHelper->getMaximumDesktops() - 1;
        }

        // Drag from preferred desktop changes preferred desktop.
        if (HAS_DESKTOP_PREFERENCE) {
            mSettingsHelper->setIntSetting(SettingsHelper::
                PREFERRED_DESKTOP, desktop);
        }

        mXHelper->setVisibleDesktop(desktop);
        updateActiveConfigDialog();

        dragPosition.setX(SCREEN_WIDTH - KICK_DISTANCE);
        XWarpPointer(mDisplay, None, DefaultRootWindow(mDisplay),
            0, 0, 0, 0, dragPosition.x(), dragPosition.y());

    }

    // Check for drag right thru desktops, update position.
    if ((dragPosition.x() >= SCREEN_WIDTH - 1) &&
        ALLOW_DRAG_THRU_DESKTOPS) {
        int desktop = VISIBLE_DESKTOP + 1;
        if (desktop >= mXHelper->getMaximumDesktops()) {
            desktop = 0;
        }

        // Drag from preferred desktop changes preferred desktop.
        if (HAS_DESKTOP_PREFERENCE) {
            mSettingsHelper->setIntSetting(
                SettingsHelper::PREFERRED_DESKTOP, desktop);
        }

        mXHelper->setVisibleDesktop(desktop);
        updateActiveConfigDialog();

        dragPosition.setX(KICK_DISTANCE);
        XWarpPointer(mDisplay, None, DefaultRootWindow(mDisplay),
            0, 0, 0, 0, dragPosition.x(), dragPosition.y());
    }

    // Set final position & move there.
    mSettingsHelper->setWindowXPos(dragPosition.x() -
        mDragMoveButtonOffset.x());
    mSettingsHelper->setWindowYPos(dragPosition.y() -
        mDragMoveButtonOffset.y());

    XMoveWindow(mDisplay, mX11Window, mSettingsHelper->
        getWindowXPos(), mSettingsHelper->getWindowYPos());
}

/**
 * Perform window resizing.
 */
void
StickyWindow::resizeWindowToPoint(const QPoint position) {
    mIsSizingWindow = true;

    // Don't allow sizing below window minimum.
    const QRect ORIGINAL_WINDOW = QRect(QPoint(mSettingsHelper->
        getWindowXPos(), mSettingsHelper->getWindowYPos()),
        QSize(mSettingsHelper->getWindowWidth(), mSettingsHelper->
        getWindowHeight())
    );
    const QPoint ORIGINAL_POSITION = ORIGINAL_WINDOW.topLeft();
    const QPoint DIFF_POSITION = position - ORIGINAL_POSITION;

    // Get new window size, enforcing minimum and screen edge.
    QSize newWindowSize = QSize(DIFF_POSITION.x() -
        mDragResizeButtonOffset.x(), DIFF_POSITION.y() -
        mDragResizeButtonOffset.y());

    // Enforce window min & max width.
    const double SCREEN_WIDTH = WidthOfScreen(
        DefaultScreenOfDisplay(mDisplay));
    const double NEW_WINDOW_WIDTH = newWindowSize.width();
    newWindowSize.setWidth(min(max(mSettingsHelper->
        getWindowMinimumWidth(), NEW_WINDOW_WIDTH), SCREEN_WIDTH));

    // Enforce window min & max height.
    const double SCREEN_HEIGHT = HeightOfScreen(
        DefaultScreenOfDisplay(mDisplay));
    const double NEW_WINDOW_HEIGHT = newWindowSize.height();
    newWindowSize.setHeight(min(max(mSettingsHelper->
        getWindowMinimumHeight(), NEW_WINDOW_HEIGHT), SCREEN_HEIGHT));

    // Enforce window edges.
    const int NEW_WINDOW_RIGHT_POS = mSettingsHelper->getWindowXPos() +
        newWindowSize.width();
    if (NEW_WINDOW_RIGHT_POS > SCREEN_WIDTH) {
        newWindowSize.setWidth(SCREEN_WIDTH - mSettingsHelper->
            getWindowXPos());
    }
    const int NEW_WINDOW_BOTTOM_POS = mSettingsHelper->getWindowYPos() +
        newWindowSize.height();
    if (NEW_WINDOW_BOTTOM_POS > SCREEN_HEIGHT) {
        newWindowSize.setHeight(SCREEN_HEIGHT - mSettingsHelper->
            getWindowYPos());
    }

    // All is good, resize the window with new size.
    mSettingsHelper->setWindowWidth(newWindowSize.width());
    mSettingsHelper->setWindowHeight(newWindowSize.height());

    XResizeWindow(mDisplay, mX11Window, mSettingsHelper->
        getWindowWidth(), mSettingsHelper->getWindowHeight());

    // Resize canvas.
    defineWindowCanvasPosition();
    defineWindowCanvasSize();
    updateAllWindowButtons();

    // Re-draw all & done.
    draw();
}

/**
 * Determine if the current StickyWindow overhanges the screen
 * (current desktop) edges and moves it entirely into window
 * according to user pref.
 */
void
StickyWindow::maybeAdjustWindowOverhang() {
    // Determine screen size.
    const int SCREEN_WIDTH = WidthOfScreen(DefaultScreenOfDisplay(
        mDisplay));
    const int SCREEN_HEIGHT = HeightOfScreen(DefaultScreenOfDisplay(
        mDisplay));

    // Determine window top-left corner.
    QPoint* windowTopLeft = new QPoint(
        mSettingsHelper->getWindowXPos(),
        mSettingsHelper->getWindowYPos());

    // Determine window bottom-right corner.
    QPoint* windowBottomRight = new QPoint(
        windowTopLeft->x() + mSettingsHelper->getWindowWidth() - 1,
        windowTopLeft->y() + mSettingsHelper->getWindowHeight() - 1);

    // Check for window overhang of desktop in left, top, &
    // right, bottom directions.
    bool doesWindowOverhang = false;

    if (windowTopLeft->x() < 0) {
        doesWindowOverhang = true;
        const double LEFT_OVERHANG = -windowTopLeft->x();
        windowTopLeft->setX(windowTopLeft->x() + LEFT_OVERHANG);
        windowBottomRight->setX(windowBottomRight->x() + LEFT_OVERHANG);
    }
    if (windowTopLeft->y() < 0) {
        doesWindowOverhang = true;
        const double TOP_OVERHANG = -windowTopLeft->y();
        windowTopLeft->setY(windowTopLeft->y() + TOP_OVERHANG);
        windowBottomRight->setY(windowBottomRight->y() + TOP_OVERHANG);
    }
    if (windowBottomRight->x() >= SCREEN_WIDTH) {
        doesWindowOverhang = true;
        const double RIGHT_OVERHANG = windowBottomRight->x() -
            SCREEN_WIDTH + 1;
        windowTopLeft->setX(windowTopLeft->x() - RIGHT_OVERHANG);
        windowBottomRight->setX(windowBottomRight->x() - RIGHT_OVERHANG);
    }
    if (windowBottomRight->y() >= SCREEN_HEIGHT) {
        doesWindowOverhang = true;
        const double BOTTOM_OVERHANG = windowBottomRight->y() -
            SCREEN_HEIGHT + 1;
        windowTopLeft->setY(windowTopLeft->y() - BOTTOM_OVERHANG);
        windowBottomRight->setY(windowBottomRight->y() - BOTTOM_OVERHANG);
    }

    // If the window overhangs the desktop & it's not allowed, move to
    // the safest position where all is on screen. resizeWindowToPoint()
    // ensures the window is always smaller than screen / desktop size.
    if (doesWindowOverhang) {
        mSettingsHelper->setWindowXPos(windowTopLeft->x());
        mSettingsHelper->setWindowYPos(windowTopLeft->y());
        XMoveWindow(mDisplay, mX11Window,
            mSettingsHelper->getWindowXPos(),
            mSettingsHelper->getWindowYPos());
    }
}

/**
 * Initialize Transparency & TrueColor 32.
 */
bool
StickyWindow::initVisualTransparency() {
    // Ensure we have a compositor running.
    if (!mXHelper->isACompositorRunning()) {
        return false;
    }

    const int VISUAL_COLOR_DEPTH = 32;
    if (XMatchVisualInfo(mDisplay, DefaultScreen(mDisplay),
        VISUAL_COLOR_DEPTH, TrueColor, &mVisualInfoStruct)) {
        mColorMap = XCreateColormap(mDisplay, RootWindow(mDisplay,
            DefaultScreen(mDisplay)), mVisualInfoStruct.visual,
                AllocNone);
        return true;
    }

    return false;
}

/**
 * On scroll up, reload font with new increased size.
 */
void
StickyWindow::increaseFontSize() {
    const int INCREASED_FONT_SIZE = mSettingsHelper->
        getIntSetting(SettingsHelper::TEXT_SIZE) + 1;
    const int MAX_FONT_SIZE = mSettingsHelper->
        getSettingsIntRangeMaximum(SettingsHelper::TEXT_SIZE);
    if (INCREASED_FONT_SIZE > MAX_FONT_SIZE) {
        return;
    }

    mSettingsHelper->setIntSetting(SettingsHelper::TEXT_SIZE,
        INCREASED_FONT_SIZE);
    updateFontSizeOnChange();
}

/**
 * On scroll down, reload font with new decreased size.
 */
void
StickyWindow::decreaseFontSize() {
    const int DECREASED_FONT_SIZE = mSettingsHelper->
        getIntSetting(SettingsHelper::TEXT_SIZE) - 1;
    const int MIN_FONT_SIZE = mSettingsHelper->
        getSettingsIntRangeMinimum(SettingsHelper::TEXT_SIZE);
    if (DECREASED_FONT_SIZE < MIN_FONT_SIZE) {
        return;
    }

    mSettingsHelper->setIntSetting(SettingsHelper::TEXT_SIZE,
        DECREASED_FONT_SIZE);
    updateFontSizeOnChange();
}

/**
 * Update font size on Config settings change.
 */
void
StickyWindow::updateFontSizeOnChange() {
    const int THIS_FONT_SIZE = mSettingsHelper->
        getIntSetting(SettingsHelper::TEXT_SIZE);
    if (mFontSize == THIS_FONT_SIZE) {
        return;
    }
    XftPattern* thisPattern = XftPatternDuplicate(mFont->pattern);
    if (!thisPattern) {
        return;
    }

    // Delete current size from pattern, add desired size.
    XftPatternDel(thisPattern, XFT_SIZE);
    XftPatternDel(thisPattern, XFT_PIXEL_SIZE);
    XftPatternAddDouble(thisPattern, XFT_SIZE, THIS_FONT_SIZE);

    // Get a new macthing font from pattern, destroy pattern.
    XftResult result;
    XftPattern* match;
    match = XftFontMatch(mDisplay, mVisualInfoStruct.screen,
        thisPattern, &result);
    XftFont* newFont = XftFontOpenPattern(mDisplay, match);
    XftPatternDestroy(thisPattern);

    // If found font, close old one, switch to new one, done.
    if (newFont) {
        //eraseWindow();
        XftFontClose(mDisplay, mFont);
        mFont = newFont;
        return;
    }

    // XftPatternDestroy the match if newFont fails. You don't
    // destroy the match if XftFontOpenPattern succeeds, as it
    // grabs a pointer for itself & destroys it later.
    if (match) {
        XftPatternDestroy(match);
    }
}

/**
 * Set visibility of hovered control button when first
 * hovered in window, or during mouse movement in window.
 */
void
StickyWindow::setHoveredButtonVisible(const XEvent event) {
    lock_guard<recursive_mutex> lock(mButtonsMutLock);

    const QPoint CURSOR_POSITION = QPoint(event.xcrossing.x,
        event.xcrossing.y);
    const bool CONFIG_MODE = mSettingsHelper->getConfigMode();

    bool redrawRequired = false;
    for (Button* button : mButtons) {
        if (button->getQRect().contains(CURSOR_POSITION)) {
            if (!button->isVisible()) {
                button->setVisible(true);
                redrawRequired = true;
            }
        } else {
            if (button->isVisible() != CONFIG_MODE) {
                button->setVisible(CONFIG_MODE);
                redrawRequired = true;
            }
        }
    }

    if (redrawRequired) {
        draw();
    }
}

/**
 * Reset control button visibility when no longer
 * hovered in window.
 */
void
StickyWindow::unsetHoveredButtonVisibility() {
    lock_guard<recursive_mutex> lock(mButtonsMutLock);

    const bool CONFIG_MODE = mSettingsHelper->getConfigMode();

    bool redrawRequired = false;
    for (Button* button : mButtons) {
        if (button->isVisible() != CONFIG_MODE) {
            button->setVisible(CONFIG_MODE);
            redrawRequired = true;
        }
    }

    if (redrawRequired) {
        draw();
    }
}
