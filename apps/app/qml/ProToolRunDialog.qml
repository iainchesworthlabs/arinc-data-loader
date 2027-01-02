// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A call of a Pro tool, while it runs and when it has ended: what the tool reports, Stop, and one sentence at the end
// with the tool's own words quoted under it. The dialog shows what the CompanionModel says and decides nothing. It
// has no "run anyway", and a tool that stops for want of a licence is shown as it said, with a way to the Licence
// window.
AppDialog {
    id: dialog

    // The CompanionModel (apps/app/core).
    required property var companions

    // The person wants the Licence window (the tool said its licence does not cover it).
    signal licenceRequested()

    objectName: "proToolRunDialog"
    heading: dialog.companions.callTitle
    primaryText: qsTr("Close")
    secondaryText: dialog.companions.busy ? (dialog.companions.callStopPresses > 0 ? qsTr("End it now") : qsTr("Stop")) : ""
    width: Math.min(760, Overlay.overlay ? Overlay.overlay.width - 60 : 760)
    // While a tool runs the dialog cannot be put away by accident: Stop is how it ends.
    closePolicy: dialog.companions.busy ? Popup.NoAutoClose : Popup.CloseOnEscape
    initialFocus: "primary"

    property bool showDetails: false

    function openAddress(path) {
        const slashes = path.replace(/\\/g, "/");
        Qt.openUrlExternally("file://" + (slashes.startsWith("/") ? "" : "/") + slashes);
    }

    // Close is for when the call has ended.
    Binding {
        target: dialog.primaryItem
        property: "enabled"
        value: !dialog.companions.busy
    }

    onPrimaryClicked: {
        dialog.companions.dismissResult();
        dialog.showDetails = false;
        close();
    }
    onSecondaryClicked: dialog.companions.stop()

    content: ColumnLayout {
        Layout.fillWidth: true
        spacing: Theme.space3

        RowLayout {
            Layout.fillWidth: true
            visible: dialog.companions.busy
            spacing: Theme.space2

            BusyMark {
            }

            Text {
                objectName: "proToolPhase"
                Layout.fillWidth: true
                text: dialog.companions.callStopPresses === 0 ? dialog.companions.callPhase
                      : dialog.companions.callStopPresses === 1 ? qsTr("Asked the tool to stop. Press End it now to end it at once.")
                                                                 : qsTr("Ending the tool...")
                color: Theme.text
                font.pixelSize: Theme.fontBody
                wrapMode: Text.WordWrap
            }
        }

        Text {
            Layout.fillWidth: true
            visible: dialog.companions.callLines.length > 0
            text: qsTr("What the tool reports:")
            color: Theme.textMuted
            font.pixelSize: Theme.fontSmall
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 140
            visible: dialog.companions.callLines.length > 0
            color: Theme.neutral100
            border.color: Theme.divider

            ScrollView {
                id: lineScroll

                anchors.fill: parent
                anchors.margins: 1
                clip: true
                // Room for the bar, which lies over the text.
                rightPadding: mirrored ? 0 : linesBar.implicitWidth
                leftPadding: mirrored ? linesBar.implicitWidth : 0
                ScrollBar.vertical: AppScrollBar { id: linesBar; inScrollView: true }

                TextArea {
                    objectName: "proToolLines"
                    readOnly: true
                    text: dialog.companions.callLines.join("\n")
                    color: Theme.text
                    font.pixelSize: Theme.fontSmall
                    font.family: Theme.monoFamily
                    wrapMode: TextEdit.WrapAnywhere
                    background: null
                    Accessible.name: qsTr("What the tool reports")
                    onTextChanged: lineScroll.ScrollBar.vertical.position = 1.0 - lineScroll.ScrollBar.vertical.size
                }
            }
        }

        AppBanner {
            objectName: "proToolResult"
            Layout.fillWidth: true
            visible: dialog.companions.callState === "done"
            tone: dialog.companions.callTone === "ok" ? "success" : dialog.companions.callTone === "warn" ? "warning"
                  : dialog.companions.callTone === "fail" ? "error" : "info"
            text: dialog.companions.callSentence
        }

        // The tool's own words are English and are its, not the window's: quoted, and said to be the tool's.
        ColumnLayout {
            Layout.fillWidth: true
            visible: dialog.companions.callToolLines.length > 0
            spacing: Theme.space1

            Text {
                text: qsTr("The tool says:")
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall
            }

            Repeater {
                model: dialog.companions.callToolLines

                delegate: Text {
                    required property string modelData

                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.space3
                    text: "“" + modelData + "”"
                    color: Theme.text
                    font.pixelSize: Theme.fontSmall
                    font.family: Theme.monoFamily
                    wrapMode: Text.WrapAnywhere
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: dialog.companions.callState === "done"
            spacing: Theme.space2

            AppButton {
                objectName: "proToolShowLicence"
                visible: dialog.companions.callOffersLicence
                text: qsTr("Show the licence")
                onClicked: {
                    dialog.companions.dismissResult();
                    dialog.close();
                    dialog.licenceRequested();
                }
                Accessible.description: qsTr("Open the Licence window")
            }

            AppButton {
                objectName: "proToolOpenFolder"
                visible: dialog.companions.callFolder.length > 0
                text: qsTr("Open the folder")
                onClicked: dialog.openAddress(dialog.companions.callFolder)
                Accessible.description: qsTr("Open the folder the tool wrote to")
            }

            AppButton {
                objectName: "proToolOpenReport"
                visible: dialog.companions.callReportFile.length > 0
                text: qsTr("Open the report")
                onClicked: dialog.openAddress(dialog.companions.callReportFile)
                Accessible.description: qsTr("Open the report of the comparison")
            }

            AppButton {
                objectName: "proToolKeepRecords"
                visible: dialog.companions.callCanKeepRecords
                text: qsTr("Keep the records")
                onClicked: dialog.companions.keepRunRecords()
                Accessible.description: qsTr("Keep the records of this run in the archive")
            }

            Item {
                Layout.fillWidth: true
            }

            AppButton {
                objectName: "proToolDetails"
                visible: dialog.companions.callDetails.length > 0
                text: dialog.showDetails ? qsTr("Hide details") : qsTr("Show details")
                onClicked: dialog.showDetails = !dialog.showDetails
                Accessible.description: qsTr("Show the exit code and what was compared")
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: dialog.showDetails && dialog.companions.callState === "done"
            spacing: Theme.space2

            Text {
                objectName: "proToolDetailsText"
                Layout.fillWidth: true
                text: dialog.companions.callDetails
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall
                font.family: Theme.monoFamily
                wrapMode: Text.WrapAnywhere
            }

            AppButton {
                text: qsTr("Copy details")
                onClicked: licence.copyText(dialog.companions.callDetails)
                Accessible.description: qsTr("Copy the details to the clipboard")
            }
        }
    }
}
