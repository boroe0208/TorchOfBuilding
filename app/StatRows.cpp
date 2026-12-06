#include "StatRows.h"

#include "Theme.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {

// A row's box: the window's base with a touch of its text colour, as the Sheet tab's rows.
QColor rowFill() {
    const theme::Tokens& t = theme::current();
    const double k = 0.07;
    return QColor::fromRgbF(t.base.redF() + (t.text.redF() - t.base.redF()) * k, t.base.greenF() + (t.text.greenF() - t.base.greenF()) * k,
                            t.base.blueF() + (t.text.blueF() - t.base.blueF()) * k);
}

QLabel* richLabel(const QString& html, Qt::Alignment align) {
    auto* label = new QLabel(html);
    label->setTextFormat(Qt::RichText);
    label->setWordWrap(true);
    label->setAlignment(align | Qt::AlignVCenter);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return label;
}

// A grid whose rows after the header sit in boxes (painted behind the cells, so the columns line up across rows).
class GridBox : public QWidget {
public:
    using QWidget::QWidget;

protected:
    void paintEvent(QPaintEvent*) override {
        auto* grid = static_cast<QGridLayout*>(layout());
        if (!grid || grid->columnCount() == 0) return;
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(rowFill());
        const int last = grid->columnCount() - 1;
        for (int r = 1; r < grid->rowCount(); ++r) {
            const QRect row = grid->cellRect(r, 0).united(grid->cellRect(r, last)).adjusted(-6, -3, 6, 3);
            p.drawRoundedRect(QRectF(row), theme::radiusSmall(), theme::radiusSmall());
        }
    }
};

}  // namespace

StatRows::StatRows(QWidget* parent) : QFrame(parent) {
    setObjectName("statRows");
    layout_ = new QVBoxLayout(this);
    layout_->setContentsMargins(4, 4, 4, 4);
    layout_->setSpacing(3);
    layout_->addStretch(1);   // the rows at the top; what is left over stays empty below them
    theme::onChange(this, [this] { restyle(); });
}

void StatRows::restyle() {
    const theme::Tokens& t = theme::current();
    setStyleSheet(QString("#statRows { background: %1; border: 1px solid %2; border-radius: %3px; }"
                          "#statRows QFrame#statRow { background: %4; border: none; border-radius: %5px; }"
                          "#statRows QLabel { background: transparent; color: %6; }")
                      .arg(t.base.name(), t.border.name())
                      .arg(theme::radius())
                      .arg(rowFill().name())
                      .arg(theme::radiusSmall())
                      .arg(t.text.name()));
    update();
}

void StatRows::clear() {
    while (QLayoutItem* item = layout_->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->hide();   // gone at once; deleted when the event loop runs
            w->deleteLater();
        }
        delete item;
    }
    layout_->addStretch(1);
}

void StatRows::put(QWidget* w) {
    w->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);   // never squeezed below its height: the list scrolls
    layout_->insertWidget(layout_->count() - 1, w);
    w->show();   // now, not at the layout's queued show: the scroll area sizes the list with every row in it
}

void StatRows::addNote(const QString& html) {
    QLabel* label = richLabel(html, Qt::AlignLeft);
    label->setContentsMargins(3, 2, 3, 2);
    label->setOpenExternalLinks(false);
    put(label);
}

void StatRows::setHtml(const QString& html) {
    clear();
    addNote(html);
}

void StatRows::addRow(const QString& name, const QString& value) {
    auto* row = new QFrame;
    row->setObjectName("statRow");
    auto* h = new QHBoxLayout(row);
    h->setContentsMargins(8, 6, 8, 6);
    h->setSpacing(10);
    h->addWidget(richLabel(name, Qt::AlignLeft), 1);
    QLabel* figure = richLabel("<b>" + value + "</b>", Qt::AlignRight);
    figure->setWordWrap(false);
    h->addWidget(figure);
    put(row);
}

void StatRows::addGrid(const QStringList& header, const std::vector<QStringList>& rows) {
    auto* box = new GridBox;
    auto* grid = new QGridLayout(box);
    grid->setContentsMargins(8, 3, 8, 3);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(9);
    const QString muted = theme::current().muted.name();
    for (int c = 0; c < header.size(); ++c) {
        QLabel* label = richLabel(QString("<span style='color:%1'>%2</span>").arg(muted, header[c]), c == 0 ? Qt::AlignLeft : Qt::AlignRight);
        label->setWordWrap(false);
        grid->addWidget(label, 0, c);
    }
    for (std::size_t r = 0; r < rows.size(); ++r)
        for (int c = 0; c < rows[r].size(); ++c) {
            QLabel* label = richLabel(c == 1 ? "<b>" + rows[r][c] + "</b>" : rows[r][c], c == 0 ? Qt::AlignLeft : Qt::AlignRight);
            label->setWordWrap(false);
            grid->addWidget(label, static_cast<int>(r) + 1, c);
        }
    grid->setColumnStretch(0, 1);
    put(box);
}

QScrollArea* StatRows::scrolling(StatRows* rows) {
    auto* scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet("QScrollArea { background: transparent; border: none; }");
    scroll->viewport()->setAutoFillBackground(false);
    rows->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
    scroll->setWidget(rows);
    return scroll;
}
