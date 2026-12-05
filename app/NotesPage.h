#pragma once

#include <QString>
#include <QTextEdit>
#include <QWidget>

#include <nlohmann/json_fwd.hpp>

#include <functional>
#include <map>
#include <utility>
#include <vector>

class QLabel;
class QMimeData;
class QTextDocument;
class QToolButton;

// The Notes tab (owner, 2026-12-06): notes for whichever editing tab is open (Hero, Skills, Gear, ...), written by a
// build's maker for the people they share it with. One note per editing tab, kept in the build as "notes": {"hero":
// "<p>...</p>", ...}, shared by every loadout (tob/Loadouts.h). A note is a small HTML subset (toStored): paragraphs,
// bullet lists, bold, italic, underline, line breaks and the colours below; whatever else a file, a share code or a
// paste brings is dropped, and pictures or style sheets it names are never loaded (the editor's document loads none).
class NotesPage : public QWidget {
    Q_OBJECT

public:
    explicit NotesPage(QWidget* parent = nullptr);

    // The build whose notes show; its "notes" are written as the player types. keepView (Undo/Redo): the text cursor
    // stays where it was.
    void setBuild(nlohmann::json* build, bool keepView = false);
    // The editing tab whose note shows: its key in "notes" and its title.
    void setTab(const QString& key, const QString& title);
    QString tab() const { return key_; }
    QTextEdit* editor() const { return edit_; }
    // The editing tabs' keys and titles, in their order, for the line naming the other tabs with notes.
    void setTabTitles(std::vector<std::pair<QString, QString>> titles);
    int notedTabs() const;   // how many editing tabs have a note

    // The text colours offered: a name and #rrggbb; each reads on the light and the dark theme (contrast 3 or more on
    // both windows; the amber is CheckColour.h's).
    static const std::vector<std::pair<QString, QString>>& colours();
    // A document in the stored subset; empty when it holds no text.
    static QString toStored(const QTextDocument& doc);
    // Any HTML (a file's note, a paste) in the stored subset.
    static QString sanitise(const QString& html);

signals:
    void edited();       // typing (and pasting): the window groups it into Undo steps by pauses
    void formatting();   // a formatting button is about to change the note: typing before it is its own step
    void formatted();    // a formatting button changed the note: one Undo step
    void notedChanged(); // a note was added or emptied

private:
    void load(bool keepView);
    void store();
    void format(const std::function<void()>& change);
    void showFormat();
    void showOthers();
    QToolButton* button(const QString& text, const QString& tip, const QString& name, bool checkable);

    nlohmann::json* build_ = nullptr;
    QString key_, title_;
    bool loading_ = false;
    bool formatting_ = false;   // a formatting button's change: one step, not typing
    std::map<QString, int> cursors_;   // where the cursor was in each tab's note (this run only)
    std::vector<std::pair<QString, QString>> titles_;
    QLabel* heading_ = nullptr;
    QLabel* others_ = nullptr;
    QTextEdit* edit_ = nullptr;
    QToolButton* bold_ = nullptr;
    QToolButton* italic_ = nullptr;
    QToolButton* underline_ = nullptr;
    QToolButton* bullets_ = nullptr;
};

// The note's editor: pastes come in as the stored subset.
class NotesEdit : public QTextEdit {
    Q_OBJECT

public:
    explicit NotesEdit(QWidget* parent = nullptr);

protected:
    void insertFromMimeData(const QMimeData* source) override;
};
