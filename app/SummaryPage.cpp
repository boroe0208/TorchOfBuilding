#include "SummaryPage.h"

#include "ConfigPage.h"
#include "DpsAsk.h"
#include "Editors.h"
#include "FollowerEditor.h"
#include "GameImages.h"
#include "GearView.h"
#include "HeroEditor.h"
#include "PactEditor.h"
#include "SkillBoard.h"
#include "SkillCard.h"
#include "SlateEditor.h"
#include "TalentEditor.h"

#include <QFrame>
#include <QGridLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QVBoxLayout>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <map>

namespace {

QString qs(const std::string& s) { return QString::fromStdString(s); }

QRect globalRect(const QWidget* w) { return {w->mapToGlobal(QPoint(0, 0)), w->size()}; }

// A picture (a box with the caption's initials when there is none), its caption beside it, and a small badge on its
// corner (a talent's points). Hovering it shows its source tab's card; a click does nothing.
class HoverChip : public QWidget {
public:
    HoverChip(const QPixmap& picture, int size, const QString& text, const QString& badge) {
        setObjectName("summaryHover");
        setAttribute(Qt::WA_Hover);
        auto* row = new QHBoxLayout(this);
        row->setContentsMargins(2, 2, 2, 2);
        row->setSpacing(6);
        auto* icon = new QLabel;
        icon->setFixedSize(size, size);
        icon->setAlignment(Qt::AlignCenter);
        if (!picture.isNull()) {
            const qreal dpr = devicePixelRatioF();
            QPixmap scaled = picture.scaled(QSize(size, size) * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            scaled.setDevicePixelRatio(dpr);
            icon->setPixmap(scaled);
        } else {
            QString initials;
            for (const QString& word : text.split(' ', Qt::SkipEmptyParts))
                if (initials.size() < 2 && word[0].isLetter()) initials += word[0].toUpper();
            icon->setText(initials);
            icon->setStyleSheet("background: #2c3a4a; color: #d8dde4; border-radius: 4px; font-weight: bold;");
        }
        if (!badge.isEmpty()) {
            auto* mark = new QLabel(badge, icon);
            mark->setStyleSheet(QString("background: rgba(20, 20, 24, 210); color: #f0e0a0; border-radius: 3px; padding: 0 2px; font-size: %1px;").arg(std::max(9, size / 3)));
            mark->adjustSize();
            mark->move(size - mark->width(), size - mark->height());
        }
        row->addWidget(icon);
        if (!text.isEmpty()) {
            auto* label = new QLabel(text);
            label->setTextFormat(Qt::RichText);
            label->setTextInteractionFlags(Qt::NoTextInteraction);
            label->setWordWrap(text.size() > 16);   // "Lv. 40" stays on one line
            if (label->wordWrap()) label->setMinimumWidth(60);
            row->addWidget(label, 1);
        }
    }
    std::function<void(QWidget*)> show;
    std::function<void()> hide;

protected:
    void enterEvent(QEnterEvent*) override {
        if (show) show(this);
    }
    void leaveEvent(QEvent*) override {
        if (hide) hide();
    }
    void hideEvent(QHideEvent*) override {
        if (hide && underMouse()) hide();
    }
};

QLabel* note(const QString& text) {
    auto* l = new QLabel(text);
    l->setStyleSheet("color: #8a93a0;");
    l->setWordWrap(true);
    return l;
}

QLabel* subhead(const QString& text) {
    auto* l = new QLabel(text);
    l->setStyleSheet("color: #8a93a0; font-weight: bold;");
    return l;
}

// Widgets in `columns` columns, left to right, top to bottom.
QGridLayout* gridOf(QVBoxLayout* box, int spacing = 2) {
    auto* grid = new QGridLayout;
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(spacing);
    box->addLayout(grid);
    return grid;
}

// A captioned picture fills its cell (its caption wraps only when the cell is narrow); a bare one keeps its size.
void place(QGridLayout* grid, QWidget* w, int index, int columns, bool fill = true) {
    if (fill) grid->addWidget(w, index / columns, index % columns);
    else grid->addWidget(w, index / columns, index % columns, Qt::AlignLeft | Qt::AlignVCenter);
    grid->setColumnStretch(columns, fill ? 0 : 1);
    if (fill) grid->setColumnStretch(index % columns, 1);
}

QString number(double v) { return QString::number(v, 'g', 6); }

// How many columns the page's width takes (owner, 2026-12-06: two left wide gaps; Config in a fourth on a 1920 x 1080
// screen): four from 1300 px, three from 1150, two from 760.
int columnsFor(int width) { return width >= 1300 ? 4 : width >= 1150 ? 3 : width >= 760 ? 2 : 1; }

// A picture in a circle of `fill`, ringed in `ring` (skills, supports, memories, a Pactspirit's chain).
QPixmap roundIcon(const QPixmap& picture, int size, const QColor& fill, const QColor& ring, qreal dpr, double inset = 0.1) {
    QPixmap out(QSize(size, size) * dpr);
    out.setDevicePixelRatio(dpr);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const QRectF r(1, 1, size - 2, size - 2);
    p.setPen(QPen(ring, 1.5));
    p.setBrush(fill);
    p.drawEllipse(r);
    if (!picture.isNull()) {
        QPainterPath clip;
        clip.addEllipse(r.adjusted(1, 1, -1, -1));
        p.setClipPath(clip);
        const QRectF in = r.adjusted(size * inset, size * inset, -size * inset, -size * inset);
        const QSizeF fit = QSizeF(picture.size()).scaled(in.size(), Qt::KeepAspectRatio);
        p.drawPixmap(QRectF(in.center() - QPointF(fit.width() / 2, fit.height() / 2), fit), picture, QRectF(picture.rect()));
    }
    return out;
}

// An empty slot: a dark circle with a +.
QPixmap emptySlot(int size, qreal dpr) {
    QPixmap out(QSize(size, size) * dpr);
    out.setDevicePixelRatio(dpr);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r(1.5, 1.5, size - 3, size - 3);
    p.setPen(QPen(QColor(150, 160, 180, 170), 1.5));
    p.setBrush(QColor(20, 26, 40, 200));
    p.drawEllipse(r);
    p.setPen(QPen(QColor(200, 206, 218, 210), std::max(1.5, size / 14.0), Qt::SolidLine, Qt::RoundCap));
    const double arm = size * 0.2;
    p.drawLine(r.center() - QPointF(arm, 0), r.center() + QPointF(arm, 0));
    p.drawLine(r.center() - QPointF(0, arm), r.center() + QPointF(0, arm));
    return out;
}

// Pictures in a row joined by a line through their centres (a skill and its supports, a Pactspirit's chain).
class LinkedRow : public QWidget {
public:
    LinkedRow() {
        auto* row = new QHBoxLayout(this);
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(6);
    }
    void add(QWidget* w) { static_cast<QHBoxLayout*>(layout())->addWidget(w, 0, Qt::AlignVCenter); }
    void finish() { static_cast<QHBoxLayout*>(layout())->addStretch(1); }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor(150, 160, 180, 150), 2));
        QWidget* last = nullptr;
        for (QWidget* w : findChildren<QWidget*>(Qt::FindDirectChildrenOnly)) {
            if (last) p.drawLine(QPointF(last->geometry().center()), QPointF(w->geometry().center()));
            last = w;
        }
    }
};

// The slate board, still and small; hovering a slate shows its card (`show` with the slate, its cell and the cell's
// place on the screen; `hide` when the pointer leaves it).
class SlateBoardView : public QLabel {
public:
    SlateBoardView(const QPixmap& board, int px, std::function<int(int, int)> slateAt) : px_(px), slateAt_(std::move(slateAt)) {
        setObjectName("summaryHover");
        setPixmap(board);
        setFixedSize(6 * px, 6 * px);
        setMouseTracking(true);
    }
    std::function<void(int, std::pair<int, int>, QRect)> show;
    std::function<void()> hide;

protected:
    void mouseMoveEvent(QMouseEvent* e) override { hover(e->position().toPoint()); }
    void enterEvent(QEnterEvent* e) override { hover(e->position().toPoint()); }
    void leaveEvent(QEvent*) override { off(); }
    void hideEvent(QHideEvent*) override { off(); }

private:
    void hover(QPoint at) {
        const int col = at.x() / px_, row = at.y() / px_;
        const int index = slateAt_(col, row);
        if (index < 0) return off();
        if (index == shown_ && std::pair{col, row} == cell_) return;
        shown_ = index;
        cell_ = {col, row};
        if (show) show(index, cell_, QRect(mapToGlobal(QPoint(col * px_, row * px_)), QSize(px_, px_)));
    }
    void off() {
        if (shown_ >= 0 && hide) hide();
        shown_ = -1;
    }
    int px_;
    std::function<int(int, int)> slateAt_;
    int shown_ = -1;
    std::pair<int, int> cell_{-1, -1};
};

QLabel* small(const QString& text) {
    auto* l = new QLabel(text);
    l->setStyleSheet("color: #8a93a0;");
    return l;
}

} // namespace

SummaryPage::SummaryPage(const Sources& sources, QWidget* parent) : QWidget(parent), src_(sources) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    scroll_ = new QScrollArea;
    scroll_->setObjectName("summaryScroll");
    scroll_->setWidgetResizable(true);
    scroll_->setFrameShape(QFrame::NoFrame);
    layout->addWidget(scroll_);
    itemCard_ = new ItemCardPopup(this);
    itemCard_->setObjectName("summaryItemCard");
    // The mouse goes through it: under the pointer it would take the hover away.
    itemCard_->setWindowFlag(Qt::WindowTransparentForInput);
    itemCard_->setWindowFlag(Qt::WindowDoesNotAcceptFocus);
    itemCard_->hide();
    dpsAsker_ = new DpsAsker(this);
    resizeTimer_ = new QTimer(this);
    resizeTimer_->setSingleShot(true);
    resizeTimer_->setInterval(120);
    connect(resizeTimer_, &QTimer::timeout, this, [this] {
        if (isVisible()) rebuild();
    });
    dpsAsker_->done = [this] {
        if (itemHover_ && itemHover_->underMouse() && itemCard_->isVisible() && itemShow_) itemShow_();
    };
}

SummaryPage::~SummaryPage() { waitForDps(); }

void SummaryPage::setBuild(const nlohmann::json* build) {
    build_ = build;
    stale_ = true;
    if (isVisible()) rebuild();
}

void SummaryPage::setDpsFunction(std::function<double(const nlohmann::json&)> dps) { dpsAsker_->setDps(std::move(dps)); }

void SummaryPage::waitForDps() { dpsAsker_->wait(); }

void SummaryPage::refreshNow() { rebuild(); }

void SummaryPage::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    if (stale_) rebuild();
}

void SummaryPage::hideEvent(QHideEvent* e) {
    hideCards();
    QWidget::hideEvent(e);
}

// A new size: new columns and scale once the resizing pauses.
void SummaryPage::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    stale_ = true;
    if (isVisible()) resizeTimer_->start();
}

void SummaryPage::hideCards() {
    itemHover_ = nullptr;
    itemShow_ = nullptr;
    itemCard_->hide();
    SkillCard::hideNow();
    if (src_.hero) src_.hero->hideHoverCard();
    if (src_.talents) src_.talents->hideSummaryCard();
    if (src_.pacts) src_.pacts->hideSummaryCard();
    if (src_.follower) src_.follower->hideSkillCard();
}

QWidget* SummaryPage::buildContent() {
    auto* content = new QWidget;
    content->setObjectName("summaryContent");
    QFont f = QWidget::font();
    f.setPointSizeF(f.pointSizeF() * scale_);
    content->setFont(f);
    // Three columns: Hero, Skills, Follower and Config; Talents and Pactspirits; Gear and Slates; four: Config in its
    // own column after them. Two: the Gear's column takes the second's too. One: all of them in that order. Each column
    // is as wide as its widest section; the space left goes to the right.
    auto* columns = new QHBoxLayout(content);
    columns->setContentsMargins(px(8), px(8), px(8), px(8));
    columns->setSpacing(px(10));
    gearTiles_.clear();
    std::vector<QVBoxLayout*> cols;
    for (int c = 0; c < columns_; ++c) {
        cols.push_back(new QVBoxLayout);
        columns->addLayout(cols.back());
    }
    if (columns_ <= 2) columns->setStretch(columns_ - 1, 1);   // narrow: the last column fills
    else columns->addStretch(1);
    const bool wide = columns_ >= 3;
    QVBoxLayout* first = cols[0];
    QVBoxLayout* third = cols[wide ? 2 : columns_ - 1];
    QVBoxLayout* second = wide ? cols[1] : third;
    if (build_) {
        addHero(first);
        addSkills(first);
        addFollower(first);
        if (columns_ != 4) addConfig(first);
        addGear(third);
        if (wide) addSlates(third);
        addTalents(second);
        addPacts(second);
        if (!wide) addSlates(third);
        if (columns_ == 4) addConfig(cols[3]);
        if (wide) {
            std::vector<QVBoxLayout*> others;
            for (QVBoxLayout* c : cols)
                if (c != third) others.push_back(c);
            growGear(third, others);
        }
    }
    for (QVBoxLayout* c : cols) c->addStretch(1);
    return content;
}

// The page at its natural size first; when it leaves room both ways, again scaled up to fill the page (owner,
// 2026-12-06: a 4K screen left most of it empty), at most twice the size.
void SummaryPage::rebuild() {
    stale_ = false;
    hideCards();
    const int at = scroll_->verticalScrollBar()->value();
    columns_ = columnsFor(width());
    scale_ = 1.0;
    QWidget* content = buildContent();
    const QSize natural = content->sizeHint();
    const QSize room = scroll_->maximumViewportSize();
    if (natural.width() > 0 && natural.height() > 0) {
        // A little short of the room: text does not grow exactly with its font size.
        const double fit = std::min(2.0, 0.97 * std::min(double(room.width()) / natural.width(), double(room.height()) / natural.height()));
        if (fit > 1.05) {
            delete content;
            scale_ = fit;
            content = buildContent();
            // Wrapped text does not grow in step with the scale: when the scaled page overflows, scale back by its excess.
            const QSize scaled = content->sizeHint();
            const double over = std::max(double(scaled.width()) / room.width(), double(scaled.height()) / room.height());
            if (over > 1.0) {
                delete content;
                scale_ = std::max(1.0, fit / over * 0.98);
                content = buildContent();
            }
        }
    }
    scroll_->setWidget(content);   // deletes the previous content
    scroll_->verticalScrollBar()->setValue(at);
}

QVBoxLayout* SummaryPage::section(QVBoxLayout* column, const QString& title, const QString& tab, const QString& linkColour) {
    auto* box = new QFrame;
    box->setObjectName("summarySection");
    // The game's deep blue with a rounded gold edge, as the Config tab's boxes (owner, 2026-12-06: tried on every section).
    box->setStyleSheet(QString("QFrame#summarySection, QFrame#summaryConfig { background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
                               " stop:0 #16263f, stop:1 #0b1424); border: 1px solid rgba(214, 162, 30, 170); border-radius: %1px; }"
                               " QLabel { color: #dfe4ec; background: transparent; }")
                           .arg(px(8)));
    auto* v = new QVBoxLayout(box);
    v->setContentsMargins(8, 6, 8, 8);
    v->setSpacing(4);
    const QString colour = " color: " + (linkColour.isEmpty() ? QString("#f1d27a") : linkColour) + ";";
    auto* head = new QLabel(QString("<a href=\"%1\" style=\"text-decoration: none;%3\">%2 &rsaquo;</a>").arg(tab, title.toHtmlEscaped(), colour));
    head->setObjectName("summaryJump");
    head->setProperty("tab", tab);
    head->setTextInteractionFlags(Qt::LinksAccessibleByMouse);
    head->setToolTip("Open the " + tab + " tab");
    QFont f = head->font();
    f.setBold(true);
    f.setPointSizeF(QWidget::font().pointSizeF() * 1.15 * scale_);
    head->setFont(f);
    connect(head, &QLabel::linkActivated, this, [this](const QString& link) { emit jump(link); });
    v->addWidget(head);
    column->addWidget(box);
    return v;
}

QWidget* SummaryPage::placeholder(int size, const QString& text) {
    return chip(emptySlot(px(size), devicePixelRatioF()), size, text.isEmpty() ? QString() : "<span style=\"color:#8a93a0;\">" + text.toHtmlEscaped() + "</span>",
                nullptr, nullptr);
}

QWidget* SummaryPage::chip(const QPixmap& picture, int size, const QString& text, std::function<void(QWidget*)> show,
                           std::function<void()> hide, const QString& badge) {
    auto* c = new HoverChip(picture, px(size), text, badge);
    if (!show) c->setObjectName("summaryPicture");   // a heading's picture: no card
    c->show = std::move(show);
    c->hide = std::move(hide);
    return c;
}

// The hero and trait tree (with the shorthand players use); each picked trait with its level, and beside it the memory
// that levels it, on its rarity's colour.
void SummaryPage::addHero(QVBoxLayout* column) {
    QVBoxLayout* v = section(column, "Hero", "Hero");
    const nlohmann::json traits = build_->value("traits", nlohmann::json::object());
    const std::string tree = traits.is_object() ? traits.value("tree", "") : "";
    const QStringList hero = qs(build_->value("hero", "")).split('|');
    if (tree.empty()) {   // empty slots where the hero, its traits and memories go (owner, 2026-12-06)
        v->addWidget(placeholder(48, "No hero chosen"));
        QGridLayout* grid = gridOf(v, 2);
        grid->setHorizontalSpacing(8);
        for (int r = 0; r < 4; ++r) {
            grid->addWidget(placeholder(32, {}), r, 0);
            grid->addWidget(small(QString::fromUtf8("→")), r, 1);
            grid->addWidget(placeholder(32, {}), r, 2);
        }
        grid->setColumnStretch(3, 1);
        return;
    }
    QString text = "<b>" + (src_.hero ? src_.hero->treeTitle(tree) : qs(tree)).toHtmlEscaped() + "</b>";
    text += "<br>" + hero.last().toHtmlEscaped();
    if (hero.size() > 1 && !hero.first().isEmpty()) text += " &middot; " + hero.first().toHtmlEscaped();
    text += QString(" &middot; Level %1").arg(build_->value("character_level", 0));
    v->addWidget(chip(heroImage(tree), 48, text, nullptr, nullptr));
    HeroEditor* editor = src_.hero;
    auto hide = [editor] { editor->hideHoverCard(); };
    std::map<int, HeroEditor::WornMemory> memories;
    for (const HeroEditor::WornMemory& m : editor->wornMemories()) memories[m.slot] = m;
    const qreal dpr = devicePixelRatioF();
    QGridLayout* grid = gridOf(v, 2);
    grid->setHorizontalSpacing(8);
    int r = 0;
    for (const auto& n : traits.value("nodes", nlohmann::json::array())) {
        const QString name = qs(n.value("name", ""));
        if (name.isEmpty()) continue;
        grid->addWidget(chip(heroTraitImage(tree, name.toStdString()), 32, QString("Lv. %1").arg(n.value("level", 1)),
                             [editor, name](QWidget* w) { editor->showTraitCardAt(name, globalRect(w)); }, hide),
                        r, 0);
        const auto m = memories.find(editor->memorySlotFor(name));
        if (m != memories.end()) {
            grid->addWidget(small(QString::fromUtf8("→")), r, 1);
            const int slot = m->second.slot;
            grid->addWidget(chip(roundIcon(m->second.picture, px(32), m->second.colour, m->second.colour.lighter(150), dpr, 0.16), 32,
                                 m->second.level > 0 ? QString("Lv. %1").arg(m->second.level) : QString(),
                                 [editor, slot](QWidget* w) { editor->showMemoryCardAt(slot, globalRect(w)); }, hide),
                            r, 2);
        }
        ++r;
    }
    grid->setColumnStretch(3, 1);
}

// Each Active and Passive skill: its name, then its picture and its supports', joined in a chain.
void SummaryPage::addSkills(QVBoxLayout* column) {
    QVBoxLayout* v = section(column, "Skills", "Skills");
    const nlohmann::json skills = build_->value("skills", nlohmann::json::object());
    SkillsEditor* editor = src_.skills;
    const nlohmann::json& skillData = *src_.skillData;
    auto cardOf = [&skillData](const std::string& name) { return skillData.contains(name) ? &skillData[name] : nullptr; };
    auto hide = [] { SkillCard::hideCard(); };
    const qreal dpr = devicePixelRatioF();
    const QColor fill(28, 34, 48), ring(120, 132, 156);
    bool any = false;
    for (const std::string kind : {"active", "passive"}) {
        const nlohmann::json list = skills.is_object() ? skills.value(kind, nlohmann::json::array()) : nlohmann::json::array();
        QGridLayout* grid = nullptr;
        for (int i = 0; i < static_cast<int>(list.size()); ++i) {
            if (!list[i].is_object() || list[i].value("name", "").empty()) continue;
            if (!grid) {
                v->addWidget(subhead(kind == "active" ? "Active" : "Passive"));
                grid = gridOf(v, 3);
                grid->setHorizontalSpacing(10);
                grid->setColumnStretch(2, 1);
            }
            any = true;
            const std::string name = list[i].value("name", "");
            auto* label = new QLabel(kind == "active" && i == 0 ? "<b>" + qs(name).toHtmlEscaped() + "</b>" : qs(name).toHtmlEscaped());
            const int r = grid->rowCount();
            grid->addWidget(label, r, 0);
            auto* chain = new LinkedRow;
            chain->add(chip(roundIcon(skillIcon(cardOf(name), qs(name)), px(34), fill, QColor(214, 162, 30), dpr), 34, {},
                            [editor, kind, i](QWidget* w) { editor->showSummaryCard(kind, i, -1, globalRect(w), w->screen()); }, hide));
            const nlohmann::json sups = list[i].value("supports", nlohmann::json::array());
            for (int s = 0; s < static_cast<int>(sups.size()); ++s) {
                if (!sups[s].is_object() || sups[s].value("name", "").empty()) continue;
                const std::string sup = sups[s].value("name", "");
                chain->add(chip(roundIcon(skillIcon(cardOf(sup), qs(sup)), px(26), fill, ring, dpr), 26, {},
                                [editor, kind, i, s](QWidget* w) { editor->showSummaryCard(kind, i, s, globalRect(w), w->screen()); }, hide));
            }
            chain->finish();
            grid->addWidget(chain, r, 1);
        }
    }
    if (any) return;
    // No skills: the five Active and four Passive slots, empty.
    for (const auto& [kind, count] : {std::pair{"Active", 5}, std::pair{"Passive", 4}}) {
        v->addWidget(subhead(kind));
        QGridLayout* grid = gridOf(v, 3);
        grid->setHorizontalSpacing(10);
        grid->setColumnStretch(2, 1);
        for (int r = 0; r < count; ++r) {
            grid->addWidget(small("Empty slot"), r, 0);
            grid->addWidget(placeholder(34, {}), r, 1);
        }
    }
}

// The follower with its innate skill beside it, and the two equipped skills under them.
void SummaryPage::addFollower(QVBoxLayout* column) {
    QVBoxLayout* v = section(column, "Follower", "Follower");
    FollowerEditor* editor = src_.follower;
    const QString name = editor->followerName();
    const QStringList skills = editor->slotSkills();
    const bool none = skills.isEmpty() && (name.isEmpty() || name == "No follower");
    // Each skill's picture with its label over its name (owner, 2026-12-06: labels beside the names wrapped them over
    // four lines and the page no longer fit); the innate one's name on one line, beside the follower.
    const char* labels[] = {"Innate Follower skill", "Follower Skill 1", "Follower Skill 2"};
    auto skill = [this, editor, &skills, &labels](int k) {
        const QString label = QString("<span style=\"color:#8a93a0;\">%1</span><br>").arg(labels[k]);
        QWidget* c = k >= skills.size() || skills[k].isEmpty()
                         ? chip(emptySlot(px(28), devicePixelRatioF()), 28, label + "<span style=\"color:#8a93a0;\">Empty</span>", nullptr, nullptr)
                         : chip(followerSkillImage(skills[k].toStdString()), 28, label + skills[k].toHtmlEscaped(),
                                [editor, k](QWidget* w) { editor->showSkillCardAt(k, globalRect(w)); }, [editor] { editor->hideSkillCard(); });
        if (k == 0)
            for (QLabel* l : c->findChildren<QLabel*>()) l->setWordWrap(false);
        return c;
    };
    // The follower with its innate skill beside it, and the two equipped skills side by side under them (owner,
    // 2026-12-06); empty slots when there is none.
    auto* top = new QHBoxLayout;
    top->setSpacing(12);
    top->addWidget(none ? placeholder(40, "No follower") : chip(editor->followerPortrait(), 40, "<b>" + name.toHtmlEscaped() + "</b>", nullptr, nullptr));
    top->addWidget(skill(0));
    top->addStretch(1);
    v->addLayout(top);
    auto* equipped = new QHBoxLayout;
    equipped->setSpacing(12);
    // Each takes half the section's width, so their names wrap only where the width runs out (owner, 2026-12-06).
    for (int k = 1; k <= 2; ++k) {
        QWidget* c = skill(k);
        c->setSizePolicy(QSizePolicy::Expanding, c->sizePolicy().verticalPolicy());
        equipped->addWidget(c, 1, Qt::AlignTop);
    }
    v->addLayout(equipped);
}

// The Config settings the build sets (a switch turned on or off, a value typed, the enemy's), as the Config tab words
// them, in its blue and gold.
void SummaryPage::addConfig(QVBoxLayout* column) {
    QVBoxLayout* v = section(column, "Config", "Config", "#f1d27a");
    QWidget* box = v->parentWidget();
    box->setObjectName("summaryConfig");
    box->setStyleSheet(box->styleSheet() + " QLabel#configName { color: #c9d0da; } QLabel#configSet { color: #f1d27a; font-weight: 600; }");
    box->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    column->setAlignment(box, Qt::AlignLeft);
    const nlohmann::json cfg = build_->value("config", nlohmann::json::object());
    std::vector<std::pair<QString, QString>> rows;
    if (cfg.is_object()) {
        for (const auto& [key, on] : {std::pair{"flags", "On"}, std::pair{"flags_off", "Off"}})
            for (const auto& f : cfg.value(key, nlohmann::json::array()))
                if (f.is_string() && !configNameIsInternal(f.get<std::string>(), true))
                    rows.emplace_back(describeConfig(f.get<std::string>(), true).label, on);
        const nlohmann::json vars = cfg.value("vars", nlohmann::json::object()), enemy = cfg.value("enemy", nlohmann::json::object());
        for (const auto& [name, value] : vars.items()) {
            if (!value.is_number() || configNameIsInternal(name, false)) continue;
            const ConfigEntry e = describeConfig(name, false);
            rows.emplace_back(e.label, number(value.get<double>()) + (e.kind == ConfigKind::Percent ? "%" : ""));
        }
        for (const auto& [key, value] : enemy.items()) {
            const QString label = enemySettingLabel(key);
            if (value.is_number()) rows.emplace_back(label.isEmpty() ? qs(key) : label, number(value.get<double>()));
        }
    }
    if (rows.empty()) {
        v->addWidget(note("Every setting at its default"));
        return;
    }
    auto* grid = gridOf(v, 3);
    grid->setHorizontalSpacing(10);
    for (int r = 0; r < static_cast<int>(rows.size()); ++r) {
        auto* label = new QLabel(rows[r].first);
        label->setObjectName("configName");
        grid->addWidget(label, r, 0);
        auto* value = new QLabel(rows[r].second);
        value->setObjectName("configSet");
        grid->addWidget(value, r, 1, Qt::AlignLeft | Qt::AlignTop);
    }
}

void SummaryPage::showItemCard(QWidget* hovered, const QString& key, std::function<ItemCard()> make, std::function<DpsAsk()> ask,
                               QRect anchor) {
    itemHover_ = hovered;
    itemShow_ = [this, hovered, key, anchor, make = std::move(make), ask = std::move(ask)] {
        ItemCard card = make();
        if (dpsAsker_->dps() && build_) {
            const std::optional<DpsLines> lines = dpsAsker_->ask(*build_, key, ask);
            if (!lines) card.notes << "<i>Working out the DPS...</i>";
            else if (!lines->empty()) card.notes << dpsLinesHtml(*lines);
        }
        if (src_.gear) itemCard_->setDetails(src_.gear->detailsView());
        itemCard_->showCard(card, anchor.isNull() ? globalRect(hovered) : anchor);
    };
    itemShow_();
}

// The worn items as small tiles laid out as the Gear tab's slots (two columns), each with its card and what taking
// it off would change.
void SummaryPage::addGear(QVBoxLayout* column) {
    QVBoxLayout* v = section(column, "Gear", "Gear");
    GearEditor* gear = src_.gear;
    // Centred in the section (owner, 2026-12-06: the slate board below is wider and left a gap on the right).
    auto* row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    auto* grid = new QGridLayout;
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(4);
    row->addStretch(1);
    row->addLayout(grid);
    row->addStretch(1);
    v->addLayout(row);
    int i = 0;
    for (const QString& slot : GearEditor::wornSlots()) {
        auto* tile = new ItemTile;
        gearTiles_.push_back(tile);
        tile->setObjectName("summaryGear");
        tile->setFixedSize(px(66), px(90));
        tile->setDraggable(false);
        tile->setAcceptsDrops(false);
        gear->fillWornTile(tile, slot);
        const long long id = gear->wornId(slot);
        tile->setToolTip(id ? QString() : slot);
        if (id)
            connect(tile, &ItemTile::hovered, this, [this, tile, gear, slot, id] {
                showItemCard(tile, "gear:" + slot, [gear, id] { return gear->cardFor(id); }, [gear, slot] { return gear->takeOffAsk(slot); });
            });
        connect(tile, &ItemTile::left, this, [this] {
            itemHover_ = nullptr;
            itemCard_->hide();
        });
        grid->addWidget(tile, i / 2, i % 2);
        ++i;
    }
}

// With Gear and Slates in a column of their own, the gear tiles grow until that column is as tall as the tallest other
// one (owner, 2026-12-06: it ended well short of them), up to 1.6 times their size and no wider than the column was.
void SummaryPage::growGear(QVBoxLayout* gearColumn, const std::vector<QVBoxLayout*>& others) {
    if (gearTiles_.empty()) return;
    int target = 0;
    for (QVBoxLayout* c : others) target = std::max(target, c->sizeHint().height());
    const int rows = (static_cast<int>(gearTiles_.size()) + 1) / 2;
    const int extra = target - gearColumn->sizeHint().height();
    if (extra <= rows) return;
    // No wider than the column already is (the slate board sets it): the section's margins and the tiles' gap aside.
    const int widest = (gearColumn->sizeHint().width() - 16 - 4) / 2;
    const int h = std::min({px(90) + extra / rows, px(90 * 1.6), widest * 90 / 66});
    if (h <= px(90)) return;
    const int w = h * 66 / 90;
    for (ItemTile* t : gearTiles_) t->setFixedSize(w, h);
}

void SummaryPage::addTalents(QVBoxLayout* column) {
    QVBoxLayout* v = section(column, "Talents", "Talents");
    const nlohmann::json pages = build_->value("talents", nlohmann::json::array());
    bool any = false;
    for (int page = 0; pages.is_array() && page < static_cast<int>(pages.size()) && page < 4; ++page)
        if (pages[page].is_object() && !pages[page].value("board", "").empty()) {
            addTalentPage(v, page, pages[page]);
            any = true;
        }
    if (!any)   // the four pages' places, empty, with their core talent slots (two on the first page)
        for (int page = 0; page < 4; ++page) {
            auto* head = new QHBoxLayout;
            head->setSpacing(4);
            head->addWidget(placeholder(28, page == 0 ? "No talent page" : "Empty"));
            for (int c = 0; c < (page == 0 ? 2 : 1); ++c) head->addWidget(placeholder(30, {}));
            head->addStretch(1);
            v->addLayout(head);
        }
}

// A talent page: its god or profession with the points spent and its core talents, then its talents' pictures.
void SummaryPage::addTalentPage(QVBoxLayout* box, int page, const nlohmann::json& panel) {
    const std::string slug = panel.value("board", "");
    QString name = qs(slug).replace('_', ' ');
    if (src_.boards)
        for (const auto& b : *src_.boards)
            if (b.value("slug", "") == slug) name = qs(b.value("name", slug));
    int points = 0;
    for (const auto& n : panel.value("nodes", nlohmann::json::array()))
        if (n.is_array() && n.size() > 2 && n[2].is_number()) points += n[2].get<int>();
    TalentEditor* editor = src_.talents;
    auto hide = [editor] { editor->hideSummaryCard(); };
    // The core talents on the page's own line, right after its name (owner, 2026-12-06).
    auto* head = new QHBoxLayout;
    head->setSpacing(4);
    QWidget* title = chip(boardImage(slug), 28, QString("<b>%1</b>  <span style=\"color:#8a93a0;\">%2 points</span>").arg(name.toHtmlEscaped()).arg(points),
                          nullptr, nullptr);
    for (QLabel* l : title->findChildren<QLabel*>()) l->setWordWrap(false);   // the name on one line, the cores after it
    head->addWidget(title);
    for (const auto& [tier, core] : editor->summaryCores(page)) {
        if (core.isEmpty()) {   // no core talent chosen: an empty slot with a +, as the Talents tab shows it
            QWidget* empty = chip(emptySlot(px(30), devicePixelRatioF()), 30, {}, nullptr, nullptr);
            empty->setToolTip("No core talent chosen");
            head->addWidget(empty);
            continue;
        }
        head->addWidget(chip(coreTalentImage(slug, core.toStdString()), 30, {},
                             [editor, page, tier](QWidget* w) { editor->showSummaryCard(page, -1, tier, w); }, hide));
    }
    head->addStretch(1);
    box->addLayout(head);
    QGridLayout* grid = gridOf(box, 1);
    int i = 0;
    for (const TalentEditor::SummaryTalent& t : editor->summaryTalents(page)) {
        const int col = t.col, row = t.row;
        place(grid, chip(t.picture, 26, {}, [editor, page, col, row](QWidget* w) { editor->showSummaryCard(page, col, row, w); }, hide,
                         t.item ? QString() : QString::number(t.points)),
              i++, 13, false);
    }
}

// The slate board as the Slates tab draws it, small and still; hovering a slate shows its card and what taking it off
// the board would change.
void SummaryPage::addSlates(QVBoxLayout* column) {
    QVBoxLayout* v = section(column, "Slates", "Slates");
    SlateEditor* editor = src_.slates;
    const int kCell = px(34);
    if (editor->boardSlates().empty()) {   // the empty board
        auto* board = new QLabel;
        board->setObjectName("summaryPicture");
        board->setPixmap(editor->boardPicture(kCell));
        board->setFixedSize(6 * kCell, 6 * kCell);
        board->setToolTip("No slates on the board");
        v->addWidget(board, 0, Qt::AlignLeft);
        return;
    }
    auto* board = new SlateBoardView(editor->boardPicture(kCell), kCell, [editor](int c, int r) { return editor->slateAtCell(c, r); });
    for (int r = 0; r < 6 && !board->property("hoverPoint").isValid(); ++r)
        for (int c = 0; c < 6; ++c)
            if (editor->slateAtCell(c, r) >= 0) {
                board->setProperty("hoverPoint", QPoint(c * kCell + kCell / 2, r * kCell + kCell / 2));   // the window check's
                break;
            }
    board->show = [this, editor, board](int index, std::pair<int, int> cell, QRect at) {
        showItemCard(board, QString("slate:%1").arg(index), [editor, index, cell] { return editor->slateCard(index, cell); },
                     [editor, index] { return editor->takeOffAsk(index); }, at);
    };
    board->hide = [this] {
        itemHover_ = nullptr;
        itemCard_->hide();
    };
    v->addWidget(board, 0, Qt::AlignLeft);
}

// Each Pactspirit with its level, then its whole chain from the portrait: Micro, Micro, Medium three times, the major
// node, and an Undetermined Fate with its extra slots when it has one; a Fate shows in the node it fills.
void SummaryPage::addPacts(QVBoxLayout* column) {
    QVBoxLayout* v = section(column, "Pactspirits", "Pactspirits");
    PactEditor* editor = src_.pacts;
    std::map<int, std::vector<PactEditor::SummaryPlace>> byPact;
    for (const PactEditor::SummaryPlace& p : editor->summaryPlaces()) byPact[p.pick.pact].push_back(p);
    if (byPact.empty()) {   // three Pactspirit slots and their chains, empty
        for (int pact = 0; pact < 3; ++pact) {
            v->addWidget(placeholder(34, pact == 0 ? "No Pactspirits" : "Empty"));
            auto* chain = new LinkedRow;
            for (const int size : {22, 22, 28, 28, 28, 32}) chain->add(placeholder(size, {}));
            chain->finish();
            v->addWidget(chain);
        }
        return;
    }
    auto hide = [editor] { editor->hideSummaryCard(); };
    const qreal dpr = devicePixelRatioF();
    for (const auto& [pact, places] : byPact) {
        LinkedRow* chain = nullptr;
        for (const PactEditor::SummaryPlace& p : places) {
            const PactEditor::Pick pick = p.pick;
            auto show = [editor, pick](QWidget* w) { editor->showSummaryCard(pick, w); };
            if (pick.part == PactEditor::Part::Portrait) {
                v->addWidget(chip(p.picture, 34, "<b>" + p.title.toHtmlEscaped() + "</b>  <span style=\"color:#8a93a0;\">" +
                                                     p.where.toHtmlEscaped() + "</span>",
                                  show, hide));
                chain = new LinkedRow;
                v->addWidget(chain);
                continue;
            }
            if (!chain) continue;
            const bool medium = pick.part == PactEditor::Part::Node && pick.index >= 6;
            const int size = pick.part == PactEditor::Part::Major ? 32 : medium ? 28 : 22;
            QWidget* c = chip(roundIcon(p.picture, px(size), QColor(22, 30, 52), p.off ? QColor(90, 92, 100) : QColor(200, 170, 90), dpr, 0.04),
                              size, {}, show, hide);
            if (p.off) c->setToolTip("Deactivated");
            chain->add(c);
        }
        if (chain) chain->finish();
    }
}
