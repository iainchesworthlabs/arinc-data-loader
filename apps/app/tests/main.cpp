// SPDX-License-Identifier: GPL-3.0-or-later
// QtTest has one main per executable; this one runs every test class and fails if any does.

#include "adl/app/companion_model.hpp"
#include "scratch_settings.hpp"
#include "test_classes.hpp"

#include <QCoreApplication>
#include <QTest>
#include <QTranslator>
#include <iostream>

int main(int argc, char* argv[])
{
    QCoreApplication application(argc, argv);
    // CompanionModelTest starts this program through a link and reads which folder it takes for its own.
    if (QCoreApplication::arguments().value(1) == QLatin1String("--program-folder"))
    {
        std::cout << adl::app::CompanionModel::system_environment().program_folder << std::flush;
        return 0;
    }
    // The application reads QSettings without arguments (its name and organisation), which on the
    // desktop is the real registry or configuration file. Tests have to be hermetic, so the
    // default format and place are moved into a scratch directory, and each test that stores
    // anything moves on to an empty one of its own (see scratch_settings.hpp).
    QCoreApplication::setOrganizationName(QStringLiteral("adl-tests"));
    QCoreApplication::setApplicationName(QStringLiteral("adl_app_tests"));
    adl::test::scratch_settings();
    // English has a catalogue of its own for the plural forms ("%n load(s)" is "1 load" or "2
    // loads" only through it); the application installs it, and so does the logic under test.
    QTranslator english;
    if (english.load(QStringLiteral("adl_app_en"), QStringLiteral(ADL_I18N_DIR)))
    {
        QCoreApplication::installTranslator(&english);
    }
    int failed = 0;
    {
        LanguageCodesTest test;
        failed += QTest::qExec(&test, argc, argv);
    }
    {
        AddressTest test;
        failed += QTest::qExec(&test, argc, argv);
    }
    {
        NoticeTextTest test;
        failed += QTest::qExec(&test, argc, argv);
    }
    {
        ModelsTest test;
        failed += QTest::qExec(&test, argc, argv);
    }
    {
        ControlsTest test;
        failed += QTest::qExec(&test, argc, argv);
    }
    {
        DownloadDirectoryTest test;
        failed += QTest::qExec(&test, argc, argv);
    }
    {
        EngineWorkerTest test;
        failed += QTest::qExec(&test, argc, argv);
    }
    {
        CompanionModelTest test;
        failed += QTest::qExec(&test, argc, argv);
    }
    {
        MediaSourceTest test;
        failed += QTest::qExec(&test, argc, argv);
    }
    {
        SettingsTest test;
        failed += QTest::qExec(&test, argc, argv);
    }
    {
        LoaderModelTest test;
        failed += QTest::qExec(&test, argc, argv);
    }
    {
        MessageTest test;
        failed += QTest::qExec(&test, argc, argv);
    }
    {
        WindowStateTest test;
        failed += QTest::qExec(&test, argc, argv);
    }
    return failed;
}
