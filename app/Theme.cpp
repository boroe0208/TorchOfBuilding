#include "Theme.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QStandardPaths>
#include <QPalette>
#include <QPointer>
#include <QSettings>

#include <algorithm>
#include <cmath>

namespace theme {

namespace {

// Dark: the app's look before themes (owner's default): VS-style greys, blue highlight, the hover cards' slate.
Tokens darkTheme() {
    Tokens t;
    t.id = "dark";
    t.name = "Dark";
    t.dark = true;
    t.window = QColor("#252526");
    t.panel = QColor("#2a2b2f");
    t.panelTop = QColor("#303238");
    t.base = QColor("#1e1e1e");
    t.paper = t.base;
    t.alternate = QColor("#2d2d30");
    t.buttonHover = QColor("#37393f");
    t.border = QColor("#45474d");
    t.borderStrong = QColor("#6a6e78");
    t.text = QColor("#dcdcdc");
    t.textStrong = QColor("#f2f2f2");
    t.muted = QColor("#8e96a4");
    t.highlight = QColor("#2a82da");
    t.highlightText = QColor("#ffffff");
    t.link = QColor("#5aa0f0");
    t.gold = QColor("#e0b452");
    t.goldText = QColor("#1b1916");
    t.error = QColor("#e05555");
    t.check = QColor("#b87a00");
    t.gain = QColor("#6cc56c");
    t.loss = QColor("#e46a6a");
    t.cardTop = QColor("#262833");
    t.cardBottom = QColor("#1b1d26");
    t.cardBorder = QColor("#46495a");
    t.cardText = QColor("#e6e9f0");
    t.cardMuted = QColor("#8d94a8");
    t.cardHeading = QColor("#f2d38a");
    t.cardRule = QColor("#3a3f50");
    return t;
}

// Blue: the deep navy and gold of the Config and Summary tabs, app-wide (called Abyss at first; its saved id "abyss"
// still opens it).
Tokens blueTheme() {
    Tokens t;
    t.id = "blue";
    t.name = "Blue";
    t.dark = true;
    t.window = QColor("#0f1727");
    t.panel = QColor("#132036");
    t.panelTop = QColor("#17273f");
    t.base = QColor("#0b1424");
    t.paper = t.base;
    t.alternate = QColor("#1a2740");
    t.buttonHover = QColor("#223352");
    t.border = QColor("#2e3e5a");
    t.borderStrong = QColor("#56627a");
    t.text = QColor("#dde3ec");
    t.textStrong = QColor("#ffffff");
    t.muted = QColor("#8995a8");
    t.highlight = QColor("#3d7bd9");
    t.highlightText = QColor("#ffffff");
    t.link = QColor("#6fa8f5");
    t.gold = QColor("#f1d27a");
    t.goldText = QColor("#1c1404");
    t.error = QColor("#ef6464");
    t.check = QColor("#b87a00");
    t.gain = QColor("#6fd07a");
    t.loss = QColor("#ef6b6b");
    t.cardTop = QColor("#18263d");
    t.cardBottom = QColor("#0d1628");
    t.cardBorder = QColor("#34476a");
    t.cardText = QColor("#e6ecf5");
    t.cardMuted = QColor("#8d9ab3");
    t.cardHeading = QColor("#f2d38a");
    t.cardRule = QColor("#2c3c58");
    return t;
}

// Game: the game's own menus (owner's screenshots, 2026-12-06: Settings, Character, Info, Talent, Skill, Trade House):
// a deep slate-blue ground, near-black boxes with thin cool-grey borders, silver buttons with dark text, gold for what is
// chosen (tabs, picked settings, primary buttons), off-white text, cyan links.
Tokens gameTheme() {
    Tokens t;
    t.id = "game";
    t.name = "Game";
    t.dark = true;
    t.window = QColor("#1d2a3a");
    t.panel = QColor("#151a21");
    t.panelTop = QColor("#1b222c");
    t.base = QColor("#11151b");
    t.paper = t.base;
    t.alternate = QColor("#1a2029");
    t.buttonHover = QColor("#eceef1");
    t.border = QColor("#3a4555");
    t.borderStrong = QColor("#8a94a2");
    t.text = QColor("#dfe3e8");
    t.textStrong = QColor("#ffffff");
    t.muted = QColor("#8c949f");
    t.highlight = QColor("#e8aa1a");
    t.highlightText = QColor("#1d1600");
    t.buttonTop = QColor("#dcdee1");
    t.buttonBottom = QColor("#a9acb1");
    t.buttonText = QColor("#17191c");
    t.chosen = QColor("#f0b41c");
    t.chosenText = QColor("#1d1600");
    t.tabSelected = QColor("#f0b41c");
    t.tabSelectedText = QColor("#1d1600");
    t.barHover = QColor(255, 255, 255, 34);
    t.link = QColor("#4fc3e8");
    t.gold = QColor("#f0b41c");
    t.goldText = QColor("#1d1600");
    // Headings, text and ticked boxes white as in game; gold stays for the selected tab and the Config tab's headings
    // (owner, 2026-12-06).
    t.heading = QColor("#ffffff");
    t.tick = QColor("#eceef1");
    t.error = QColor("#e0565b");
    t.check = QColor("#b87a00");
    t.gain = QColor("#57c17a");
    t.loss = QColor("#e0565b");
    t.cardTop = QColor("#232c38");
    t.cardBottom = QColor("#161b22");
    t.cardBorder = QColor("#3e4a5a");
    t.cardText = QColor("#e6e9ee");
    t.cardMuted = QColor("#9aa3ae");
    t.cardHeading = QColor("#f2c14e");
    t.cardRule = QColor("#333d4a");
    return t;
}

// Crimson (owner, 2026-12-06): dark and red, darker on the owner's ask; near-black red grounds, crimson for what is chosen, a lighter red for
// headings. Errors and losses are a brighter coral red, so they still stand out from the theme's own reds.
Tokens crimsonTheme() {
    Tokens t;
    t.id = "crimson";
    t.name = "Crimson";
    t.dark = true;
    t.window = QColor("#0f0809");
    t.panel = QColor("#150c0e");
    t.panelTop = QColor("#1b0f12");
    t.base = QColor("#0a0506");
    t.paper = t.base;
    t.alternate = QColor("#1b0f11");
    t.buttonHover = QColor("#2a1418");
    t.border = QColor("#3a1c21");
    t.borderStrong = QColor("#6e2f39");
    t.text = QColor("#ecdfe0");
    t.textStrong = QColor("#ffffff");
    t.muted = QColor("#a8939a");
    t.highlight = QColor("#c22a3c");
    t.highlightText = QColor("#ffffff");
    t.chosen = QColor("#76131f");
    t.chosenText = QColor("#ffffff");
    t.tabSelected = QColor("#76131f");
    t.tabSelectedText = QColor("#ffffff");
    t.barHover = QColor(255, 90, 110, 40);
    t.link = QColor("#f2858f");
    t.gold = QColor("#ec6472");
    t.goldText = QColor("#ffffff");
    t.error = QColor("#ff7a6b");
    t.check = QColor("#b87a00");
    t.gain = QColor("#6fd07a");
    t.loss = QColor("#ff7a6b");
    t.cardTop = QColor("#211013");
    t.cardBottom = QColor("#12090a");
    t.cardBorder = QColor("#4a1f26");
    t.cardText = QColor("#efe4e5");
    t.cardMuted = QColor("#b09aa0");
    t.cardHeading = QColor("#ff8f99");
    t.cardRule = QColor("#2e171b");
    return t;
}

// Pitch OLED (owner, 2026-12-06): pure black grounds for OLED screens, white text, high-contrast cyan and yellow accents.
Tokens oledTheme() {
    Tokens t;
    t.id = "oled";
    t.name = "Pitch OLED";
    t.dark = true;
    t.window = QColor("#000000");
    t.panel = QColor("#0a0a0a");
    t.panelTop = QColor("#111111");
    t.base = QColor("#000000");
    t.paper = t.base;
    t.alternate = QColor("#141414");
    t.buttonHover = QColor("#222222");
    t.border = QColor("#3c3c3c");
    t.borderStrong = QColor("#9a9a9a");
    t.text = QColor("#ffffff");
    t.textStrong = QColor("#ffffff");
    t.muted = QColor("#a6a6a6");
    t.highlight = QColor("#00b4ff");
    t.highlightText = QColor("#000000");
    t.chosen = QColor("#00b4ff");
    t.chosenText = QColor("#000000");
    t.tabSelected = QColor("#00b4ff");
    t.tabSelectedText = QColor("#000000");
    t.barHover = QColor(255, 255, 255, 34);
    t.link = QColor("#4fd1ff");
    t.gold = QColor("#ffd400");
    t.goldText = QColor("#000000");
    t.error = QColor("#ff5252");
    t.check = QColor("#ffb000");
    t.gain = QColor("#3ddc84");
    t.loss = QColor("#ff5252");
    t.cardTop = QColor("#0e0e0e");
    t.cardBottom = QColor("#000000");
    t.cardBorder = QColor("#4a4a4a");
    t.cardText = QColor("#ffffff");
    t.cardMuted = QColor("#ababab");
    t.cardHeading = QColor("#ffd400");
    t.cardRule = QColor("#2a2a2a");
    return t;
}

// Emerald (owner, 2026-12-06): deep pine greens with muted sage text and mint highlights.
Tokens emeraldTheme() {
    Tokens t;
    t.id = "emerald";
    t.name = "Emerald";
    t.dark = true;
    t.window = QColor("#0f1a16");
    t.panel = QColor("#14221c");
    t.panelTop = QColor("#192a23");
    t.base = QColor("#0b1411");
    t.paper = t.base;
    t.alternate = QColor("#1a2b24");
    t.buttonHover = QColor("#233a30");
    t.border = QColor("#2f4a3e");
    t.borderStrong = QColor("#6a8f7d");
    t.text = QColor("#dfeee6");
    t.textStrong = QColor("#ffffff");
    t.muted = QColor("#8fa89b");
    t.highlight = QColor("#3fbf8a");
    t.highlightText = QColor("#062016");
    t.chosen = QColor("#5fd4a0");
    t.chosenText = QColor("#062016");
    t.tabSelected = QColor("#3fbf8a");
    t.tabSelectedText = QColor("#062016");
    t.barHover = QColor(150, 255, 200, 30);
    t.link = QColor("#7fe0c0");
    t.gold = QColor("#9fd9b8");
    t.goldText = QColor("#062016");
    t.error = QColor("#ff7070");
    t.check = QColor("#b87a00");
    t.gain = QColor("#a6e86e");
    t.loss = QColor("#ff7070");
    t.cardTop = QColor("#1a2c25");
    t.cardBottom = QColor("#101c18");
    t.cardBorder = QColor("#34574a");
    t.cardText = QColor("#e6f2ec");
    t.cardMuted = QColor("#9ab3a6");
    t.cardHeading = QColor("#9fe0c0");
    t.cardRule = QColor("#2a4238");
    return t;
}

// Arctic (owner, 2026-12-06): cool steel-grey surfaces (darker on the owner's ask) with sharp steel-blue and cyan accents. The hover cards stay dark
// (steel), so rarity and tag colours read; checks take Light's darker amber.
Tokens arcticTheme() {
    Tokens t;
    t.id = "arctic";
    t.name = "Arctic";
    t.dark = false;
    t.window = QColor("#b9c7d3");
    t.panel = QColor("#c3d0db");
    t.panelTop = QColor("#c9d5df");
    t.base = QColor("#cdd8e2");
    t.paper = QColor("#e3eaf1");
    t.alternate = QColor("#aebdca");
    t.buttonHover = QColor("#a9c6dd");
    t.border = QColor("#8a9db0");
    t.borderStrong = QColor("#56728a");
    t.text = QColor("#0f1c28");
    t.textStrong = QColor("#000000");
    t.muted = QColor("#3e5264");
    t.highlight = QColor("#1f6aa5");
    t.highlightText = QColor("#ffffff");
    t.chosen = QColor("#1f6aa5");
    t.chosenText = QColor("#ffffff");
    t.link = QColor("#0a5f80");
    t.gold = QColor("#0b5672");
    t.goldText = QColor("#ffffff");
    t.error = QColor("#c83434");
    t.check = QColor("#8a5a00");
    t.gain = QColor("#2a7a3b");
    t.loss = QColor("#c83434");
    t.cardTop = QColor("#22303d");
    t.cardBottom = QColor("#18222c");
    t.cardBorder = QColor("#3f5566");
    t.cardText = QColor("#e8f0f6");
    t.cardMuted = QColor("#9fb2c2");
    t.cardHeading = QColor("#7fd8f0");
    t.cardRule = QColor("#34495a");
    return t;
}

// Sandstone (owner, 2026-12-06): soft beige and cream with espresso text and terracotta accents. The hover cards stay
// a warm dark, so rarity and tag colours read; checks take Light's darker amber.
Tokens sandstoneTheme() {
    Tokens t;
    t.id = "sandstone";
    t.name = "Sandstone";
    t.dark = false;
    t.window = QColor("#e8ddcc");
    t.panel = QColor("#efe7da");
    t.panelTop = QColor("#f4eee4");
    t.base = QColor("#f6f0e6");
    t.paper = t.base;
    t.alternate = QColor("#ddcfba");
    t.buttonHover = QColor("#e6cdb0");
    t.border = QColor("#bda98e");
    t.borderStrong = QColor("#8a6f52");
    t.text = QColor("#3b2418");
    t.textStrong = QColor("#24140c");
    t.muted = QColor("#6b5444");
    t.highlight = QColor("#b5562f");
    t.highlightText = QColor("#ffffff");
    t.chosen = QColor("#b5562f");
    t.chosenText = QColor("#ffffff");
    t.link = QColor("#97472a");
    t.gold = QColor("#9a4a24");
    t.goldText = QColor("#ffffff");
    t.error = QColor("#c83434");
    t.check = QColor("#8a5a00");
    t.gain = QColor("#2a7a3b");
    t.loss = QColor("#c83434");
    t.cardTop = QColor("#3a2a20");
    t.cardBottom = QColor("#261b15");
    t.cardBorder = QColor("#6a5040");
    t.cardText = QColor("#f2e8dc");
    t.cardMuted = QColor("#bfa996");
    t.cardHeading = QColor("#f0b080");
    t.cardRule = QColor("#4a382c");
    return t;
}

// The colours a theme left unset: its plain ones.
Tokens filled(Tokens t) {
    if (!t.buttonTop.isValid()) t.buttonTop = t.alternate;
    if (!t.buttonBottom.isValid()) t.buttonBottom = t.alternate;
    if (!t.buttonText.isValid()) t.buttonText = t.text;
    if (!t.chosen.isValid()) t.chosen = QColor(t.highlight.red(), t.highlight.green(), t.highlight.blue(), 60);
    if (!t.chosenText.isValid()) t.chosenText = t.buttonText;
    if (!t.tabSelected.isValid()) t.tabSelected = t.window;
    if (!t.barHover.isValid()) t.barHover = t.buttonHover;
    if (!t.heading.isValid()) t.heading = t.gold;
    if (!t.tick.isValid()) t.tick = t.gold;
    return t;
}

// Light: medium greys, no white (owner, 2026-12-06: the first Light, then a softer one, were still too white); the hover
// cards stay game-tooltip dark, so rarity and tag colours read as in game. Its grey window takes a darker amber for checks
// (owner's choice), and the Notes box a lighter grey of its own (its fixed text colours need it).
Tokens lightTheme() {
    Tokens t;
    t.id = "light";
    t.name = "Light";
    t.dark = false;
    t.window = QColor("#c3c6cc");
    t.panel = QColor("#cbced3");
    t.panelTop = QColor("#d0d3d8");
    t.base = QColor("#d3d6da");
    t.paper = QColor("#e8e9ec");
    t.alternate = QColor("#b8bbc2");
    t.buttonHover = QColor("#b4c0d2");
    t.border = QColor("#9599a2");
    t.borderStrong = QColor("#6b717b");
    t.text = QColor("#16171a");
    t.textStrong = QColor("#000000");
    t.muted = QColor("#4a515c");
    t.highlight = QColor("#2a6fc0");
    t.highlightText = QColor("#ffffff");
    t.link = QColor("#1a5aa8");
    t.gold = QColor("#6e4d00");
    t.goldText = QColor("#ffffff");
    t.error = QColor("#c83434");
    t.check = QColor("#8a5a00");
    t.gain = QColor("#2a7a3b");
    t.loss = QColor("#c83434");
    t.cardTop = QColor("#2a2d38");
    t.cardBottom = QColor("#1f2129");
    t.cardBorder = QColor("#4a4e5e");
    t.cardText = QColor("#e6e9f0");
    t.cardMuted = QColor("#98a0b4");
    t.cardHeading = QColor("#f2d38a");
    t.cardRule = QColor("#3a3f50");
    return t;
}

const Tokens* g_current = nullptr;

struct Restyler {
    QPointer<QObject> owner;
    std::function<void()> restyle;
};
std::vector<Restyler>& restylers() {
    static std::vector<Restyler> list;
    return list;
}
Shape g_shape = Shape::Soft;

QPalette paletteOf(const Tokens& t) {
    QPalette p;
    p.setColor(QPalette::Window, t.window);
    p.setColor(QPalette::WindowText, t.text);
    p.setColor(QPalette::Base, t.base);
    p.setColor(QPalette::AlternateBase, t.alternate);
    p.setColor(QPalette::ToolTipBase, t.cardBottom);
    p.setColor(QPalette::ToolTipText, t.cardText);
    p.setColor(QPalette::PlaceholderText, t.muted);
    p.setColor(QPalette::Text, t.text);
    p.setColor(QPalette::Button, t.alternate);
    p.setColor(QPalette::ButtonText, t.text);
    p.setColor(QPalette::BrightText, t.error);
    p.setColor(QPalette::Link, t.link);
    p.setColor(QPalette::LinkVisited, t.link);
    p.setColor(QPalette::Highlight, t.highlight);
    p.setColor(QPalette::HighlightedText, t.highlightText);
    p.setColor(QPalette::Mid, t.border);
    p.setColor(QPalette::Midlight, t.borderStrong);
    p.setColor(QPalette::Dark, t.dark ? t.base.darker(130) : t.border.darker(130));
    p.setColor(QPalette::Light, t.dark ? t.borderStrong : t.panelTop);
    p.setColor(QPalette::Shadow, QColor(0, 0, 0, t.dark ? 160 : 90));
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, role, t.dark ? t.muted.darker(125) : t.muted.lighter(140));
    return p;
}

double luminance(const QColor& c) {
    auto lin = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
}

// A drop-down's or spin box's arrow in colour c (a style sheet replaces Fusion's own), as a PNG in the temp folder,
// with its @2x for high-DPI screens; its path for url().
QString arrowFile(const QColor& c, bool up) {
    const QString dir = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation)).filePath("TorchOfBuilding-theme");
    QDir().mkpath(dir);
    const QString base = QString("%1/arrow_%2_%3").arg(dir, up ? "up" : "down", c.name().mid(1));
    for (const int scale : {1, 2}) {
        const QString file = base + (scale == 2 ? "@2x.png" : ".png");
        if (QFile::exists(file)) continue;
        QPixmap pixmap(10 * scale, 10 * scale);
        pixmap.fill(Qt::transparent);
        QPainter p(&pixmap);
        p.setRenderHint(QPainter::Antialiasing);
        p.scale(scale, scale);
        p.setPen(QPen(c, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPainterPath chevron;
        chevron.moveTo(2, up ? 6.5 : 3.5);
        chevron.lineTo(5, up ? 3.5 : 6.5);
        chevron.lineTo(8, up ? 6.5 : 3.5);
        p.drawPath(chevron);
        p.end();
        pixmap.save(file);
    }
    return base + ".png";
}

}  // namespace

const std::vector<Tokens>& all() {
    // Game first, the default on a fresh install (owner, 2026-12-06); the dark themes, then the light ones.
    static const std::vector<Tokens> themes{filled(gameTheme()),    filled(darkTheme()),   filled(oledTheme()),
                                            filled(blueTheme()),    filled(crimsonTheme()), filled(emeraldTheme()),
                                            filled(arcticTheme()),  filled(sandstoneTheme()), filled(lightTheme())};
    return themes;
}

const Tokens& byId(const QString& id) {
    const QString wanted = id == "abyss" ? "blue" : id;   // Blue's first name
    for (const Tokens& t : all())
        if (t.id == wanted) return t;
    return all().front();
}

const Tokens& current() { return g_current ? *g_current : all().front(); }

Shape shape() { return g_shape; }
int radius() { return g_shape == Shape::Soft ? 6 : 0; }
int radiusSmall() { return g_shape == Shape::Soft ? 4 : 0; }
int pill(int height) { return g_shape == Shape::Soft ? height / 2 : 0; }
QString shapeId(Shape s) { return s == Shape::Soft ? "soft" : "square"; }
QString shapeName(Shape s) { return s == Shape::Soft ? "Soft" : "Square"; }
Shape savedShape() { return QSettings().value("appStyle", "soft").toString() == "square" ? Shape::Square : Shape::Soft; }
void saveShape(Shape s) { QSettings().setValue("appStyle", shapeId(s)); }

QString saved() {
    QSettings settings;
    if (settings.contains("theme")) return byId(settings.value("theme").toString()).id;
    if (settings.contains("darkMode")) return settings.value("darkMode").toBool() ? "dark" : "light";   // the old Dark mode switch
    return "game";   // a fresh install (owner, 2026-12-06)
}

void save(const QString& id) { QSettings().setValue("theme", byId(id).id); }

QString css(const QColor& c) {
    if (c.alpha() == 255) return c.name();
    return QString("rgba(%1, %2, %3, %4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(c.alpha());
}

QString css(const QColor& c, int alpha) {
    QColor a = c;
    a.setAlpha(alpha);
    return css(a);
}

double contrast(const QColor& a, const QColor& b) {
    const double x = luminance(a), y = luminance(b);
    return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
}

QString colouredButton(const QColor& c, const QString& selector) {
    const Tokens& t = current();
    const QColor shown = readable(c, t.base);
    return QString("%1 { color: %2; background: %3; border: 1px solid %4; border-radius: %6px; padding: 4px 12px; }"
                   " %1:hover { border-color: %2; }"
                   " %1:checked { color: %2; background: %5; border-color: %2; font-weight: 600; }"
                   " %1:disabled { color: %7; border-color: %8; }")
        .arg(selector, shown.name(), t.base.name(), css(shown, 120), css(shown, 55))
        .arg(radiusSmall())
        .arg(t.muted.name(), t.border.name());
}

QColor readable(const QColor& c, const QColor& bg, double wanted) {
    QColor out = c;
    const bool darken = luminance(bg) > 0.4;
    for (int i = 0; i < 40 && contrast(out, bg) < wanted; ++i) {
        float h, s, l, a;
        out.getHslF(&h, &s, &l, &a);
        l = std::clamp(l + (darken ? -0.025f : 0.025f), 0.0f, 1.0f);
        out = QColor::fromHslF(h, s, l, a);
    }
    return out;
}

QString cardFrame(const QString& selector, const QColor& accent, int border) {
    const Tokens& t = current();
    const QColor edge = accent.isValid() ? accent : t.cardBorder;
    const QColor tint = accent.isValid() ? accent.darker(300) : t.cardTop;
    return QString("%1 { border: %2px solid %3; border-radius: %4px; background: qlineargradient(x1:0, y1:0, x2:0, y2:1, "
                   "stop:0 %5, stop:0.25 %6, stop:1 %7); }")
        .arg(selector)
        .arg(border)
        .arg(edge.name())
        .arg(radius())
        .arg(tint.name(), t.cardTop.name(), t.cardBottom.name());
}

QString styleSheet(const Tokens& t, Shape shape) {
    // Only the plain widgets: anything with a style sheet of its own (the boards, the cards) keeps it, as a widget's
    // own rules win over these. Tab text has no colour here, so a tab's own (the amber import mark) shows.
    QString s = R"(
QPushButton { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @btnTop, stop:1 @btnBottom); color: @btnText;
    border: 1px solid @border; border-radius: @rs; padding: 4px 12px; }
QPushButton:hover { background: @hover; border-color: @highlight; }
QPushButton:pressed { background: @pressed; }
QPushButton:checked { background: @chosen; color: @chosenText; border-color: @highlight; }
QPushButton:disabled { color: @disabled; background: @window; border-color: @border; }
QPushButton:default { border-color: @strong; }
QToolButton { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @btnTop, stop:1 @btnBottom); color: @btnText;
    border: 1px solid @border; border-radius: @rs; padding: 3px 6px; }
QToolButton:hover { background: @hover; border-color: @highlight; }
QToolButton:pressed { background: @pressed; }
QToolButton:checked { background: @chosen; color: @chosenText; border-color: @highlight; }
QToolButton:disabled { color: @disabled; }
QToolBar { background: @window; border: none; spacing: 4px; padding: 3px 4px; }
QToolBar QToolButton { background: transparent; color: @text; border: 1px solid transparent; padding: 4px 10px; }
QToolBar QToolButton:hover { background: @barHover; border-color: @highlight; }
QToolBar QToolButton::menu-indicator { image: none; width: 0px; }
QLineEdit, QAbstractSpinBox, QComboBox, QPlainTextEdit, QTextEdit {
    background: @base; color: @text; border: 1px solid @border; border-radius: @rs;
    selection-background-color: @highlight; selection-color: @highlightText; }
QLineEdit, QAbstractSpinBox, QComboBox { padding: 3px 6px; }
QLineEdit:hover, QAbstractSpinBox:hover, QComboBox:hover, QPlainTextEdit:hover, QTextEdit:hover { border-color: @strong; }
QLineEdit:focus, QAbstractSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus, QTextEdit:focus { border-color: @highlight; }
QLineEdit:disabled, QAbstractSpinBox:disabled, QComboBox:disabled { color: @disabled; background: @window; }
QLineEdit[readOnly="true"] { background: @window; }
QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 18px; border: none; }
QComboBox::down-arrow { image: url(@arrowDown); width: 10px; height: 10px; }
QAbstractSpinBox::up-arrow { image: url(@arrowUp); width: 10px; height: 10px; }
QAbstractSpinBox::down-arrow { image: url(@arrowDown); width: 10px; height: 10px; }
QComboBox QAbstractItemView { background: @base; color: @text; border: 1px solid @border; outline: 0;
    selection-background-color: @highlight; selection-color: @highlightText; }
QAbstractSpinBox::up-button, QAbstractSpinBox::down-button { subcontrol-origin: border; width: 16px; border: none;
    background: transparent; }
QAbstractSpinBox::up-button { subcontrol-position: top right; border-top-right-radius: @rs; }
QAbstractSpinBox::down-button { subcontrol-position: bottom right; border-bottom-right-radius: @rs; }
QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover { background: @hover; }
QTabWidget::pane { border: 1px solid @border; border-radius: @r; top: -1px; }
QTabBar::tab { background: @alternate; border: 1px solid @border; border-bottom: none;
    border-top-left-radius: @rs; border-top-right-radius: @rs; padding: 5px 12px; margin-right: 2px; }
QTabBar::tab:selected { background: @tabSelected; border-color: @strong; }@tabSelectedText
QTabBar::tab:hover:!selected { background: @barHover; }
QGroupBox { background: @panel; border: 1px solid @border; border-radius: @r; margin-top: 1.4em; padding: 6px 4px 4px 4px; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 8px; padding: 0 4px; color: @heading; }
QTreeView, QListView, QTableView { background: @base; alternate-background-color: @alternate; color: @text;
    border: 1px solid @border; border-radius: @r; selection-background-color: @highlight; selection-color: @highlightText; }
QTreeView, QListView, QTableView, QPlainTextEdit, QTextEdit { padding: 2px; }
QHeaderView { background: transparent; }
QHeaderView::section { background: @panel; color: @muted; border: none; border-bottom: 1px solid @border;
    border-right: 1px solid @border; padding: 4px 6px; }
QTableCornerButton::section { background: @panel; border: none; }
QScrollBar:vertical { background: transparent; width: 11px; margin: 0; border: none; }
QScrollBar:horizontal { background: transparent; height: 11px; margin: 0; border: none; }
QScrollBar::handle { background: @border; border-radius: @rs; margin: 2px; }
QScrollBar::handle:vertical { min-height: 30px; }
QScrollBar::handle:horizontal { min-width: 30px; }
QScrollBar::handle:hover { background: @strong; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: none; background: none; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }
QMenu { background: @base; color: @text; border: 1px solid @border; padding: 4px; }
QMenu::item { padding: 4px 22px 4px 22px; border-radius: @rs; }
QMenu::item:selected { background: @highlight; color: @highlightText; }
QMenu::item:disabled { color: @disabled; }
QMenu::separator { height: 1px; background: @border; margin: 4px 6px; }
QStatusBar { background: @window; color: @muted; }
QSplitter::handle { background: @window; }
)";
    const QColor disabled = t.dark ? t.muted.darker(125) : t.muted.lighter(140);
    const std::pair<const char*, QString> tokens[] = {
        {"@arrowDown", arrowFile(t.muted, false)},
        {"@arrowUp", arrowFile(t.muted, true)},
        {"@alternate", t.alternate.name()},
        {"@highlightText", t.highlightText.name()},
        {"@highlight", t.highlight.name()},
        {"@hover", t.buttonHover.name()},
        {"@pressed", t.buttonTop != t.buttonBottom ? t.buttonBottom.name() : css(t.highlight, 90)},
        {"@btnTop", t.buttonTop.name()},
        {"@btnBottom", t.buttonBottom.name()},
        {"@btnText", t.buttonText.name()},
        {"@chosenText", t.chosenText.name()},
        {"@chosen", css(t.chosen)},
        {"@tabSelectedText", t.tabSelectedText.isValid() ? QString(" QTabBar::tab:selected { color: %1; }").arg(t.tabSelectedText.name()) : QString()},
        {"@tabSelected", css(t.tabSelected)},
        {"@barHover", css(t.barHover)},
        {"@disabled", disabled.name()},
        {"@window", t.window.name()},
        {"@border", t.border.name()},
        {"@strong", t.borderStrong.name()},
        {"@base", t.base.name()},
        {"@panel", t.panel.name()},
        {"@text", t.text.name()},
        {"@muted", t.muted.name()},
        {"@heading", t.heading.name()},
        {"@gold", t.gold.name()},
        {"@rs", QString("%1px").arg(shape == Shape::Soft ? 4 : 0)},
        {"@r", QString("%1px").arg(shape == Shape::Soft ? 6 : 0)},
    };
    for (const auto& [name, value] : tokens) s.replace(name, value);
    return s;
}

void apply(const QString& id, Shape shape) {
    g_current = &byId(id);
    g_shape = shape;
    QApplication::setPalette(paletteOf(*g_current));
    qApp->setStyleSheet(styleSheet(*g_current, shape));
    auto& list = restylers();
    list.erase(std::remove_if(list.begin(), list.end(), [](const Restyler& r) { return !r.owner; }), list.end());
    for (std::size_t i = 0; i < list.size(); ++i)   // by index, a copy: a restyle may add more
        if (list[i].owner) {
            const std::function<void()> restyle = list[i].restyle;
            restyle();
        }
}

void onChange(QObject* owner, std::function<void()> restyle) {
    restyle();
    auto& list = restylers();
    if (list.size() >= 256)   // hover cards come and go: drop the gone before the list grows
        list.erase(std::remove_if(list.begin(), list.end(), [](const Restyler& r) { return !r.owner; }), list.end());
    list.push_back({owner, std::move(restyle)});
}

}  // namespace theme
