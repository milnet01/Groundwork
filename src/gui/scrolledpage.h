// A wizard page whose content scrolls rather than squeezing its text or
// growing past the screen; the window keeps one size (GRND-0109).
#pragma once

#include <QFrame>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QWizardPage>

namespace gw {

// Fills page, which has no layout yet, with a frameless scroll area, and
// returns the layout inside it for the page's content.
inline QVBoxLayout *scrolled(QWizardPage *page)
{
    auto *inner = new QWidget;
    auto *layout = new QVBoxLayout(inner);
    auto *scroll = new QScrollArea(page);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(inner);
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(scroll);
    return layout;
}

} // namespace gw
