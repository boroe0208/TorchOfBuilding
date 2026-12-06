#pragma once

#include <QColor>
#include <QString>

#include "Theme.h"

// "Check this again" (owner, 2026-12-04): what the player should look at again (an import's checks, a reminder) is
// amber; red stays for errors (a rule broken, something that cannot be done or was not done). The theme's amber
// (Theme.h `check`): #b87a00 on Dark, Blue and Game, a darker #8a5a00 on Light's grey window (owner, 2026-12-06); each reads
// on its theme's window at least as well as the red does (contrast 3 or more; the window check measures it).
namespace checkcolour {

inline constexpr const char* kName = "#b87a00";   // the dark themes' amber

inline QColor colour() { return theme::current().check; }
inline QString name() { return colour().name(); }
// A label's style sheet.
inline QString css() { return "color: " + name(); }
// Rich text in the colour.
inline QString span(const QString& html) { return QString("<span style='color:%1'>%2</span>").arg(name(), html); }

// The import checks' banner on a tab: a dark amber box of its own, with light text, so it reads in either theme.
inline constexpr const char* kBannerBackground = "#3d2e08";
inline constexpr const char* kBannerText = "#ffe7b0";

} // namespace checkcolour
