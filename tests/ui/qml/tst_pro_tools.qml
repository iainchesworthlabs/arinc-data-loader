// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtTest

// What the loader's window shows of the Pro tools (docs/plan/companion-seam.md, sections 7 and 9): nothing at all in
// a Community window with no Pro package, a list that says none was found when the licence offers Pro, a list that
// says what was found and why a companion that failed a check was not used, the buttons of the three roles only
// where a companion that was found and checked fills the role (and never greyed for a licence), a tool that is run
// and stopped, the tool's own sentence when its licence does not cover it, and a window that asks before it closes
// on a tool that runs. The companion is held in memory and its tools are scripted programs on the fake platform
// (`companionRig`); the licence is the suite's `licence` (`licenceRig`).
TestCase {
    id: testCase

    name: "ProTools"
    when: windowShown
    width: 1280
    height: 900

    property var mainWindow: null

    function find(name) {
        const item = harness.findItem(mainWindow, name)
        verify(item !== null, "there is no item called " + name)
        return item
    }

    function findIn(parent, name) {
        const item = harness.findItem(parent, name)
        verify(item !== null, "there is no item called " + name)
        return item
    }

    function open(dialogName) {
        const dialog = find(dialogName)
        dialog.open()
        tryVerify(function() { return dialog.opened })
        return dialog
    }

    function closeDialog(dialog) {
        dialog.close()
        tryVerify(function() { return !dialog.visible })
    }

    function click(item) {
        verify(item.visible, "the button is not visible")
        verify(item.enabled, "the button is disabled")
        // A button that has just appeared is laid out in the next frame: click it where it is, not where it was.
        waitForRendering(mainWindow.contentItem)
        mouseClick(item)
        wait(50)
    }

    function pointAtTheTarget() {
        appModel.targetAddress = "10.0.0.2"
        appModel.thwIdPos = "HNPFMS_L"
    }

    // An Information operation, so that the window has a record of it.
    function readInformation() {
        pointAtTheTarget()
        harness.resetTarget()
        click(find("readInformationButton"))
        tryCompare(appModel, "resultState", 1, 20000)
        tryVerify(function() { return !appModel.busy }, 20000)
        tryVerify(function() { return appModel.hasRecord })
    }

    function endTheCall() {
        const dialog = find("proToolRunDialog")
        tryVerify(function() { return !companions.busy }, 20000)
        tryCompare(companions, "callState", "done", 20000)
        return dialog
    }

    function initTestCase() {
        verify(harness.ready(), "the media set could not be written")
        appModel.completeFirstRun()
        const component = Qt.createComponent(mainQmlUrl)
        verify(component.status === Component.Ready, component.errorString())
        mainWindow = component.createObject(null, { "app": appModel })
        verify(mainWindow !== null, "Main.qml did not make a window")
        mainWindow.width = 1400
        mainWindow.height = 1400
        waitForRendering(mainWindow.contentItem)
        wait(50)
    }

    function cleanupTestCase() {
        if (mainWindow) {
            mainWindow.close()
            mainWindow.destroy()
            mainWindow = null
        }
    }

    function init() {
        licenceRig.use("none")
        companionRig.use("none")
    }

    function cleanup() {
        const run = find("proToolRunDialog")
        if (run.opened)
            closeDialog(run)
        const tools = find("proToolsDialog")
        if (tools.opened)
            closeDialog(tools)
        const licenceDialog = find("licenceDialog")
        if (licenceDialog.opened)
            closeDialog(licenceDialog)
    }

    // ---- what the two editions show ----

    function test_a_community_window_with_no_pro_tools_shows_nothing_and_points_to_nothing() {
        const dialog = open("licenceDialog")
        compare(licence.edition, "community")
        verify(!findIn(dialog, "licenceProTools").visible, "the Licence window points to Pro tools")
        verify(harness.findItemByText(dialog, "No Pro tools were found on this computer.") === null)
        closeDialog(dialog)
        // No button of a role anywhere in the window.
        verify(!find("runPlanButton").visible)
        verify(!find("keepRecordButton").visible)
        verify(!find("compareRecordButton").visible)
        verify(!companions.canKeepRecord && !companions.canAuditRecord && !companions.canRunPlan)
        // And nothing was started or searched for outside the roots.
        compare(companionRig.started().length, 0)
    }

    function test_a_paid_licence_with_no_pro_tools_gets_a_list_that_says_none_was_found() {
        licenceRig.use("valid")
        const licenceDialog = open("licenceDialog")
        const button = findIn(licenceDialog, "licenceProTools")
        verify(button.visible)
        click(button)
        const list = find("proToolsDialog")
        tryVerify(function() { return list.opened })
        compare(findIn(list, "proToolsNone").text, "No Pro tools were found on this computer.")
        // The folders that were searched are named.
        verify(harness.findItemByText(list, "Folders searched:") !== null)
        verify(findIn(list, "proToolsRecords").visible === false)
        closeDialog(list)
    }

    function test_a_companion_that_was_found_is_listed_with_its_signer_and_its_roles() {
        companionRig.use("found")
        licenceRig.use("valid")
        const licenceDialog = open("licenceDialog")
        click(findIn(licenceDialog, "licenceProTools"))
        const list = find("proToolsDialog")
        tryVerify(function() { return list.opened })
        verify(harness.findItemByText(list, "Test tools, version 1.2.3") !== null)
        verify(harness.findItemByText(list, "Found and checked") !== null)
        verify(harness.findItemByText(list, "Signed with the key test-companion.") !== null)
        verify(harness.findItemByText(list, "Keeps the record of an operation in the archive") !== null)
        verify(harness.findItemByText(list, "Compares the record of an operation with a baseline") !== null)
        verify(harness.findItemByText(list, "Runs a load plan") !== null)
        verify(harness.findItemByText(list, "adl_rig  (pro.automation)") !== null)
        // No download, no connection: nothing in the list offers one.
        verify(harness.findItemByText(list, "Download") === null)
        closeDialog(list)
    }

    function test_a_companion_that_failed_a_check_says_why_and_offers_no_role() {
        companionRig.use("changed")
        verify(companions.listVisible, "the list is not offered although a companion was found")
        compare(find("runPlanButton").visible, false)
        const licenceDialog = open("licenceDialog")
        click(findIn(licenceDialog, "licenceProTools"))
        const list = find("proToolsDialog")
        tryVerify(function() { return list.opened })
        verify(harness.findItemByText(list, "Not used: failed a check") !== null)
        verify(harness.findItemByText(list,
               "A file of these Pro tools was changed after it was signed, or is not there. Copy the Pro package again.") !== null)
        verify(harness.findItemByText(list,
               "This window does not start these tools. The programs can still be run at a command line.") !== null)
        // The details are behind a button, and there is no way to run it anyway.
        verify(harness.findItemByText(list, "Show details") !== null)
        verify(harness.findItemByText(list, "Run anyway") === null)
        closeDialog(list)
        verify(!find("runPlanButton").visible)
    }

    // ---- the roles ----

    function test_the_buttons_of_the_roles_are_there_with_no_licence_and_are_not_greyed() {
        companionRig.use("found")
        licenceRig.use("none")
        compare(licence.edition, "community")
        const plan = find("runPlanButton")
        verify(plan.visible)
        verify(plan.enabled, "the plan button is greyed")
        readInformation()
        const keep = find("keepRecordButton")
        const compare_ = find("compareRecordButton")
        verify(keep.visible)
        verify(keep.enabled, "the keep button is greyed")
        verify(compare_.visible)
        verify(compare_.enabled)
        // The same with an ended licence.
        licenceRig.use("expired")
        verify(keep.visible && keep.enabled && plan.visible && plan.enabled && compare_.visible && compare_.enabled)
    }

    // Named so that it runs first: no operation has made a record yet (the window's model lives for the whole suite).
    function test_0_the_buttons_that_need_a_record_wait_for_one() {
        companionRig.use("found")
        verify(!appModel.hasRecord)
        verify(!find("keepRecordButton").visible)
        verify(!find("compareRecordButton").visible)
        verify(find("runPlanButton").visible)
    }

    function test_only_the_role_a_tool_fills_has_a_button() {
        companionRig.use("plan_only")
        verify(find("runPlanButton").visible)
        readInformation()
        verify(!find("keepRecordButton").visible)
        verify(!find("compareRecordButton").visible)
    }

    function test_keeping_the_record_runs_the_tool_and_says_what_it_did() {
        companionRig.use("found")
        readInformation()
        companions.archiveFolder = "/archive"
        click(find("keepRecordButton"))
        const dialog = find("proToolRunDialog")
        tryVerify(function() { return dialog.opened })
        endTheCall()
        compare(findIn(dialog, "proToolResult").text.indexOf("Kept 1 record") === 0, true)
        compare(companions.callTone, "ok")
        verify(findIn(dialog, "proToolOpenFolder").visible)
        verify(!findIn(dialog, "proToolShowLicence").visible)
        // The tool was asked its version, then given the record by path.
        const starts = companionRig.started()
        verify(starts.some(function(entry) { return entry.indexOf("adl_records|keep ") === 0 }), starts.join("\n"))
        // A line of the activity log says it.
        verify(harness.eventText().indexOf("Kept 1 record") >= 0, "the activity log does not say it")
        click(dialog.primaryItem)
        tryVerify(function() { return !dialog.visible })
        compare(companions.callState, "none")
    }

    function test_a_tool_with_no_licence_says_so_in_its_own_words_and_offers_the_licence() {
        companionRig.use("found")
        companionRig.behave("keep", "licence")
        readInformation()
        companions.archiveFolder = "/archive"
        click(find("keepRecordButton"))
        const dialog = find("proToolRunDialog")
        tryVerify(function() { return dialog.opened })
        endTheCall()
        compare(findIn(dialog, "proToolResult").text, "The licence does not cover this tool.")
        verify(harness.findItemByText(dialog, "“Your licence ended on 2026-11-01.”") !== null,
               "the tool's own sentence is not shown, quoted")
        verify(harness.findItemByText(dialog, "The tool says:") !== null)
        const show = findIn(dialog, "proToolShowLicence")
        verify(show.visible)
        click(show)
        const licenceDialog = find("licenceDialog")
        tryVerify(function() { return licenceDialog.opened })
        closeDialog(licenceDialog)
        compare(companions.callState, "none")
    }

    function test_a_plan_is_run_and_the_loader_waits() {
        companionRig.use("found")
        companionRig.behave("run", "hang")
        companions.runPlan(Qt.resolvedUrl("file:///p/rig.adlplan"))
        const dialog = find("proToolRunDialog")
        tryVerify(function() { return dialog.opened })
        tryVerify(function() { return companions.holdsLoaderPort })
        // No operation of the window starts while the plan holds the port, and the window says why.
        compare(appModel.externalBusy, true)
        verify(!appModel.canReadInformation)
        verify(find("readInformationButton").enabled === false)
        // Stop asks the tool to stop: it handles it, writes its end and finishes.
        click(dialog.secondaryItem)
        endTheCall()
        compare(companions.holdsLoaderPort, false)
        compare(appModel.externalBusy, false)
        click(dialog.primaryItem)
        tryVerify(function() { return !dialog.visible })
    }

    function test_a_second_press_of_stop_ends_a_tool_that_ignores_the_first() {
        companionRig.use("found")
        companionRig.behave("run", "stubborn")
        companions.runPlan(Qt.resolvedUrl("file:///p/rig.adlplan"))
        const dialog = find("proToolRunDialog")
        tryVerify(function() { return dialog.opened })
        tryVerify(function() { return companions.callLines.length > 0 })
        compare(dialog.secondaryText, "Stop")
        click(dialog.secondaryItem)
        compare(companions.callStopPresses, 1)
        tryCompare(dialog, "secondaryText", "End it now")
        click(dialog.secondaryItem)
        endTheCall()
        compare(findIn(dialog, "proToolResult").text, "Stopped.")
        click(dialog.primaryItem)
        tryVerify(function() { return !dialog.visible })
    }

    function test_a_plan_that_is_not_valid_shows_the_tools_errors_and_runs_nothing() {
        companionRig.use("found")
        companionRig.behave("check", "not_valid")
        companions.runPlan(Qt.resolvedUrl("file:///p/rig.adlplan"))
        const dialog = find("proToolRunDialog")
        tryVerify(function() { return dialog.opened })
        endTheCall()
        compare(findIn(dialog, "proToolResult").text, "The plan is not valid.")
        verify(harness.findItemByText(dialog, "“rig.adlplan: line 4, column 9: unknown key”") !== null)
        verify(!companionRig.started().some(function(entry) { return entry.indexOf("adl_rig|run") === 0 }))
        click(dialog.primaryItem)
        tryVerify(function() { return !dialog.visible })
    }

    function test_comparing_with_a_baseline_asks_which_target_and_says_matches_or_findings() {
        companionRig.use("found")
        readInformation()
        click(find("compareRecordButton"))
        const ask = find("proToolAuditDialog")
        tryVerify(function() { return ask.opened })
        // The id of the target is suggested from its name, and nothing is compared before a baseline is chosen.
        compare(findIn(ask, "proToolTargetId").text, "hnpfms-l")
        verify(!ask.primaryItem.enabled)
        ask.baseline = Qt.resolvedUrl("file:///b/site.adlbase")
        tryVerify(function() { return ask.primaryItem.enabled })
        companionRig.behave("audit", "findings")
        click(ask.primaryItem)
        const dialog = find("proToolRunDialog")
        tryVerify(function() { return dialog.opened })
        endTheCall()
        verify(findIn(dialog, "proToolResult").text.indexOf("2 finding") === 0, findIn(dialog, "proToolResult").text)
        verify(findIn(dialog, "proToolOpenReport").visible)
        const starts = companionRig.started()
        verify(starts.some(function(entry) { return entry.indexOf("adl_records|audit /b/site.adlbase --target hnpfms-l ") === 0 }),
               starts.join("\n"))
        click(dialog.primaryItem)
        tryVerify(function() { return !dialog.visible })
    }

    function test_a_tool_that_breaks_its_contract_is_said_to_have_done_so() {
        companionRig.use("found")
        companionRig.behave("keep", "broken")
        readInformation()
        companions.archiveFolder = "/archive"
        click(find("keepRecordButton"))
        const dialog = find("proToolRunDialog")
        tryVerify(function() { return dialog.opened })
        endTheCall()
        verify(findIn(dialog, "proToolResult").text.indexOf("The Pro tool did not do what its contract says") === 0)
        // The details are behind a button.
        const details = findIn(dialog, "proToolDetails")
        click(details)
        verify(findIn(dialog, "proToolDetailsText").visible)
        verify(findIn(dialog, "proToolDetailsText").text.indexOf("exit: code 0") >= 0)
        click(dialog.primaryItem)
        tryVerify(function() { return !dialog.visible })
    }

    // ---- the settings ----

    function test_the_record_of_every_operation_is_kept_only_when_that_is_turned_on() {
        companionRig.use("found")
        verify(!companions.keepAfterOperation, "it is on by default")
        companions.archiveFolder = "/archive"
        readInformation()
        compare(companionRig.started().filter(function(entry) { return entry.indexOf("adl_records|keep ") === 0 }).length, 0)

        const tools = open("proToolsDialog")
        const box = findIn(tools, "proToolsKeepAfter")
        verify(box.visible)
        compare(box.checked, false)
        box.click()
        compare(companions.keepAfterOperation, true)
        closeDialog(tools)

        // The next operation's record is kept with no question and no dialog.
        readInformation()
        tryVerify(function() {
            return companionRig.started().filter(function(entry) { return entry.indexOf("adl_records|keep ") === 0 }).length === 1
        }, 20000)
        tryVerify(function() { return !companions.busy }, 20000)
        verify(!find("proToolRunDialog").opened, "an automatic keep opened a dialog")
        verify(harness.eventText().indexOf("Kept 1 record") >= 0, "the activity log does not say it")
    }

    function test_the_archive_and_the_key_are_settings_that_the_list_shows() {
        companionRig.use("found")
        companions.archiveFolder = "file:///archive/here"
        const tools = open("proToolsDialog")
        verify(findIn(tools, "proToolsRecords").visible)
        verify(findIn(tools, "proToolsArchive").text.indexOf("archive") >= 0)
        compare(findIn(tools, "proToolsCopiesNote").text, "The copies in the archive are not signed.")
        verify(!findIn(tools, "proToolsSignedBy").visible)
        companions.keyFile = "file:///k/site.adlkey"
        compare(findIn(tools, "proToolsCopiesNote").text, "The copies in the archive are signed with the key file.")
        verify(findIn(tools, "proToolsSignedBy").visible)
        click(findIn(tools, "proToolsClearKey"))
        compare(companions.keyFile, "")
        closeDialog(tools)
    }

    // ---- closing ----

    function test_closing_the_window_while_a_tool_runs_asks_first() {
        companionRig.use("found")
        companionRig.behave("run", "stubborn")
        companions.runPlan(Qt.resolvedUrl("file:///p/rig.adlplan"))
        const run = find("proToolRunDialog")
        tryVerify(function() { return run.opened })
        tryVerify(function() { return companions.callLines.length > 0 })
        const close = find("proToolCloseDialog")
        mainWindow.close()
        tryVerify(function() { return close.opened })
        verify(mainWindow.visible, "the window closed without asking")
        // Keep working leaves everything as it was.
        click(close.secondaryItem)
        tryVerify(function() { return !close.visible })
        verify(companions.busy)
        // End it, so that the next test starts clean.
        companions.stop()
        companions.stop()
        endTheCall()
        click(run.primaryItem)
        tryVerify(function() { return !run.visible })
    }

    // ---- right to left ----

    function test_the_list_of_pro_tools_lays_out_right_to_left_in_hebrew() {
        companionRig.use("found")
        verify(languageManager.setLanguage("he"), "Hebrew is not a language")
        tryVerify(function() { return Qt.application.layoutDirection === Qt.RightToLeft })
        const tools = open("proToolsDialog")
        const records = findIn(tools, "proToolsRecords")
        verify(records.visible)
        // The label of a row is on the right and its button on the left.
        const choose = findIn(tools, "proToolsChooseArchive")
        const archive = findIn(tools, "proToolsArchive")
        waitForRendering(mainWindow.contentItem)
        wait(100)
        verify(choose.mapToItem(null, 0, 0).x < archive.mapToItem(null, 0, 0).x,
               "the button is not on the left in Hebrew: " + choose.mapToItem(null, 0, 0).x + " / " + archive.mapToItem(null, 0, 0).x)
        verify(tools.heading.length > 0)
        closeDialog(tools)
        languageManager.setLanguage("en")
        tryVerify(function() { return Qt.application.layoutDirection === Qt.LeftToRight })
    }
}
