
#pragma once

/**
 * StickyWindow class wraps an x11 Window object.
 *
 */
class StickyWindow {

    public:
        static inline constexpr QPoint INVALID_POINT {-1, -1};

        static inline const long OBSERVABLE_EVENTS =
            ConfigureNotify | StructureNotifyMask | PropertyChangeMask |
            EnterWindowMask | LeaveWindowMask |
            PointerMotionMask | ButtonPressMask | ButtonReleaseMask |
            ExposureMask;

        // Constructor.
        StickyWindow();
        ~StickyWindow();

        /**
         * Overriden show() method ensures we stay on bottom
         * when window is "stuck", window border state != visible.
         */
        void show();

        /**
         * Overriden draw() method ensures we have a transparent
         * window with PinButton visible on mouse hover.
         */
        void draw();

        /**
         * Erase window method.
         */
        void eraseWindow();

        /**
         * Overriden hide() method.
         */
        void hide();

        /**
         * Overriden resize() method ensures we remember window
         * position & size on restarts.
         *
         * Adjusts Control Button positions & their Input
         * Shape Regions to the new locations.
         */
        void resize(const int xPos, const int yPos,
            const int width, const int height);

        /**
         * Main X11 event cycle Handler.
         */
        void run();

        /**
         * This method returns StickyWindows internal x11 window.
         */
        Window getX11Window() const;

    private:

        /**
         * Create a new X11 window with appropriate decorations.
         */
        Window createX11Window();

        /**
         * Determine centered position on screen for first
         * time widget is run.
         */
        void defineWindowOnFirstRun();

        /**
         * Set window type as Dock. Awesome WM uses
         * _NET_WM_WINDOW_TYPE_SPLASH.
         */
        void setStickyWindowType();

        /**
         * Set window to stay on bottom or float as normal
         * based on configState.
         */
        void setWindowStickPosition(const Window window);

        /**
         * Callback method for Autohide controls timer.
         */
        void setConfigModeOff();

        /**
         * This method defines the Control buttons.
         */
        void createAllWindowButtons();

        /**
         * This method updates the defined Control buttons.
         */
        void updateAllWindowButtons();

        /**
         * Draw all visible buttons.
         */
        void drawAllWindowButtons();

        /**
         * Start or stop the AutoShow controls timer.
         */
        void updateAutoShowControlsTimer();

        /**
         * Expose controls when the selected screen corner
         * has been reached for the configured delay.
         */
        void checkAutoShowCorner();

        /**
         * Set visibility state of the four corner control buttons on
         * or off based on ConfigMode and update auto hide timer.
         */
        void updateAutoHideControlsTimer();

        /**
         * Press hovered button, & return it's position.
         */
        QPoint pressHoveredButton(const QPoint position);

        /**
         * Return draggable status of pressed button.
         */
        bool isPressedButtonDraggable();

        /**
         * Return sizeable status of pressed button.
         */
        bool isPressedButtonSizable();

        /**
         * Clicking pressed hovered, doesn't trigger click if we
         * press button, drag off, then release.
         */
        void clickPressedHoveredButton(const QPoint position);

        /**
         * Toggle config mode.
         */
        void clickPressedPinButton();

        /**
         * Unpress all UI Buttons.
         */
        void unPressAllWindowButtons();

        /**
         * Define Canvas position inside Window.
         */
        void defineWindowCanvasPosition();

        /**
         * Define Canvas size inside Window.
         */
        void defineWindowCanvasSize();

        /**
         * This method updates the clocks time string for draw().
         */
        void updateWindowCanvas();

        /**
         * Main X11 Event handler.
         */
        bool handleX11EventQueue();

        /**
         * Handles visible desktop changes.
         */
        void handleDesktopChange();

        /**
         * Handles window desktop assignment changes.
         */
        void handleWindowDesktopChange();

        /**
         * Ensure window opens on valid remembered desktop.
         */
        void rangeCheckPreferredDesktopSetting();

        /**
         * Update the Config Dialog if it's active &
         * the UI needs updating.
         */
        void updateActiveConfigDialog();

        /**
         * Receives an event from Qt ConfigDialog that it has
         * completed with new user config settings.
         */
        void receiveConfigDialogUpdatedEvent();

        /**
         * Perform window drag.
         */
        void dragWindowToPoint(const QPoint position);

        /**
         * Perform window resizing.
         */
        void resizeWindowToPoint(const QPoint position);

        /**
         * Determine if the current StickyWindow overhanges the screen
         * (current desktop) edges and moves it entirely into window
         * according to user pref.
         */
        void maybeAdjustWindowOverhang();

        /**
         * Initialize Transparency & TrueColor 32.
         */
        bool initVisualTransparency();

        /**
         * Update font size on Config settings change.
         */
        void updateFontSizeOnChange();

        /**
         * On scroll up, reload font with new increased size.
         */
        void increaseFontSize();

        /**
         * On scroll down, reload font with new decreased size.
         */
        void decreaseFontSize();

        /**
         * Set visibility of hovered control button when first
         * hovered in window, or during mouse movement in window.
         */
        void setHoveredButtonVisible(const XEvent event);

        /**
         * Reset control button visibility when no longer
         * hovered in window.
         */
        void unsetHoveredButtonVisibility();

        // Members.
        Window mX11Window = None;
        Canvas* mCanvas = nullptr;
        char* mWindowTitle = nullptr;

        bool mIsVisuallyTransparent = false;
        XVisualInfo mVisualInfoStruct { };
        Colormap mColorMap { };

        Atom mCloseAppMessage { };
        Atom mConfigDialogUpdated { };

        vector<Button*> mButtons;
        mutable recursive_mutex mButtonsMutLock;

        unique_ptr<QTimer> mAutoShowControlsTimer{nullptr};
        chrono::steady_clock::time_point mAutoShowCornerEnteredAt{};
        bool mAutoShowCornerEntered = false;
        bool mAutoShowCornerActivated = false;

        unique_ptr<QTimer> mAutoHideControlsTimer{nullptr};

        PinButton* mPinButton = nullptr;
        QuitButton* mQuitButton = nullptr;
        ConfigButton* mConfigButton = nullptr;
        MoveButton* mMoveButton = nullptr;
        SizeButton* mSizeButton = nullptr;

        // handleX11EventQueue.
        Window mTranslateWindow = None;
        int mTranslatePosX = -1;
        int mTranslatePosY = -1;

        // ButtonPress.
        QPoint mClickedWindowPosition;
        QPoint mClickedButtonPosition;

        QPoint mDragMoveButtonOffset{};
        QPoint mDragResizeButtonOffset{};

        bool mIsMouseClicked = false;
        bool mIsSizingWindow = false;
        bool mIsMovingWindow = false;

        int mPreviousDesktop = -1;

        // Optimization to avoid needless cursor raycasts.
        QPoint mCursorPrevHoverPosition{ -1, -1 };
        QPoint mCursorHoverPosition{};
};
