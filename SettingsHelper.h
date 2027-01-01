
#pragma once

/**
 * SettingsHelper provides a permanant keyed values
 * store for user preferences in a file tied to appName.
 */
enum SettingsPropertyType {
    NONE_VALUETYPE,
    STRING_VALUETYPE,
    INT_VALUETYPE,
    BOOL_VALUETYPE,
    COLOR_VALUETYPE,
    SLIDER_VALUETYPE,
    DIVIDER_VALUETYPE,
    COMBOBOX_VALUETYPE
};

class SettingsHelper {
    #define IC_QString static inline const QString

    public:

        // Configurable.
        IC_QString TEXT_COLOR = "Text Color";
        IC_QString TEXT_OPACITY = "Text Opacity";
        IC_QString TEXT_SIZE = "Text Size";

        IC_QString PANEL_OUTLINE_COLOR = "Outline Color";
        IC_QString PANEL_OUTLINE_OPACITY = "Outline Opacity";

        IC_QString BACKGROUND_COLOR = "Background Color";
        IC_QString BACKGROUND_OPACITY = "Background Opacity";

        IC_QString SHOW_WEED_CLOCK = "Observe Weedclock Time";
        IC_QString WEED_CLOCK_COLOR = "Weedtime Color";
        IC_QString WEED_CLOCK_OPACITY = "Weedtime Opacity";

        IC_QString ON_TOP_INSTEAD = "Stick to Top";
        IC_QString ALLOW_DESKTOP_DRAG = "Allow Desktop Drag";
        IC_QString PREFERRED_DESKTOP = "Preferred Desktop";

        IC_QString AUTOSHOW_CONTROLS = "Auto show Controls";
        IC_QString AUTOSHOW_DELAY = "Auto show Delay";
        IC_QString AUTOSHOW_CORNER = "Auto show Corner";

        IC_QString AUTOHIDE_CONTROLS = "Auto hide Controls";
        IC_QString AUTOHIDE_DELAY = "Auto hide Delay";


        // Settings property struct.
        struct SettingsProperty {
            QString name = "";
            SettingsPropertyType valueType = NONE_VALUETYPE;
            QString initialValue = "";
            int rangeMinimum = numeric_limits<int>::min();
            int rangeMaximum = numeric_limits<int>::max();
        };

        // App configurables. Entries determine order of
        // appearance in Dialog.
        static inline const vector<SettingsProperty> PROPERTIES = {
            { .name = TEXT_COLOR,
              .valueType = COLOR_VALUETYPE, .initialValue = "black",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .name = TEXT_OPACITY,
              .valueType = SLIDER_VALUETYPE, .initialValue = "255",
              .rangeMinimum = 0, .rangeMaximum = 255
            },
            { .name = TEXT_SIZE,
              .valueType = SLIDER_VALUETYPE, .initialValue = "42",
              .rangeMinimum = 10, .rangeMaximum = 80
            },
            { .name = "divider20",
              .valueType = DIVIDER_VALUETYPE, .initialValue = "5",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .name = PANEL_OUTLINE_COLOR,
              .valueType = COLOR_VALUETYPE, .initialValue = "blue",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .name = PANEL_OUTLINE_OPACITY,
              .valueType = SLIDER_VALUETYPE, .initialValue = "255",
              .rangeMinimum = 0, .rangeMaximum = 255
            },
            { .name = "divider10",
              .valueType = DIVIDER_VALUETYPE, .initialValue = "5",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .name = BACKGROUND_COLOR,
              .valueType = COLOR_VALUETYPE, .initialValue = "white",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .name = BACKGROUND_OPACITY,
              .valueType = SLIDER_VALUETYPE, .initialValue = "255",
              .rangeMinimum = 0, .rangeMaximum = 255
            },
            { .name = "divider00",
              .valueType = DIVIDER_VALUETYPE, .initialValue = "05",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .name = SHOW_WEED_CLOCK,
              .valueType = BOOL_VALUETYPE, .initialValue = "true",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .name = WEED_CLOCK_COLOR,
              .valueType = COLOR_VALUETYPE, .initialValue = "#00faff",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .name = WEED_CLOCK_OPACITY,
              .valueType = SLIDER_VALUETYPE, .initialValue = "255",
              .rangeMinimum = 0, .rangeMaximum = 255
            },
            { .name = "divider30",
              .valueType = DIVIDER_VALUETYPE, .initialValue = "5",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .name = ON_TOP_INSTEAD,
              .valueType = BOOL_VALUETYPE, .initialValue = "true",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .name = ALLOW_DESKTOP_DRAG,
              .valueType = BOOL_VALUETYPE, .initialValue = "true",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .name = PREFERRED_DESKTOP,
              .valueType = SLIDER_VALUETYPE, .initialValue = "-1",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .name = "divider40",
              .valueType = DIVIDER_VALUETYPE, .initialValue = "5",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .name = AUTOSHOW_CONTROLS,
              .valueType = BOOL_VALUETYPE, .initialValue = "true",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .name = AUTOSHOW_DELAY,
              .valueType = SLIDER_VALUETYPE, .initialValue = "0",
              .rangeMinimum = 0, .rangeMaximum = 9
            },
            { .name = AUTOSHOW_CORNER,
              .valueType = COMBOBOX_VALUETYPE,
              .initialValue = "Top-Right",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .name = "divider50",
              .valueType = DIVIDER_VALUETYPE, .initialValue = "5",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .name = AUTOHIDE_CONTROLS,
              .valueType = BOOL_VALUETYPE, .initialValue = "false",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .name = AUTOHIDE_DELAY,
              .valueType = SLIDER_VALUETYPE, .initialValue = "4",
              .rangeMinimum = 1, .rangeMaximum = 9
            }
        };

        SettingsHelper();
        ~SettingsHelper();

        /**
         * Getters for window minimum Width & Height.
         */
        double getWindowMinimumWidth();
        double getWindowMinimumHeight();

        /**
         * Setters for window minimum Width & Height.
         */
        void setWindowMinimumWidth(const double width);
        void setWindowMinimumHeight(const double height);

        /**
         * Getters for window x & y, w & h.
         */
        double getWindowXPos();
        double getWindowYPos();
        double getWindowWidth();
        double getWindowHeight();

        /**
         * Setters for window x & y, w & h.
         */
        void setWindowXPos(const double xPos);
        void setWindowYPos(const double yPos);
        void setWindowWidth(const double width);
        void setWindowHeight(const double height);

        /**
         * Getters for canvas x & y, w & h.
         */
        double getCanvasXPos();
        double getCanvasYPos();
        double getCanvasWidth();
        double getCanvasHeight();

        /**
         * Setters for canvas x & y, w & h.
         */
        void setCanvasXPos(const double xPos);
        void setCanvasYPos(const double yPos);
        void setCanvasWidth(const double width);
        void setCanvasHeight(const double height);

        /**
         * Getters & Setters for Config Dialog w & h.
         */
        double getConfigDialogWidth();
        void setConfigDialogWidth(const double width);

        double getConfigDialogHeight();
        void setConfigDialogHeight(const double height);

        /**
         * Getters & setters of window config mode.
         */
        bool getConfigMode();
        void setConfigMode(const bool state);

        /**
         * Getters & setters for user configurable bool settings.
         */
        bool getBoolSetting(const QString setting);
        void setBoolSetting(const QString setting, const bool value);

        /**
         * Getters & setters for user configurable int settings.
         */
        int getIntSetting(const QString setting);
        void setIntSetting(const QString setting, int value);

        /**
         * Getter for user configurable XRenderColor settings.
         */
        XRenderColor getColorSetting(const QString setting);

        /**
         * Getters & setters for user configurable string settings.
         */
        QString getStringSetting(const QString setting);
        void setStringSetting(const QString setting,
            const QString value);

        /**
         * Each runtime start we ensure Settings keys & default values
         * are flushed to .ini file for ConfigDialog to load & modify.
         */
        void ensureSettingsAreConfigurable();

        /**
         * Return the value type of a Setting by key.
         */
        SettingsPropertyType getSettingsValueType(const QString key);

        /**
         * Return the default value of a Setting by key.
         */
        QString getSettingsDefaultValue(const QString key);

        /**
         * Get a Minimum int value to load a UI widget.
         */
        int getSettingsIntRangeMinimum(const QString key);

        /**
         * Get a Maximum int value to load a UI widget.
         */
        int getSettingsIntRangeMaximum(const QString key);

        /**
         * Helper to return a new QSettings object for pref
         * access based on our appName.
         */
        QSettings* getQSettings();

    private:
        // Members.
        QString mSettingsApp = "";

        QSettings* mQSettings = nullptr;

        /**
         * Helper to return a QSettings filename from appName.
         */
        QString getQSettingsFile();
};