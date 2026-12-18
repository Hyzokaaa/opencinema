// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import OpenLumiere.Vm

// Options, generated from the settings schema: categories on the left, a
// search that works in any language, one control per kind of setting.
Popup {
    id: dialog

    required property SettingsVm settings
    required property ActionsVm actions
    // For the Updates category: the version and a check button.
    property UpdatesVm updates: null
    // For Keyboard and mouse, and for searches.
    property KeymapVm keymap: null
    readonly property int keymapMatches: keymap && query.length > 0 ? (keymap.revision, keymap.commands(query).length) : 0

    // Up to this many choices show as buttons; more, as a drop-down list.
    readonly property int maxButtons: 6
    property string category: settings.categories.length > 0 ? settings.categories[0].id : ""
    readonly property string query: search.text.trim()
    readonly property var items: { settings.revision; return settings.settings(query, category) }

    readonly property string updateStatus: {
        if (!updates)
            return ""
        if (updates.checking)
            return qsTr("Checking for updates…")
        const at = updates.lastChecked
        const last = isNaN(at) ? qsTr("Never checked")
                               : qsTr("Last checked: %1").arg(at.toLocaleString(Qt.locale(), Locale.ShortFormat))
        if (updates.available)
            return qsTr("Version %1 is available").arg(updates.version) + "\n" + last
        if (updates.checkFailed)
            return qsTr("Could not check for updates") + "\n" + last
        return last
    }

    modal: true
    focus: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(900, parent ? parent.width - 48 : 900)
    height: Math.min(640, parent ? parent.height - 48 : 640)
    padding: 0
    onOpened: search.forceActiveFocus()
    onClosed: search.text = ""

    Overlay.modal: Rectangle { color: "#99000000" }

    background: Rectangle {
        radius: 14
        color: Theme.panel
        border.color: Theme.track
    }

    component Pill: Button {
        id: pill
        property bool selected: false
        focusPolicy: Qt.NoFocus
        hoverEnabled: true
        background: Rectangle {
            implicitHeight: 32
            radius: 8
            color: pill.selected ? Theme.accentSoft : (pill.hovered ? Theme.hover : Theme.control)
            border.color: pill.selected ? Theme.accent : Theme.track
        }
        contentItem: Text {
            text: pill.text
            color: pill.selected ? Theme.accent : Theme.text
            font.pixelSize: Theme.fontSize
            font.weight: pill.selected ? Font.DemiBold : Font.Normal
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            leftPadding: 12
            rightPadding: 12
        }
    }

    contentItem: ColumnLayout {
        spacing: 0

        // Title, search, close.
        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 16
            Layout.bottomMargin: 12
            spacing: 12
            Text {
                text: qsTr("Options")
                color: Theme.text
                font.pixelSize: 18
                font.weight: Font.DemiBold
            }
            TextField {
                id: search
                objectName: "settingsSearch"
                Layout.fillWidth: true
                placeholderText: qsTr("Search options")
                placeholderTextColor: Theme.textMuted
                color: Theme.text
                font.pixelSize: Theme.fontSize
                leftPadding: 34
                background: Rectangle {
                    implicitHeight: 36
                    radius: 8
                    color: Theme.control
                    border.color: search.activeFocus ? Theme.accent : Theme.track
                    SvgIcon {
                        anchors.verticalCenter: parent.verticalCenter
                        x: 10
                        path: "M11 5a6 6 0 1 0 0 12a6 6 0 1 0 0 -12z M20 20l-4.5 -4.5"
                        size: 16
                        color: Theme.textMuted
                    }
                }
                Keys.onEscapePressed: if (text.length > 0) text = ""; else dialog.close()
            }
            IconButton {
                tip: qsTr("Close")
                iconPath: Icons.close
                iconSize: 18
                onClicked: dialog.close()
            }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.line }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Categories.
            ColumnLayout {
                // Fixed width: its buttons fill it, it does not fill the row.
                Layout.fillWidth: false
                Layout.preferredWidth: 190
                Layout.maximumWidth: 190
                Layout.fillHeight: true
                Layout.topMargin: 10
                spacing: 2
                Repeater {
                    model: dialog.settings.categories
                    delegate: Button {
                        id: cat
                        required property var modelData
                        readonly property bool current: dialog.query.length === 0 && dialog.category === modelData.id
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        focusPolicy: Qt.NoFocus
                        hoverEnabled: true
                        text: modelData.title
                        onClicked: { search.text = ""; dialog.category = modelData.id }
                        background: Rectangle {
                            implicitHeight: 36
                            radius: 8
                            color: cat.current ? Theme.accentSoft : (cat.hovered ? Theme.hover : "transparent")
                        }
                        contentItem: Text {
                            text: cat.text
                            color: cat.current ? Theme.accent : Theme.text
                            font.pixelSize: Theme.fontSize
                            font.weight: cat.current ? Font.DemiBold : Font.Normal
                            verticalAlignment: Text.AlignVCenter
                            leftPadding: 12
                        }
                    }
                }
                Item { Layout.fillHeight: true }
            }
            Rectangle { Layout.fillHeight: true; implicitWidth: 1; color: Theme.line }

            // Settings of the category, or search results.
            ListView {
                id: list
                objectName: "settingsList"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: dialog.items
                spacing: 0
                topMargin: 6
                bottomMargin: 12

                // Updates: which version this is, when it last looked for a
                // newer one, and a check right now. The answer shows here:
                // the usual prompt and messages are beneath this dialog.
                // Explicit heights, not a Column: a footer that takes its
                // size a frame late leaves its buttons out of reach.
                footer: Item {
                    width: list.width
                    height: updatesRow.height + (keymapLoader.shown ? keymapLoader.height + 16 : 0)
                    Item {
                        id: updatesRow
                        objectName: "updatesRow"
                        readonly property bool shown: dialog.updates !== null && dialog.category === "updates"
                                                      && dialog.query.length === 0
                        width: parent.width
                        height: shown ? checkRow.implicitHeight + 28 : 0
                        visible: shown
                        RowLayout {
                            id: checkRow
                            anchors { left: parent.left; right: parent.right; top: parent.top }
                            anchors { topMargin: 20; leftMargin: 20; rightMargin: 20 }
                            spacing: 16
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 3
                                Text {
                                    Layout.fillWidth: true
                                    text: dialog.updates ? qsTr("You have version %1").arg(dialog.updates.currentVersion) : ""
                                    color: Theme.text
                                    font.pixelSize: 14
                                    font.weight: Font.DemiBold
                                    wrapMode: Text.WordWrap
                                }
                                Text {
                                    objectName: "checkUpdatesStatus"
                                    Layout.fillWidth: true
                                    text: dialog.updateStatus
                                    color: dialog.updates && dialog.updates.available ? Theme.accent : Theme.textDim
                                    font.pixelSize: Theme.smallFontSize
                                    wrapMode: Text.WordWrap
                                }
                            }
                            Pill {
                                readonly property string actionId: dialog.updates && dialog.updates.available
                                                                 ? "updates.show" : "updates.check"
                                objectName: "checkUpdatesButton"
                                selected: actionId === "updates.show"
                                text: (dialog.actions.language, dialog.actions.title(actionId))
                                enabled: dialog.updates !== null && !dialog.updates.checking
                                opacity: enabled ? 1 : 0.5
                                onClicked: {
                                    if (actionId === "updates.show")
                                        dialog.close()
                                    dialog.actions.trigger(actionId)
                                }
                            }
                        }
                    }

                    // Keyboard and mouse: the keymap page; with a search,
                    // the commands that match.
                    Loader {
                        id: keymapLoader
                        readonly property bool shown: dialog.keymap !== null
                            && (dialog.query.length > 0 ? dialog.keymapMatches > 0 : dialog.category === "keyboard")
                        x: 20
                        y: updatesRow.height
                        width: parent.width - 40
                        height: item ? item.implicitHeight : 0
                        active: shown
                        visible: shown
                        sourceComponent: KeymapPage {
                            keymap: dialog.keymap
                            actions: dialog.actions
                            query: dialog.query
                        }
                    }
                }

                delegate: ColumnLayout {
                    id: row
                    required property var modelData
                    width: ListView.view.width
                    spacing: 6

                    Item { implicitHeight: 8 }
                    Text {
                        visible: dialog.query.length > 0
                        Layout.leftMargin: 20
                        text: row.modelData.categoryTitle
                        color: Theme.textMuted
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                        font.capitalization: Font.AllUppercase
                        font.letterSpacing: 0.5
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: 20
                        Layout.rightMargin: 20
                        spacing: 16
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 3
                            Text {
                                Layout.fillWidth: true
                                text: row.modelData.title
                                color: Theme.text
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                                wrapMode: Text.WordWrap
                            }
                            Text {
                                Layout.fillWidth: true
                                visible: text.length > 0
                                text: row.modelData.description
                                color: Theme.textDim
                                font.pixelSize: Theme.smallFontSize
                                wrapMode: Text.WordWrap
                            }
                        }
                        Switch {
                            id: toggle
                            visible: row.modelData.kind === "bool"
                            checked: row.modelData.value === true
                            focusPolicy: Qt.NoFocus
                            onToggled: dialog.actions.trigger("settings.set", { key: row.modelData.key, value: checked })
                            indicator: Rectangle {
                                implicitWidth: 40
                                implicitHeight: 22
                                radius: 11
                                color: toggle.checked ? Theme.accent : Theme.track
                                Rectangle {
                                    x: toggle.checked ? parent.width - width - 3 : 3
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 16
                                    height: 16
                                    radius: 8
                                    color: "white"
                                    Behavior on x { NumberAnimation { duration: 120 } }
                                }
                            }
                        }
                    }
                    // Many choices (languages): a drop-down list.
                    ComboBox {
                        id: combo
                        objectName: "choiceList"
                        readonly property var choices: row.modelData.choices || []
                        visible: row.modelData.kind === "choice" && choices.length > dialog.maxButtons
                        Layout.leftMargin: 20
                        Layout.preferredWidth: 280
                        implicitHeight: 34
                        focusPolicy: Qt.NoFocus
                        hoverEnabled: true
                        model: visible ? choices : []
                        textRole: "title"
                        valueRole: "value"
                        currentIndex: choices.findIndex(c => c.value === row.modelData.value)
                        onActivated: index => dialog.actions.trigger("settings.set",
                                                                     { key: row.modelData.key, value: choices[index].value })
                        background: Rectangle {
                            radius: 8
                            color: combo.hovered ? Theme.hover : Theme.control
                            border.color: combo.popup.visible ? Theme.accent : Theme.track
                        }
                        contentItem: Text {
                            leftPadding: 12
                            rightPadding: 32
                            text: combo.displayText
                            color: Theme.text
                            font.pixelSize: Theme.fontSize
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }
                        indicator: SvgIcon {
                            x: combo.width - width - 10
                            anchors.verticalCenter: parent.verticalCenter
                            path: "M7 10l5 5 5 -5"
                            size: 16
                            color: Theme.textDim
                        }
                        delegate: ItemDelegate {
                            id: option
                            required property var modelData
                            required property int index
                            width: ListView.view ? ListView.view.width : implicitWidth
                            implicitHeight: 32
                            hoverEnabled: true
                            highlighted: combo.highlightedIndex === index
                            contentItem: Text {
                                leftPadding: 6
                                text: option.modelData.title
                                color: option.index === combo.currentIndex ? Theme.accent : Theme.text
                                font.pixelSize: Theme.fontSize
                                font.weight: option.index === combo.currentIndex ? Font.DemiBold : Font.Normal
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                radius: 6
                                color: option.highlighted || option.hovered ? Theme.hover : "transparent"
                            }
                        }
                        popup: Popup {
                            y: combo.height + 4
                            width: combo.width
                            height: Math.min(contentItem.implicitHeight + topPadding + bottomPadding, 320)
                            padding: 6
                            contentItem: ListView {
                                clip: true
                                implicitHeight: contentHeight
                                model: combo.popup.visible ? combo.delegateModel : null
                                currentIndex: combo.highlightedIndex
                                ScrollIndicator.vertical: ScrollIndicator {}
                            }
                            background: Rectangle {
                                radius: 10
                                color: Theme.menu
                                border.color: Theme.track
                            }
                        }
                    }
                    Flow {
                        visible: row.modelData.kind === "choice" && !combo.visible
                        Layout.fillWidth: true
                        Layout.leftMargin: 20
                        Layout.rightMargin: 20
                        spacing: 8
                        Repeater {
                            model: row.modelData.choices
                            delegate: Pill {
                                required property var modelData
                                text: modelData.title
                                selected: row.modelData.value === modelData.value
                                onClicked: dialog.actions.trigger("settings.set", { key: row.modelData.key, value: modelData.value })
                            }
                        }
                    }
                    TextField {
                        id: textValue
                        visible: row.modelData.kind === "text"
                        Layout.fillWidth: true
                        Layout.leftMargin: 20
                        Layout.rightMargin: 20
                        text: row.modelData.value
                        color: Theme.text
                        font.pixelSize: Theme.fontSize
                        background: Rectangle {
                            implicitHeight: 34
                            radius: 8
                            color: Theme.control
                            border.color: textValue.activeFocus ? Theme.accent : Theme.track
                        }
                        onEditingFinished: if (text !== row.modelData.value)
                            dialog.actions.trigger("settings.set", { key: row.modelData.key, value: text })
                    }
                    Text {
                        visible: row.modelData.restartRequired
                        Layout.leftMargin: 20
                        text: qsTr("Takes effect the next time you open OpenLumière.")
                        color: Theme.textMuted
                        font.pixelSize: 11
                    }
                    Item { implicitHeight: 8 }
                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.rowLine }
                }

                Text {
                    anchors.centerIn: parent
                    visible: list.count === 0 && dialog.keymapMatches === 0
                    text: qsTr("No option matches “%1”.").arg(dialog.query)
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontSize
                }
            }
        }
    }
}
