// The language the app speaks (GRND-0032; docs/design.md, Text). The
// language follows the system's unless one is chosen; a right-to-left
// language mirrors the layout. Commands a check reads still run with
// LC_ALL=C (commandrunner.cpp), whatever this says.
#pragma once

#include <QString>
#include <QStringList>
#include <Qt>

namespace gw {

// "pseudo" wraps every translatable string in ⟦ ⟧, so a string that is
// not translatable shows up unwrapped.
inline const QString kPseudoLanguage = QStringLiteral("pseudo");

// Language codes with a non-empty translation built in, plus "en", the
// source.
QStringList availableLanguages();

// A requested language as a code this app has: the code itself, else its
// language without the region ("de_DE" gives "de"), else "en". "pseudo"
// stays as it is.
QString offeredLanguage(const QString &requested);

// The system's language as offeredLanguage gives it.
QString systemLanguage();

// Installs the translation for a code, replacing any installed before.
// Returns false, leaving the source text, when there is none.
bool loadLanguage(const QString &code);

// True for a translation no native speaker has checked yet, which ships
// marked as a draft (GRND-0041; docs/design.md, Text). False for English.
bool isDraft(const QString &code);

Qt::LayoutDirection directionFor(const QString &code);

// A path, filesystem or name keeps its own direction inside translated
// text. Unmarked, "/dev/vda3" in right-to-left text came out as
// "dev/vda3/" (GRND-0076's VM run).
QString isolated(const QString &text);

// A size in powers of 1024 (KiB, MiB, GiB), one decimal, written the way
// the language loaded writes numbers.
QString sizeText(qint64 bytes);

} // namespace gw
