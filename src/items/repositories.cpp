#include "repositories.h"

namespace gw {

QString repositoryAlias(const CheckContext &context, const std::function<bool(const QString &)> &baseurlMatches,
                        bool *disabled)
{
    QString firstDisabled;
    for (const QStringList names = context.entries(kReposDir); const QString &name : names) {
        if (!name.endsWith(QLatin1String(".repo")))
            continue;
        const auto text = context.readFile(kReposDir + QLatin1Char('/') + name);
        if (!text)
            continue;
        // One .repo file can hold several [alias] sections.
        QString alias;
        bool matches = false;
        bool enabled = true;
        auto finish = [&]() {
            if (disabled && matches && !enabled && firstDisabled.isEmpty())
                firstDisabled = alias;
            return matches && enabled ? alias : QString();
        };
        for (const QList<QByteArray> rawLines = text->split('\n'); const QByteArray &raw : rawLines) {
            const QString line = QString::fromUtf8(raw).trimmed();
            if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
                if (!finish().isEmpty())
                    return finish();
                alias = line.mid(1, line.size() - 2);
                matches = false;
                enabled = true;
                continue;
            }
            // A hand-edited file may put spaces round "=" (GRND-0171).
            const qsizetype eq = line.indexOf(QLatin1Char('='));
            const QString key = line.left(eq).trimmed();
            if (eq > 0 && key == QLatin1String("baseurl"))
                matches = baseurlMatches(line.mid(eq + 1).trimmed());
            else if (eq > 0 && key == QLatin1String("enabled"))
                enabled = repoSwitchOn(line.mid(eq + 1).trimmed());
        }
        if (!finish().isEmpty())
            return finish();
    }
    if (disabled)
        *disabled = !firstDisabled.isEmpty();
    return firstDisabled;
}

QList<Step> enablingSteps(const QString &alias, bool disabled, const QString &label)
{
    if (!disabled)
        return {};
    return {Step{{QStringLiteral("zypper"), QStringLiteral("-n"), QStringLiteral("modifyrepo"), QStringLiteral("-e"), alias},
                 true, Step::Tool::Zypper, label}};
}

QList<Step> usableRepository(const CheckContext &context, const QString &urlPart, const QString &label, QString *alias)
{
    bool disabled = false;
    *alias = repositoryAlias(context, [&](const QString &line) { return line.contains(urlPart, Qt::CaseInsensitive); },
                        &disabled);
    return enablingSteps(*alias, disabled, label);
}

bool repoSwitchOn(const QString &value)
{
    return value == QLatin1String("1") || value == QLatin1String("yes") || value == QLatin1String("true");
}

} // namespace gw
