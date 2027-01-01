
#include "Global.h"

#include <QStyleFactory>

/**
 * Simple class to represent a ConfigDialog.
 */
ConfigDialog::ConfigDialog(QWidget* parent) : QDialog(parent) {
    setWindowFlags(Qt::Dialog | Qt::Tool);
    resize(mSettingsHelper->getConfigDialogWidth(),
        mSettingsHelper->getConfigDialogHeight());

    // Set the window title.
    const QString FIRST_RECENTS_NAME = mRecentsHelper->RECENTS_NAMES[0];
    const QString APP_RECENT_NAME = mRecentsHelper->getAppRecentsName();

    QString TITLE = QString(APP_NAME);
    if (APP_RECENT_NAME != FIRST_RECENTS_NAME) {
        TITLE += " " + APP_RECENT_NAME;
    }
    TITLE += " Settings";
    setWindowTitle(QString(TITLE));

    // Create dialog, forms, & controls.
    mFormLayout = new QFormLayout();
    mFormLayout->setContentsMargins(0, FORM_TOP_BOTTOM_SPACING,
        0, FORM_TOP_BOTTOM_SPACING);
    mFormLayout->setVerticalSpacing(FORM_LAYOUT_ROW_SPACING);
    mFormLayout->setLabelAlignment(Qt::AlignRight);
    mFormLayout->setFormAlignment(Qt::AlignLeft);

    createConfigDialog();

    // Add the formlayout to a formcontainer.
    QWidget* formContainer = new QWidget();
    QHBoxLayout* containerLayout = new QHBoxLayout(formContainer);
    containerLayout->addStretch();
    containerLayout->addLayout(mFormLayout);
    containerLayout->addStretch();

    // Add the formcontainer to a scrollarea.
    QScrollArea* scrollArea = new QScrollArea();
    scrollArea->setWidget(formContainer);
    scrollArea->setWidgetResizable(true);
    scrollArea->setStyleSheet(
        "QScrollBar:vertical { width: 6px; background: #f5f6f7; } "
        "QScrollBar::handle:vertical { background: #5294e2; "
            "min-height: 30px; }"
    );

    // The whole thing wraps up into vbox layout.
    mMainLayout = new QVBoxLayout(this);
    mMainLayout->addWidget(scrollArea);

    // Create Buttons Layout.
    QHBoxLayout* mButtonLayout = new QHBoxLayout();

    // Create all buttons for the layout.
    mAboutButton = new QPushButton("About", this);
    mOkButton = new QPushButton("Ok", this);
    mCancelButton = new QPushButton("Cancel", this);

    // Ensure nothing defaults to having focus.
    mAboutButton->setAutoDefault(false);
    mOkButton->setAutoDefault(false);
    mCancelButton->setAutoDefault(false);

    // Add all buttons to the layout.
    mButtonLayout->addWidget(mAboutButton);
    mButtonLayout->addStretch();
    mButtonLayout->addWidget(mOkButton);
    mButtonLayout->addWidget(mCancelButton);

    // Add buttons widget to layout & set as Layout.
    mMainLayout->addLayout(mButtonLayout);
    setLayout(mMainLayout);

    // Connect all button click signals.
    connect(mAboutButton, &QPushButton::clicked, this,
        &ConfigDialog::showAboutDialog);
    connect(mOkButton, &QPushButton::clicked, this,
        &ConfigDialog::okConfigDialog);
    connect(mCancelButton, &QPushButton::clicked, this,
        &ConfigDialog::reject);

    // Init X11 message Atoms.
    mConfigDialogUpdated = XInternAtom(mDisplay,
        CONFIG_DIALOG_UPDATED_EVENT.c_str(), False);
}

/**
 * Load UI form with values from .Ini.
 */
void
ConfigDialog::loadConfigDialog() {
    for (int i = 0; i < mFormLayout->rowCount(); ++i) {
        const SettingsHelper::SettingsProperty THIS_SETTING =
            SettingsHelper::PROPERTIES[i];
        const QString THIS_KEY = THIS_SETTING.name;
        const SettingsPropertyType THIS_VALUETYPE =
            THIS_SETTING.valueType;
        const QString THIS_DEFAULT_VALUE = THIS_SETTING.initialValue;

        // Ignore Divider lines.
        if (THIS_VALUETYPE == DIVIDER_VALUETYPE) {
            continue;
        }

        // Get QLineEdit for Strings.
        if (THIS_VALUETYPE == STRING_VALUETYPE) {
            QLineEdit* stringEditWidget = nullptr;
            stringEditWidget = qobject_cast<QLineEdit*>(mFormLayout->
                itemAt(i, QFormLayout::FieldRole)->widget());
            if (stringEditWidget) {
                const QString VALUE = mSettingsHelper->getQSettings()->
                    value(THIS_KEY, THIS_DEFAULT_VALUE).toString();
                stringEditWidget->setText(VALUE);
            }
            continue;
        }

        // Get QlineEdit for Ints.
        if (THIS_VALUETYPE == INT_VALUETYPE) {
            QLineEdit* lineEditWidget = nullptr;
            lineEditWidget = qobject_cast<QLineEdit*>(mFormLayout->
                itemAt(i, QFormLayout::FieldRole)->widget());
            if (lineEditWidget) {
                const int VALUE = mSettingsHelper->getQSettings()->
                    value(THIS_KEY, THIS_DEFAULT_VALUE).toInt();
                lineEditWidget->setText(QString::number(VALUE));
            }
            continue;
        }

        // Get QCheckBox for Booleans.
        if (THIS_VALUETYPE == BOOL_VALUETYPE) {
            QCheckBox* checkboxWidget = nullptr;
            checkboxWidget = qobject_cast<QCheckBox*>(mFormLayout->
                itemAt(i, QFormLayout::FieldRole)->widget());
            if (checkboxWidget) {
                const QString VALUE = mSettingsHelper->getQSettings()->
                    value(THIS_KEY, THIS_DEFAULT_VALUE).toString();
                checkboxWidget->setCheckState(VALUE == "true" ?
                    Qt::Checked : Qt::Unchecked );
            }
            continue;
        }

        // Get QColorButton for Colors.
        if (THIS_VALUETYPE == COLOR_VALUETYPE) {
            ColorButton* colorButtonWidget = nullptr;
            colorButtonWidget = qobject_cast<ColorButton*>(mFormLayout->
                itemAt(i, QFormLayout::FieldRole)->widget());
            if (colorButtonWidget) {
                const QString VALUE = mSettingsHelper->getQSettings()->
                    value(THIS_KEY, THIS_DEFAULT_VALUE).toString();
                colorButtonWidget->setButtonColor(QColor(VALUE));
            }
            continue;
        }

        // Get QSlider for preferredDesktop.
        if (THIS_VALUETYPE == SLIDER_VALUETYPE) {
            QSlider* sliderEditWidget = nullptr;
            sliderEditWidget = qobject_cast<QSlider*>(mFormLayout->
                itemAt(i, QFormLayout::FieldRole)->widget());
            if (sliderEditWidget) {
                sliderEditWidget->setMinimum(mSettingsHelper->
                    getSettingsIntRangeMinimum(THIS_KEY));
                sliderEditWidget->setMaximum(mSettingsHelper->
                    getSettingsIntRangeMaximum(THIS_KEY));
                    const int VALUE = mSettingsHelper->getIntSetting(
                        THIS_KEY);
                    sliderEditWidget->setSliderPosition(VALUE);
            }
            continue;
        }

        // Load QComboBox for AUTOSHOW_CORNER.
        if (THIS_VALUETYPE == COMBOBOX_VALUETYPE) {
            if (THIS_KEY == SettingsHelper::AUTOSHOW_CORNER) {
                QComboBox* comboWidget = qobject_cast<QComboBox*>
                    (mFormLayout->itemAt(i, QFormLayout::FieldRole)->
                        widget());
                if (comboWidget) {
                    const QString LANG = mSettingsHelper->
                        getStringSetting(SettingsHelper::AUTOSHOW_CORNER);
                    const int LANG_INDEX = CORNER_OPTIONS.indexOf(LANG);
                    comboWidget->setCurrentIndex(LANG_INDEX);
                }
                continue;
            }
        }
    }
}

/**
 * Update any runtime dialog controls, range settings, etc.
 */
void
ConfigDialog::updateConfigDialog() {
    for (int i = 0; i < mFormLayout->rowCount(); ++i) {
        const SettingsHelper::SettingsProperty THIS_SETTING =
            SettingsHelper::PROPERTIES[i];
        const QString THIS_KEY = THIS_SETTING.name;
        const SettingsPropertyType THIS_VALUETYPE =
            THIS_SETTING.valueType;

        // Ignore Divider lines.
        if (THIS_VALUETYPE == DIVIDER_VALUETYPE) {
            continue;
        }

        // Reset desktop preference slider for 2 reasons.
        if (THIS_KEY == SettingsHelper::PREFERRED_DESKTOP) {
            QSlider* sliderEditWidget = nullptr;
            sliderEditWidget = qobject_cast<QSlider*>(mFormLayout->
                itemAt(i, QFormLayout::FieldRole)->widget());
            if (sliderEditWidget) {
                // Reset preferred desktop slider range maximum
                // as OS can change max desktops while dialog open.
                const int CURRENT_MAX = sliderEditWidget->maximum();
                const int ACTUAL_MAX = mXHelper->getMaximumDesktops() - 1;
                if (CURRENT_MAX != ACTUAL_MAX) {
                    sliderEditWidget->setMaximum(ACTUAL_MAX);
                }

                // Reset current desktop slider value as window drag
                // can change preferred desktop while dialog open.
                const int SLIDER_CURRENT = sliderEditWidget->
                    sliderPosition();
                const int VALUE_CURRENT = mSettingsHelper->getIntSetting(
                    mSettingsHelper->SettingsHelper::PREFERRED_DESKTOP);
                if (SLIDER_CURRENT != VALUE_CURRENT) {
                    sliderEditWidget->setSliderPosition(VALUE_CURRENT);
                }
            }
            continue;
        }

        // Reset Text Size slider if user scrolls control buttons.
        if (THIS_KEY == SettingsHelper::TEXT_SIZE) {
            QSlider* sliderEditWidget = nullptr;
            sliderEditWidget = qobject_cast<QSlider*>(mFormLayout->
                itemAt(i, QFormLayout::FieldRole)->widget());
            if (sliderEditWidget) {
                const int VALUE = mSettingsHelper->getIntSetting(
                    SettingsHelper::TEXT_SIZE);
                sliderEditWidget->setSliderPosition(VALUE);
            }
        }
    }
}

/**
 * Build the UI form layout.
 */
void
ConfigDialog::createConfigDialog() {

    const int SETTINGS_SIZE = SettingsHelper::PROPERTIES.size();
    for (int i = 0; i < SETTINGS_SIZE; i++) {
        const SettingsHelper::SettingsProperty THIS_SETTING =
            SettingsHelper::PROPERTIES[i];
        const QString THIS_KEY = THIS_SETTING.name;
        const SettingsPropertyType THIS_VALUETYPE =
            THIS_SETTING.valueType;

        // Get QLineEdit for Divider lines.
        if (THIS_VALUETYPE == DIVIDER_VALUETYPE) {
            QLabel* dividerWidget = new QLabel(this);
            dividerWidget->setObjectName(THIS_KEY);
            const int SLIDER_HEIGHT_VALUE = mSettingsHelper->
                getIntSetting(THIS_KEY);
            dividerWidget->setFixedHeight(SLIDER_HEIGHT_VALUE);
            mFormLayout->addRow("", dividerWidget);
            continue;
        }

        // Get QLineEdit for Strings.
        if (THIS_VALUETYPE == STRING_VALUETYPE) {
            QLineEdit* stringEditWidget = new QLineEdit(this);
            stringEditWidget->setObjectName(THIS_KEY);
            stringEditWidget->setFixedWidth(360);
            mFormLayout->addRow(THIS_KEY, stringEditWidget);
            continue;
        }

        // Get QlineEdit for Ints.
        if (THIS_VALUETYPE == INT_VALUETYPE) {
            QLineEdit* lineEditWidget = new QLineEdit(this);
            lineEditWidget->setObjectName(THIS_KEY);
            lineEditWidget->setFixedWidth(120);
            mFormLayout->addRow(THIS_KEY, lineEditWidget);
            continue;
        }

        // Get QCheckBox for Booleans.
        if (THIS_VALUETYPE == BOOL_VALUETYPE) {
            QCheckBox* checkboxWidget = new QCheckBox(this);
            checkboxWidget->setObjectName(THIS_KEY);
            mFormLayout->addRow(THIS_KEY, checkboxWidget);
            continue;
        }

        // Get QColorButton for Colors.
        if (THIS_VALUETYPE == COLOR_VALUETYPE) {
            ColorButton* colorButtonWidget = new ColorButton(
                THIS_KEY, this);
            colorButtonWidget->setObjectName(THIS_KEY);
            mFormLayout->addRow(THIS_KEY, colorButtonWidget);
            continue;
        }

        // Get QSlider for preferredDesktop.
        if (THIS_VALUETYPE == SLIDER_VALUETYPE) {
            QSlider* sliderEditWidget = new QSlider(Qt::Horizontal, this);
            sliderEditWidget->setObjectName(THIS_KEY);
            sliderEditWidget->setFixedWidth(120);
            mFormLayout->addRow(THIS_KEY, sliderEditWidget);

            if (THIS_KEY == SettingsHelper::PREFERRED_DESKTOP) {
                // Sliders with tick marks get Fusion stlye.
                sliderEditWidget->setTickInterval(1);
                sliderEditWidget->setTickPosition(QSlider::TicksBelow);
                sliderEditWidget->setStyle(QStyleFactory::create("Fusion"));
                connect(sliderEditWidget, &QSlider::valueChanged,
                    sliderEditWidget, [sliderEditWidget] (int value) {
                    // Use the calculated center of the slider for
                    // ToolTip, as updates happen during window drag and
                    // pointer is nowhere near the slider at that point.
                    const QPoint LOCAL_POSITION = sliderEditWidget->
                        rect().center();
                    const QPoint GLOBAL_POSITION = sliderEditWidget->
                        mapToGlobal(LOCAL_POSITION);
                    const QString TOOLTIP_TEXT = (value == -1) ?
                        "All" : "Desktop " + QString::number(value + 1);
                    QToolTip::showText(GLOBAL_POSITION, TOOLTIP_TEXT,
                        sliderEditWidget);
                });
                sliderEditWidget->installEventFilter(
                    new DesktopPreferenceHints(sliderEditWidget));
                continue;
            }

            // Nice tooltip on slow hover.
            if (THIS_KEY == SettingsHelper::AUTOSHOW_DELAY) {
                connect(sliderEditWidget, &QSlider::valueChanged,
                    sliderEditWidget, [sliderEditWidget] (int value) {
                    const QString TOOLTIP_TEXT = QString::number(value) +
                        (value == 1 ? " second" : " seconds");
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT,
                        sliderEditWidget);
                });
                sliderEditWidget->installEventFilter(
                    new AutoShowHideDelayHints(sliderEditWidget));
                continue;
            }

            // Nice tooltip on slow hover.
            if (THIS_KEY == SettingsHelper::AUTOHIDE_DELAY) {
                connect(sliderEditWidget, &QSlider::valueChanged,
                    sliderEditWidget, [sliderEditWidget] (int value) {
                    const QString TOOLTIP_TEXT = QString::number(value) +
                        (value == 1 ? " second" : " seconds");
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT,
                        sliderEditWidget);
                });
                sliderEditWidget->installEventFilter(
                    new AutoShowHideDelayHints(sliderEditWidget));
                continue;
            }

            if (THIS_KEY == SettingsHelper::TEXT_SIZE) {
                connect(sliderEditWidget, &QSlider::valueChanged,
                    sliderEditWidget, [sliderEditWidget] (int value) {
                    const QString TOOLTIP_TEXT = QString::number(value) +
                        " pts";
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT,
                        sliderEditWidget);
                });
                sliderEditWidget->installEventFilter(
                    new FontSizeHints(sliderEditWidget));
                continue;
            }

            if (THIS_KEY == SettingsHelper::BACKGROUND_OPACITY ||
                THIS_KEY == SettingsHelper::PANEL_OUTLINE_OPACITY ||
                THIS_KEY == SettingsHelper::TEXT_OPACITY ||
                THIS_KEY == SettingsHelper::WEED_CLOCK_OPACITY) {
                connect(sliderEditWidget, &QSlider::valueChanged,
                    sliderEditWidget, [sliderEditWidget] (int value) {
                    const int VALUE_PCT = 100 * value / 255;
                    const QString TOOLTIP_TEXT =
                        QString::number(VALUE_PCT) + "%";
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT,
                        sliderEditWidget);
                });
                sliderEditWidget->installEventFilter(
                    new OpacityHints(sliderEditWidget));
                continue;
            }
        }

        // Create QComboBox for AUTOSHOW_CORNER.
        if (THIS_VALUETYPE == COMBOBOX_VALUETYPE) {
            if (THIS_KEY == SettingsHelper::AUTOSHOW_CORNER) {
                QComboBox* comboWidget = new QComboBox(this);
                comboWidget->setItemDelegate(new ComboboxDelegate(
                    comboWidget));
                comboWidget->addItems(CORNER_OPTIONS);
                comboWidget->setObjectName(THIS_KEY);
                mFormLayout->addRow(THIS_KEY, comboWidget);
                continue;
            }
        }
    }
}

/**
 * Called on Ok button of Dialog clicked.
 */
void
ConfigDialog::okConfigDialog() {
    for (int i = 0; i < mFormLayout->rowCount(); ++i) {
        const SettingsHelper::SettingsProperty THIS_SETTING =
            SettingsHelper::PROPERTIES[i];
        const QString THIS_KEY = THIS_SETTING.name;
        const SettingsPropertyType THIS_VALUETYPE =
            THIS_SETTING.valueType;

        // Ignore Divider lines.
        if (THIS_VALUETYPE == DIVIDER_VALUETYPE) {
            continue;
        }

        // Get QLineEdit for Strings.
        if (THIS_VALUETYPE == STRING_VALUETYPE) {
            QLineEdit* stringEditWidget = nullptr;
            stringEditWidget = qobject_cast<QLineEdit*>(mFormLayout->
                itemAt(i, QFormLayout::FieldRole)->widget());
            if (stringEditWidget) {
                const QString VALUE = stringEditWidget->text();
                mSettingsHelper->getQSettings()->
                    setValue(THIS_KEY, VALUE);
            }
            continue;
        }

        // Get QlineEdit for Ints.
        if (THIS_VALUETYPE == INT_VALUETYPE) {
            QLineEdit* lineEditWidget = nullptr;
            lineEditWidget = qobject_cast<QLineEdit*>(mFormLayout->
                itemAt(i, QFormLayout::FieldRole)->widget());
            if (lineEditWidget) {
                const int VALUE = lineEditWidget->text().toInt();
                mSettingsHelper->getQSettings()->
                    setValue(THIS_KEY, VALUE);
            }
            continue;
        }

        // Get QCheckBox for Booleans.
        if (THIS_VALUETYPE == BOOL_VALUETYPE) {
            QCheckBox* checkboxWidget = nullptr;
            checkboxWidget = qobject_cast<QCheckBox*>(mFormLayout->
                itemAt(i, QFormLayout::FieldRole)->widget());
            if (checkboxWidget) {
                const bool VALUE = checkboxWidget->checkState();
                mSettingsHelper->getQSettings()->
                    setValue(THIS_KEY, VALUE);
            }
            continue;
        }

        // Get QColorButton for Colors.
        if (THIS_VALUETYPE == COLOR_VALUETYPE) {
            ColorButton* colorButtonWidget = nullptr;
            colorButtonWidget = qobject_cast<ColorButton*>(mFormLayout->
                itemAt(i, QFormLayout::FieldRole)->widget());
            if (colorButtonWidget) {
                const QString VALUE = colorButtonWidget->
                    getButtonColor().name();
                mSettingsHelper->getQSettings()->
                    setValue(THIS_KEY, VALUE);
            }
            continue;
        }

        // Get QSlider for preferredDesktop.
        if (THIS_VALUETYPE == SLIDER_VALUETYPE) {
            QSlider* sliderEditWidget = nullptr;
            sliderEditWidget = qobject_cast<QSlider*>(mFormLayout->
                itemAt(i, QFormLayout::FieldRole)->widget());
            if (sliderEditWidget) {
                const int VALUE = sliderEditWidget->value();
                mSettingsHelper->setIntSetting(THIS_KEY, VALUE);
            }
            continue;
        }

        // Accept QComboBox of AUTOSHOW_CORNER.
        if (THIS_VALUETYPE == COMBOBOX_VALUETYPE) {
            if (THIS_KEY == SettingsHelper::AUTOSHOW_CORNER) {
                QComboBox* comboWidget = nullptr;
                comboWidget = qobject_cast<QComboBox*>(mFormLayout->
                    itemAt(i, QFormLayout::FieldRole)->widget());
                if (comboWidget) {
                    const QString VALUE = comboWidget->currentText();
                    mSettingsHelper->setStringSetting(THIS_KEY, VALUE);
                }
                continue;
            }
        }
    }

    // Signal X11 thread we're updated.
    sendConfigDialogUpdatedEvent();

    // And done.
    accept();
}

/**
 * Send an event to the X11 thread telling it to update
 * with new user config settings.
 */
void
ConfigDialog::sendConfigDialogUpdatedEvent() {
    XEvent event{};
    event.xclient.type = ClientMessage;
    event.xclient.window = getWindow();
    event.xclient.message_type = mConfigDialogUpdated;

    event.xclient.format = 32;
    event.xclient.data.l[0] = 12345;

    XSendEvent(mDisplay, getWindow(), False, NoEventMask, &event);
    XFlush(mDisplay);
}

/**
 * Keep users preferred Dialog size.
 */
void
ConfigDialog::resizeEvent(QResizeEvent* event) {
    QDialog::resizeEvent(event);

    // Handle new dialog size.
    const QSize CONFIG_SIZE = event->size();
    mSettingsHelper->setConfigDialogWidth(CONFIG_SIZE.width());
    mSettingsHelper->setConfigDialogHeight(CONFIG_SIZE.height());
}

/**
 * Show this apps "About" dialog.
 */
void
ConfigDialog::showAboutDialog() {
    mAboutDialog = new AboutDialog(this);

    mAboutDialog->show();
    mAboutDialog->raise();
    mAboutDialog->activateWindow();
}
