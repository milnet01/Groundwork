// The label the wizard's pages use for their sentences.
#pragma once

#include <QLabel>
#include <QString>

namespace gw {

// A plain-text label that wraps its words, so no text is read as markup.
inline QLabel *wrapped(QWidget *parent, const QString &text = {})
{
    auto *label = new QLabel(text, parent);
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    return label;
}

} // namespace gw
