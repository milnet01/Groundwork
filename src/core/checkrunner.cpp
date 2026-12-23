#include "checkrunner.h"

#include <QCoreApplication>

#include <atomic>
#include <thread>
#include <vector>

namespace gw {

namespace {

// Checks run at once. Most wait on a program they start, so this many
// share the wait; startup took 10 s one at a time (measured 2026-12-23).
constexpr qsizetype kCheckLanes = 8;

} // namespace

CheckResults runChecks(const QList<const Item *> &items, const CheckContext &context)
{
    std::vector<CheckResult> found(items.size());
    std::atomic<qsizetype> next = 0;
    const auto work = [&] {
        for (qsizetype i = next++; i < items.size(); i = next++)
            found[i] = items[i]->check(context);
    };
    {
        std::vector<std::jthread> lanes;
        for (qsizetype i = 1; i < std::min(items.size(), kCheckLanes); ++i)
            lanes.emplace_back(work);
        work();
    } // each lane is joined here
    CheckResults results;
    for (qsizetype i = 0; i < items.size(); ++i) {
        const Item *item = items[i];
        CheckResult result = found[i];
        // "Couldn't tell" always says why, so a row never shows a bare unknown.
        if (result.state == CheckState::CouldNotTell && result.detail.isEmpty())
            result.detail = QCoreApplication::translate("gw::CheckRunner", "The check gave no reason.");
        results.insert(item->id(), result);
    }
    return results;
}

QString stateText(CheckState state)
{
    switch (state) {
    case CheckState::Done: return QCoreApplication::translate("gw::CheckRunner", "already done");
    case CheckState::NotDone: return QCoreApplication::translate("gw::CheckRunner", "not done");
    case CheckState::NotNeeded: return QCoreApplication::translate("gw::CheckRunner", "not needed here");
    case CheckState::CouldNotTell: return QCoreApplication::translate("gw::CheckRunner", "couldn't tell");
    }
    return {};
}

QString stateLine(const Item &item, const CheckResult &result)
{
    if (item.isPreparation() && result.state == CheckState::NotDone && !result.detail.isEmpty())
        return result.detail;
    QString line = stateText(result.state);
    if (!result.detail.isEmpty())
        line += QStringLiteral(" — ") + result.detail;
    return line;
}

} // namespace gw
