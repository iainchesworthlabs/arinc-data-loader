// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// What the window asks before it hands the record of an Information operation to a Pro tool to compare with a
// baseline: which baseline file, and which target of it. The window does not open the baseline: it is the tool's own
// format, and the window passes its path.
AppDialog {
    id: dialog

    // The LoaderModel and the CompanionModel.
    required property var app
    required property var companions

    property url baseline: ""
    property string targetId: ""

    objectName: "proToolAuditDialog"
    heading: qsTr("Compare with a baseline")
    primaryText: qsTr("Compare")
    secondaryText: qsTr("Cancel")
    width: Math.min(640, Overlay.overlay ? Overlay.overlay.width - 60 : 640)
    initialFocusItem: targetField

    onAboutToShow: {
        dialog.targetId = dialog.companions.suggestTargetId(dialog.app.recordTarget);
        targetField.text = dialog.targetId;
    }

    onPrimaryClicked: {
        if (dialog.baseline.toString().length > 0 && dialog.targetId.length > 0) {
            dialog.companions.auditRecord(dialog.app.recordText, dialog.baseline, dialog.targetId);
            close();
        }
    }
    onSecondaryClicked: close()

    FileDialog {
        id: baselineDialog

        title: qsTr("Choose the baseline")
        nameFilters: [qsTr("Baselines (*.adlbase)"), qsTr("All files (*)")]
        onAccepted: dialog.baseline = selectedFile
    }

    // The primary needs both answers.
    Binding {
        target: dialog.primaryItem
        property: "enabled"
        value: dialog.baseline.toString().length > 0 && dialog.targetId.length > 0
    }

    content: ColumnLayout {
        Layout.fillWidth: true
        spacing: Theme.space3

        Text {
            Layout.fillWidth: true
            text: qsTr("The Pro tool compares the record of the operation that just ended with one target of a baseline. It asks no target and changes nothing.")
            color: Theme.textMuted
            font.pixelSize: Theme.fontBody
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.space2

            Text {
                Layout.preferredWidth: 150
                text: qsTr("Baseline file")
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall
            }

            Text {
                objectName: "proToolBaseline"
                Layout.fillWidth: true
                text: dialog.baseline.toString().length > 0 ? decodeURIComponent(dialog.baseline.toString().replace(/^file:\/{2,3}/, ""))
                                                             : qsTr("not chosen")
                color: Theme.text
                font.pixelSize: Theme.fontSmall
                font.family: Theme.monoFamily
                elide: Text.ElideMiddle
            }

            AppButton {
                objectName: "proToolChooseBaseline"
                text: qsTr("Choose...")
                onClicked: baselineDialog.open()
                Accessible.description: qsTr("Choose the baseline file")
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.space2

            Text {
                Layout.preferredWidth: 150
                text: qsTr("Target in the baseline")
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall
            }

            AppTextField {
                id: targetField

                objectName: "proToolTargetId"
                Layout.fillWidth: true
                placeholderText: qsTr("e.g. unit-1")
                onTextCommitted: (value) => dialog.targetId = value.trim()
                Accessible.name: qsTr("The id of the target in the baseline")
            }
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("The id is written in the baseline: lower-case letters, digits and hyphens.")
            color: Theme.textMuted
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
        }
    }
}
