// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// The Pro tools of this computer: the programs that the window can start (companions), what it found and checked,
// why one that failed a check was not used, and the settings of the one role that has any (keeping records).
// Reached from the Licence window. The dialog shows what the CompanionModel says and decides nothing: it never
// reads a file, never judges a signature and never looks at a licence. Nothing in it offers a download.
AppDialog {
    id: dialog

    // The CompanionModel (apps/app/core), a context property of the loader.
    required property var companions

    objectName: "proToolsDialog"
    heading: qsTr("Pro tools")
    primaryText: qsTr("Close")
    secondaryText: qsTr("Check again")
    width: Math.min(820, Overlay.overlay ? Overlay.overlay.width - 60 : 820)
    height: Math.min(720, Overlay.overlay ? Overlay.overlay.height - 60 : 720)

    onPrimaryClicked: close()
    onSecondaryClicked: dialog.companions.rescan()

    FolderDialog {
        id: archiveDialog

        title: qsTr("Choose the archive folder")
        onAccepted: dialog.companions.archiveFolder = selectedFolder
    }

    FileDialog {
        id: keyDialog

        title: qsTr("Choose the key file")
        nameFilters: [qsTr("Key files (*.adlkey)"), qsTr("All files (*)")]
        onAccepted: dialog.companions.keyFile = selectedFile
    }

    content: ScrollView {
        id: scroll

        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        contentWidth: availableWidth
        // Room for the bar, which lies over the content. It is kept also when there is no bar, so that the
        // text does not wrap again when the bar comes.
        rightPadding: mirrored ? 0 : toolsBar.implicitWidth + Theme.space2
        leftPadding: mirrored ? toolsBar.implicitWidth + Theme.space2 : 0
        ScrollBar.vertical: AppScrollBar { id: toolsBar; inScrollView: true }

        ColumnLayout {
            width: scroll.availableWidth
            spacing: Theme.space3

            Text {
                Layout.fillWidth: true
                text: qsTr("Pro tools are separate programs that this window can start. It looks for them in the folders below when it starts, checks that their files are the ones that were signed, and starts one only when you ask. It never downloads anything.")
                color: Theme.textMuted
                font.pixelSize: Theme.fontBody
                wrapMode: Text.WordWrap
            }

            Card {
                objectName: "proToolsFound"
                title: qsTr("On this computer")

                Text {
                    objectName: "proToolsNone"
                    Layout.fillWidth: true
                    visible: dialog.companions.companies.length === 0
                    text: dialog.companions.searching ? qsTr("Looking for Pro tools...")
                                                      : qsTr("No Pro tools were found on this computer.")
                    color: Theme.text
                    font.pixelSize: Theme.fontBody
                    wrapMode: Text.WordWrap
                }

                Repeater {
                    model: dialog.companions.companies

                    delegate: ColumnLayout {
                        id: companyRow

                        required property var modelData
                        property bool showDetails: false

                        Layout.fillWidth: true
                        spacing: Theme.space1

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.space3

                            Text {
                                Layout.fillWidth: true
                                text: companyRow.modelData.version.length > 0
                                      ? qsTr("%1, version %2").arg(companyRow.modelData.name).arg(companyRow.modelData.version)
                                      : companyRow.modelData.name
                                color: companyRow.modelData.status === "ok" ? Theme.text : Theme.textMuted
                                font.pixelSize: Theme.fontBody
                                font.family: Theme.headingFamily
                                font.weight: Font.DemiBold
                                wrapMode: Text.WordWrap
                            }

                            StatusChip {
                                text: companyRow.modelData.status === "ok" ? qsTr("Found and checked")
                                      : companyRow.modelData.status === "shadowed" ? qsTr("Not used")
                                                                                   : qsTr("Not used: failed a check")
                                tone: companyRow.modelData.status === "ok" ? "ok" : companyRow.modelData.status === "shadowed"
                                                                                   ? "neutral" : "warn"
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            visible: companyRow.modelData.sentence.length > 0
                            text: companyRow.modelData.sentence
                            color: Theme.text
                            font.pixelSize: Theme.fontBody
                            wrapMode: Text.WordWrap
                        }

                        Text {
                            Layout.fillWidth: true
                            visible: companyRow.modelData.signer.length > 0
                            text: companyRow.modelData.signer
                            color: Theme.textMuted
                            font.pixelSize: Theme.fontSmall
                            wrapMode: Text.WordWrap
                        }

                        Text {
                            Layout.fillWidth: true
                            text: companyRow.modelData.folder
                            color: Theme.textMuted
                            font.pixelSize: Theme.fontSmall
                            font.family: Theme.monoFamily
                            wrapMode: Text.WrapAnywhere
                        }

                        Repeater {
                            model: companyRow.modelData.tools

                            delegate: ColumnLayout {
                                id: toolRow

                                required property var modelData

                                Layout.fillWidth: true
                                Layout.leftMargin: Theme.space4
                                spacing: 0

                                Text {
                                    text: toolRow.modelData.name + (toolRow.modelData.feature.length > 0
                                                                    ? "  (" + toolRow.modelData.feature + ")" : "")
                                    color: Theme.text
                                    font.pixelSize: Theme.fontSmall
                                    font.family: Theme.monoFamily
                                }

                                Repeater {
                                    model: toolRow.modelData.roles

                                    delegate: Text {
                                        required property string modelData

                                        Layout.leftMargin: Theme.space3
                                        text: modelData
                                        color: Theme.textMuted
                                        font.pixelSize: Theme.fontSmall
                                    }
                                }
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            visible: companyRow.modelData.status === "failed"
                            text: qsTr("This window does not start these tools. The programs can still be run at a command line.")
                            color: Theme.textMuted
                            font.pixelSize: Theme.fontSmall
                            wrapMode: Text.WordWrap
                        }

                        AppButton {
                            visible: companyRow.modelData.status === "failed" && companyRow.modelData.detail.length > 0
                            text: companyRow.showDetails ? qsTr("Hide details") : qsTr("Show details")
                            onClicked: companyRow.showDetails = !companyRow.showDetails
                            Accessible.description: qsTr("Show what was compared")
                        }

                        Text {
                            Layout.fillWidth: true
                            visible: companyRow.showDetails
                            text: companyRow.modelData.detail
                            color: Theme.textMuted
                            font.pixelSize: Theme.fontSmall
                            font.family: Theme.monoFamily
                            wrapMode: Text.WrapAnywhere
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 1
                            color: Theme.divider
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: dialog.companions.searchNote.length > 0
                    text: dialog.companions.searchNote
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WordWrap
                }

                Text {
                    objectName: "proToolsKeyList"
                    Layout.fillWidth: true
                    visible: dialog.companions.keyListVisible
                    text: dialog.companions.keyListSummary
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WrapAnywhere
                }

                Repeater {
                    model: dialog.companions.ignoredKeyLists

                    delegate: Text {
                        required property string modelData

                        objectName: "proToolsIgnoredKeyList"
                        Layout.fillWidth: true
                        Layout.leftMargin: Theme.space3
                        text: modelData
                        color: Theme.textMuted
                        font.pixelSize: Theme.fontSmall
                        wrapMode: Text.WrapAnywhere
                    }
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Folders searched:")
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontSmall
                }

                Repeater {
                    model: dialog.companions.roots

                    delegate: Text {
                        required property string modelData

                        Layout.fillWidth: true
                        Layout.leftMargin: Theme.space3
                        text: modelData
                        color: Theme.textMuted
                        font.pixelSize: Theme.fontSmall
                        font.family: Theme.monoFamily
                        wrapMode: Text.WrapAnywhere
                    }
                }
            }

            Card {
                objectName: "proToolsRecords"
                visible: dialog.companions.canKeepRecord
                title: qsTr("Keeping records")

                Text {
                    Layout.fillWidth: true
                    text: qsTr("A Pro tool can keep the record of an operation in an archive. The record is the file that adl_load writes with --record. This window makes it when an operation ends.")
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WordWrap
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.space2

                    Text {
                        Layout.preferredWidth: 150
                        text: qsTr("Archive folder")
                        color: Theme.textMuted
                        font.pixelSize: Theme.fontSmall
                    }

                    Text {
                        objectName: "proToolsArchive"
                        Layout.fillWidth: true
                        text: dialog.companions.archiveFolder.length > 0 ? dialog.companions.archiveFolder : qsTr("not set")
                        color: Theme.text
                        font.pixelSize: Theme.fontSmall
                        font.family: Theme.monoFamily
                        elide: Text.ElideMiddle
                    }

                    AppButton {
                        objectName: "proToolsChooseArchive"
                        text: qsTr("Choose...")
                        onClicked: archiveDialog.open()
                        Accessible.description: qsTr("Choose the archive folder")
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.space2

                    Text {
                        Layout.preferredWidth: 150
                        text: qsTr("Key file")
                        color: Theme.textMuted
                        font.pixelSize: Theme.fontSmall
                    }

                    Text {
                        objectName: "proToolsKey"
                        Layout.fillWidth: true
                        text: dialog.companions.keyFile.length > 0 ? dialog.companions.keyFile : qsTr("none")
                        color: Theme.text
                        font.pixelSize: Theme.fontSmall
                        font.family: Theme.monoFamily
                        elide: Text.ElideMiddle
                    }

                    AppButton {
                        objectName: "proToolsChooseKey"
                        text: qsTr("Choose...")
                        onClicked: keyDialog.open()
                        Accessible.description: qsTr("Choose the key file that signs the copies")
                    }

                    AppButton {
                        objectName: "proToolsClearKey"
                        visible: dialog.companions.keyFile.length > 0
                        text: qsTr("Clear")
                        onClicked: dialog.companions.keyFile = ""
                        Accessible.description: qsTr("Keep the copies unsigned")
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    visible: dialog.companions.keyFile.length > 0
                    spacing: Theme.space2

                    Text {
                        Layout.preferredWidth: 150
                        text: qsTr("Signed by")
                        color: Theme.textMuted
                        font.pixelSize: Theme.fontSmall
                    }

                    AppTextField {
                        objectName: "proToolsSignedBy"
                        Layout.fillWidth: true
                        text: dialog.companions.signedBy
                        placeholderText: qsTr("e.g. Test bench 4")
                        onTextCommitted: (value) => dialog.companions.signedBy = value
                        Accessible.name: qsTr("Signed by")
                    }
                }

                Text {
                    objectName: "proToolsCopiesNote"
                    Layout.fillWidth: true
                    text: dialog.companions.copiesNote
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WordWrap
                }

                AppCheckBox {
                    objectName: "proToolsKeepAfter"
                    text: qsTr("Keep the record of every operation when it ends")
                    note: qsTr("Off unless you turn it on. It asks nothing; how it went is a line of the activity log.")
                    checked: dialog.companions.keepAfterOperation
                    onToggled: (value) => dialog.companions.keepAfterOperation = value
                }
            }

            Text {
                Layout.fillWidth: true
                visible: dialog.companions.canAuditRecord || dialog.companions.canRunPlan
                text: qsTr("What a tool writes when it compares a record or runs a plan goes to %1.").arg(dialog.companions.runsFolder)
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall
                font.family: Theme.monoFamily
                wrapMode: Text.WrapAnywhere
            }
        }
    }
}
