#include "translations.h"

#include <QCoreApplication>
#include <QDir>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

#include <memory>
#include <vector>

namespace gw {
namespace {

const QString kResourceDir = QStringLiteral(":/i18n");

// Translations a native speaker has checked. Add a code once its check is
// done; every other translation is a draft.
const QStringList kChecked{};

class PseudoTranslator : public QTranslator
{
public:
    QString translate(const char *, const char *sourceText, const char *, int) const override
    {
        return QStringLiteral("⟦") + QString::fromUtf8(sourceText) + QStringLiteral("⟧");
    }
    bool isEmpty() const override { return false; }
};

std::vector<std::unique_ptr<QTranslator>> &installed()
{
    static std::vector<std::unique_ptr<QTranslator>> list;
    return list;
}

} // namespace

QStringList availableLanguages()
{
    QStringList codes{QStringLiteral("en")};
    const QStringList files = QDir(kResourceDir).entryList({QStringLiteral("groundwork_*.qm")}, QDir::Files);
    for (const QString &file : files) {
        // A language nobody has translated yet would show only English.
        QTranslator translation;
        if (translation.load(file, kResourceDir) && !translation.isEmpty())
            codes << file.mid(11, file.size() - 11 - 3); // groundwork_<code>.qm
    }
    return codes;
}

QString offeredLanguage(const QString &requested)
{
    if (requested == kPseudoLanguage)
        return requested;
    const QStringList have = availableLanguages();
    if (have.contains(requested))
        return requested;
    const QString language = requested.section(QLatin1Char('_'), 0, 0);
    return have.contains(language) ? language : QStringLiteral("en");
}

QString systemLanguage() { return offeredLanguage(QLocale::system().name()); } // e.g. af_ZA

bool loadLanguage(const QString &code)
{
    for (auto &t : installed())
        QCoreApplication::removeTranslator(t.get());
    installed().clear();
    // Sizes and dates in the language shown; the system's own locale
    // where it is that language, so its region's formats stay.
    auto useLocaleOf = [](const QString &shown) {
        const QLocale chosen(shown);
        QLocale::setDefault(QLocale::system().language() == chosen.language() ? QLocale::system() : chosen);
    };
    useLocaleOf(code == kPseudoLanguage ? QLocale::system().name() : code);

    if (code == kPseudoLanguage) {
        installed().push_back(std::make_unique<PseudoTranslator>());
        QCoreApplication::installTranslator(installed().back().get());
        return true;
    }
    if (code == QLatin1String("en"))
        return true;

    auto own = std::make_unique<QTranslator>();
    if (!own->load(QStringLiteral("groundwork_") + code, kResourceDir)) {
        useLocaleOf(QStringLiteral("en")); // its text stays English
        return false;
    }
    QCoreApplication::installTranslator(own.get());
    installed().push_back(std::move(own));
    // Qt's own words, such as standard button labels.
    auto qt = std::make_unique<QTranslator>();
    if (qt->load(QStringLiteral("qtbase_") + code, QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        QCoreApplication::installTranslator(qt.get());
        installed().push_back(std::move(qt));
    }
    return true;
}

bool isDraft(const QString &code)
{
    return code != QLatin1String("en") && code != kPseudoLanguage && !kChecked.contains(code);
}

Qt::LayoutDirection directionFor(const QString &code)
{
    if (code == kPseudoLanguage)
        return Qt::LeftToRight;
    return QLocale(code).textDirection();
}

QString isolated(const QString &text)
{
    return QChar(0x2068) + text + QChar(0x2069); // first-strong isolate, then its end
}

QString sizeText(qint64 bytes) { return QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeIecFormat); }

} // namespace gw
