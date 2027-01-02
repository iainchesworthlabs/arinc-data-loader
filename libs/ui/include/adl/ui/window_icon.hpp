// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

class QString;

namespace adl::ui
{

// Gives every window of the program its icon, and tells a Linux desktop which .desktop entry the windows belong to.
// `program` is the name of the target that adl_add_window_icon() (cmake/AdlUi.cmake) embedded the pictures in.
// Call after the QGuiApplication is constructed.
void set_window_icon(const QString& program);

} // namespace adl::ui
