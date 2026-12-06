#pragma once

#include <QFrame>
#include <QStringList>

#include <vector>

class QScrollArea;
class QVBoxLayout;

// The Main tab's figures (the DPS headline, the DPS rows, the defences): one box of rows, each row a name on the left and
// its value on the right in a box of its own, with the App style's corners (owner, 2026-12-06: the left panes follow
// Soft and Square as the rest; a text browser's table cells could only be square). Names, values and notes are rich
// text; the colours are the theme's.
class StatRows : public QFrame {
public:
    explicit StatRows(QWidget* parent = nullptr);

    void clear();
    // A paragraph of rich text (a caption, the headline figure, a note); setHtml clears first.
    void addNote(const QString& html);
    void setHtml(const QString& html);
    // A row: name and value (shown bold).
    void addRow(const QString& name, const QString& value);
    // A table: a muted header row, then rows in boxes; the first column left, the others right, the second bold.
    void addGrid(const QStringList& header, const std::vector<QStringList>& rows);

    // A scroll area showing rows (for a list that can outgrow its place).
    static QScrollArea* scrolling(StatRows* rows);

private:
    void restyle();
    void put(QWidget* w);   // after the rows so far

    QVBoxLayout* layout_;
};
