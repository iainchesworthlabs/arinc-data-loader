// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/app/companion_model.hpp"
#include "adl/app/loader_model.hpp"
#include "adl/ui/build_info.hpp"
#include "adl/ui/fonts.hpp"
#include "adl/ui/language_manager.hpp"
#include "adl/ui/licence_model.hpp"
#include "adl/ui/settings_location.hpp"
#include "adl/ui/smoke_test.hpp"
#include "adl/ui/version.hpp"
#include "adl/ui/window_icon.hpp"
#include "adl/ui/window_state.hpp"
#include "frame_profiler.hpp"

#include <adl/profiling.hpp>

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QVariant>
#include <optional>

int main(int argc, char* argv[])
{
    QGuiApplication application(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("ARINC Data Loader"));
    QGuiApplication::setApplicationVersion(QString::fromLatin1(adl::ui::kVersion));
    QGuiApplication::setOrganizationName(QStringLiteral("iainchesworthlabs"));
    // ADL_SETTINGS_DIR moves the preferences into an ini file there (the tests set it).
    adl::ui::redirect_settings_from_environment();

    adl::ui::register_fonts();
    adl::ui::set_window_icon(QStringLiteral("adl_app"));

    adl::profiling::thread_name("gui");
    adl::profiling::app_info("ARINC Data Loader");

    // One look on every desktop, drawn by Qt Quick itself (the style can still be overridden with
    // QT_QUICK_CONTROLS_STYLE).
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE"))
    {
        QQuickStyle::setStyle(QStringLiteral("Fusion"));
    }

    // Declared before the engine, so the engine's thread is stopped after the window has gone.
    adl::app::LoaderModel model;

    // What the programs say about the licence on this computer. Declared before the engine too: the
    // windows read it until they are gone.
    adl::ui::LicenceModel licence_model;

    // The operation record that the window makes when an operation ends says which program and which licence it ran
    // under, as the record of adl_load does (the licence in force, with its number).
    model.setRecordContext(QString::fromLatin1(adl::ui::kVersion),
                           [&licence_model]() -> std::optional<adl::loader_core::RecordedLicence>
                           {
                               adl::loader_core::RecordedLicence recorded;
                               recorded.edition = licence_model.edition().toStdString();
                               recorded.state = licence_model.state().toStdString();
                               const QString state = licence_model.state();
                               const bool in_force = state == QLatin1String("valid") ||
                                                     state == QLatin1String("expiring") ||
                                                     state == QLatin1String("grace");
                               if (in_force && !licence_model.licenceNumber().isEmpty())
                               {
                                   recorded.number = licence_model.licenceNumber().toStdString();
                               }
                               return recorded;
                           });

    // The Pro tools of this computer: the programs that the window can start, found and checked on a thread of their
    // own. A release holds the two root keys that sign the list of keys that sign them. With no Pro tools on the
    // computer, nothing is found and nothing is said. Declared before the engine too: the windows read it until they
    // are gone.
    adl::app::CompanionModel companions(adl::app::CompanionModel::system_environment());

    // Held in an optional so it can be destroyed explicitly, before the language manager: the
    // window's bindings read that manager, and a binding still evaluated while the QML tree is
    // being torn down would see it as null. The tree goes first, the manager after it.
    std::optional<QQmlApplicationEngine> engine{std::in_place};

    // Declared after the engine (it holds a reference to it) and destroyed after it has been
    // reset at the end of main.
    adl::ui::LanguageManager language_manager(application, *engine, QStringLiteral("adl_app"));
    language_manager.applyInitialLanguage();
    // What the model holds as phrases (results, failures, log lines) follows a language switch.
    QObject::connect(&language_manager, &adl::ui::LanguageManager::currentLanguageChanged, &model,
                     &adl::app::LoaderModel::retranslate);
    engine->rootContext()->setContextProperty(QStringLiteral("languageManager"), &language_manager);
    // The licence model's words follow a language switch too.
    QObject::connect(&language_manager, &adl::ui::LanguageManager::currentLanguageChanged, &licence_model,
                     &adl::ui::LicenceModel::retranslate);
    engine->rootContext()->setContextProperty(QStringLiteral("licence"), &licence_model);
    QObject::connect(&language_manager, &adl::ui::LanguageManager::currentLanguageChanged, &companions,
                     &adl::app::CompanionModel::retranslate);
    engine->rootContext()->setContextProperty(QStringLiteral("companions"), &companions);
    adl::ui::set_about_properties(*engine->rootContext(), QStringLiteral("ARINC Data Loader"));

    QObject::connect(
        &*engine, &QQmlApplicationEngine::objectCreationFailed, &application, [] { QCoreApplication::exit(1); },
        Qt::QueuedConnection);
    engine->setInitialProperties({{QStringLiteral("app"), QVariant::fromValue(&model)}});
    {
        // The QML is compiled and instantiated inside this zone: the window's start-up cost.
        const adl::profiling::Zone zone{"app: load QML"};
        engine->loadFromModule("ArincDataLoader", "Main");
    }

    // The window's frame loop, for the trace: frame marks, the frame interval and the render
    // thread's time. Destroyed after the engine below, once no signal can arrive.
    std::optional<adl::app::FrameProfiler> frame_profiler;
    if (!engine->rootObjects().isEmpty())
    {
        if (auto* window = qobject_cast<QQuickWindow*>(engine->rootObjects().constFirst()))
        {
            frame_profiler.emplace(window);
            adl::ui::install_window_state(window);
            adl::ui::install_smoke_test(window);
        }
    }

    const int exit_code = QGuiApplication::exec();

    // Explicitly torn down here, while the language manager (destroyed below, by the ordinary
    // end-of-scope unwind) is still there for any binding evaluated during the teardown. The
    // window goes first, the profiler that listened to it after.
    engine.reset();
    frame_profiler.reset();

    return exit_code;
}
