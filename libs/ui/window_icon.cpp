// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/ui/window_icon.hpp"

#include <QGuiApplication>
#include <QIcon>
#include <QString>

namespace adl::ui
{

void set_window_icon(const QString& program)
{
    QIcon icon;
    // The sizes that tools/icons/make_icons.py writes.
    for (const int size : {16, 24, 32, 48, 64, 128, 256})
    {
        icon.addFile(QStringLiteral(":/adl/icons/%1_%2.png").arg(program).arg(size));
    }
    QGuiApplication::setWindowIcon(icon);
    QGuiApplication::setDesktopFileName(program);
}

} // namespace adl::ui
