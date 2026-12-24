// Default selection, dependency closure, items that include others, and
// run order (docs/design.md, The levels; S1 and S4).
#include "core/selection.h"
#include "items/networksharesitem.h"

#include <QtTest>

namespace {

class FakeItem : public gw::Item
{
public:
    FakeItem(QString id, gw::Level level, bool installs = false, bool preparation = false,
             QStringList deps = {}, bool licence = false, QStringList includes = {})
        : m_id(std::move(id)), m_level(level), m_installs(installs), m_prep(preparation),
          m_deps(std::move(deps)), m_licence(licence), m_includes(std::move(includes)) {}
    QString id() const override { return m_id; }
    gw::Level level() const override { return m_level; }
    QString title() const override { return m_id; }
    QString applySentence() const override { return {}; }
    QStringList dependsOn() const override { return m_deps; }
    bool installsPackages() const override { return m_installs; }
    bool isPreparation() const override { return m_prep; }
    bool acceptsLicence() const override { return m_licence; }
    QStringList includes() const override { return m_includes; }
    gw::CheckResult check(const gw::CheckContext &) const override { return {}; }
    QList<gw::Step> applySteps(const gw::SystemIdentity &, const gw::CheckContext &) const override { return {}; }

private:
    QString m_id;
    gw::Level m_level;
    bool m_installs, m_prep;
    QStringList m_deps;
    bool m_licence;
    QStringList m_includes;
};

const FakeItem update(QStringLiteral("update"), gw::Level::Essentials, false, true);
const FakeItem codecs(QStringLiteral("codecs"), gw::Level::Essentials, true);
const FakeItem flathub(QStringLiteral("flathub"), gw::Level::Essentials, true);
const FakeItem nvidia(QStringLiteral("nvidia"), gw::Level::Essentials, true, false, {}, true);
const FakeItem fonts(QStringLiteral("fonts"), gw::Level::NiceToHave, true);
const FakeItem hostname(QStringLiteral("hostname"), gw::Level::Configuration);
const FakeItem parser(QStringLiteral("parser"), gw::Level::NiceToHave, true);
const FakeItem terminal(QStringLiteral("terminal"), gw::Level::NiceToHave, true, false, {}, false,
                        {QStringLiteral("parser")});

gw::Catalogue catalogue()
{
    return gw::Catalogue({&update, &codecs, &flathub, &nvidia, &hostname, &fonts, &parser, &terminal});
}

gw::CheckResults results(std::initializer_list<std::pair<const char *, gw::CheckState>> states)
{
    gw::CheckResults r;
    for (const auto &[id, state] : states)
        r.insert(QString::fromLatin1(id), {state, {}});
    return r;
}

using S = gw::CheckState;
QStringList sorted(const gw::Selection &s) { QStringList l(s.begin(), s.end()); l.sort(); return l; }

} // namespace

class TstSelection : public QObject
{
    Q_OBJECT
private slots:
    void freshSystemStartsEssentialsAndTheUpdate()
    {
        const auto r = results({{"update", S::NotDone}, {"codecs", S::NotDone}, {"flathub", S::NotDone},
                                {"nvidia", S::NotNeeded}, {"hostname", S::NotDone}, {"fonts", S::NotDone}});
        QCOMPARE(sorted(catalogue().defaultSelection(r)),
                 QStringList({"codecs", "flathub", "update"}));
    }

    // Opening folders to the network is only ever the user's choice
    // (GRND-0066, INV-6).
    void networkSharesNeverStartsOn()
    {
        const gw::NetworkSharesItem shares;
        const gw::Catalogue withShares({&update, &shares});
        const auto r = results({{"update", S::NotDone}, {"network-shares", S::NotDone}});
        QVERIFY(!withShares.defaultSelection(r).contains(QStringLiteral("network-shares")));
    }

    void setUpSystemStartsNothingEvenWithUpdatesWaiting() // S1
    {
        const auto r = results({{"update", S::NotDone}, {"codecs", S::Done}, {"flathub", S::Done},
                                {"nvidia", S::NotNeeded}, {"hostname", S::Done}, {"fonts", S::NotDone}});
        QVERIFY(catalogue().defaultSelection(r).isEmpty());
    }

    void switchingOnAnInstallPullsTheUpdateAndSaysSo()
    {
        const auto r = results({{"update", S::NotDone}, {"fonts", S::NotDone}});
        gw::Selection s;
        QCOMPARE(catalogue().switchOn(s, QStringLiteral("fonts"), r), QStringList{"update"});
        QCOMPARE(sorted(s), QStringList({"fonts", "update"}));
    }

    void aDoneDependencyIsNotPulled()
    {
        const auto r = results({{"update", S::Done}, {"fonts", S::NotDone}});
        gw::Selection s;
        QVERIFY(catalogue().switchOn(s, QStringLiteral("fonts"), r).isEmpty());
        QCOMPARE(sorted(s), QStringList{"fonts"});
    }

    void theUpdateCanBeSwitchedOnAlone() // S4
    {
        gw::Selection s;
        catalogue().switchOn(s, QStringLiteral("update"), results({{"update", S::NotDone}}));
        QCOMPARE(sorted(s), QStringList{"update"});
    }

    void switchingOffADependencySwitchesOffWhatNeedsIt()
    {
        gw::Selection s{QStringLiteral("update"), QStringLiteral("codecs"), QStringLiteral("hostname")};
        QCOMPARE(catalogue().switchOff(s, QStringLiteral("update"), {}), QStringList{"codecs"});
        QCOMPARE(sorted(s), QStringList{"hostname"});
    }

    // GRND-0111: with its packages already here, an item neither pulls the
    // update nor goes off with it.
    void anItemWithNothingToInstallNeedsNoPreparation()
    {
        auto r = results({{"update", S::NotDone}, {"fonts", S::NotDone}});
        r[QStringLiteral("fonts")].nothingToInstall = true;
        gw::Selection s;
        QVERIFY(catalogue().switchOn(s, QStringLiteral("fonts"), r).isEmpty());
        QCOMPARE(sorted(s), QStringList{"fonts"});

        s.insert(QStringLiteral("update"));
        QVERIFY(catalogue().switchOff(s, QStringLiteral("update"), r).isEmpty());
        QCOMPARE(sorted(s), QStringList{"fonts"});
    }

    // What an item declares it depends on stays: only the preparation goes.
    void nothingToInstallKeepsDeclaredDependencies()
    {
        const FakeItem needsParser(QStringLiteral("needs-parser"), gw::Level::NiceToHave, true, false,
                                   {QStringLiteral("parser")});
        gw::CheckResult nothing;
        nothing.nothingToInstall = true;
        QCOMPARE(catalogue().dependencies(needsParser, nothing), QStringList{"parser"});
    }

    void runOrderIsCatalogueOrder()
    {
        const gw::Selection s{QStringLiteral("fonts"), QStringLiteral("codecs"), QStringLiteral("update")};
        QCOMPARE(catalogue().runOrder(s), QStringList({"update", "codecs", "fonts"}));
    }

    void orderProblemsFindsAnItemBeforeItsDependency()
    {
        QVERIFY(catalogue().orderProblems().isEmpty());
        const gw::Catalogue bad({&codecs, &update});
        QCOMPARE(bad.orderProblems(), QStringList{"codecs is listed before update"});
        const FakeItem orphan(QStringLiteral("orphan"), gw::Level::NiceToHave, false, false,
                              {QStringLiteral("missing")});
        QCOMPARE(gw::Catalogue({&orphan}).orderProblems(), QStringList{"orphan depends on unknown missing"});
    }

    void aHeldOffItemNeverStartsSwitchedOn() // docs/design.md, The levels
    {
        class HeldOff : public FakeItem
        {
        public:
            using FakeItem::FakeItem;
            bool startsSwitchedOff() const override { return true; }
        };
        const HeldOff held(QStringLiteral("held"), gw::Level::Essentials);
        QVERIFY(gw::Catalogue({&held}).defaultSelection(results({{"held", S::NotDone}})).isEmpty());
    }

    void aLicenceItemNeverStartsSwitchedOn() // docs/design.md, The levels
    {
        const auto r = results({{"update", S::NotDone}, {"codecs", S::Done}, {"flathub", S::Done},
                                {"nvidia", S::NotDone}});
        QVERIFY(catalogue().defaultSelection(r).isEmpty());
        gw::Selection s;
        QCOMPARE(catalogue().switchOn(s, QStringLiteral("nvidia"), r), QStringList{"update"});
        QCOMPARE(sorted(s), QStringList({"nvidia", "update"}));
    }

    // GRND-0081: an item that includes another switches it off when it is
    // switched on, and says which it switched off.
    void switchingOnAnItemSwitchesOffWhatItIncludes()
    {
        const auto r = results({{"update", S::Done}, {"parser", S::NotDone}, {"terminal", S::NotDone}});
        gw::Selection s;
        catalogue().switchOn(s, QStringLiteral("parser"), r);
        QStringList off;
        QVERIFY(catalogue().switchOn(s, QStringLiteral("terminal"), r, &off).isEmpty());
        QCOMPARE(off, QStringList{"parser"});
        QCOMPARE(sorted(s), QStringList{"terminal"});
    }

    void anIncludedItemThatIsOffIsNotReported()
    {
        const auto r = results({{"update", S::Done}, {"terminal", S::NotDone}});
        gw::Selection s;
        QStringList off;
        catalogue().switchOn(s, QStringLiteral("terminal"), r, &off);
        QVERIFY(off.isEmpty());
    }

    // Including is one way: the user may still want the included item.
    void anIncludedItemCanBeSwitchedBackOn()
    {
        const auto r = results({{"update", S::Done}, {"parser", S::NotDone}, {"terminal", S::NotDone}});
        gw::Selection s;
        catalogue().switchOn(s, QStringLiteral("terminal"), r);
        QStringList off;
        catalogue().switchOn(s, QStringLiteral("parser"), r, &off);
        QVERIFY(off.isEmpty());
        QCOMPARE(sorted(s), QStringList({"parser", "terminal"}));
    }

    void orderProblemsFindsAnIncludeOfAnUnknownItem()
    {
        const FakeItem stray(QStringLiteral("stray"), gw::Level::NiceToHave, false, false, {}, false,
                             {QStringLiteral("missing")});
        QCOMPARE(gw::Catalogue({&stray}).orderProblems(), QStringList{"stray includes unknown missing"});
    }

    void orderProblemsFindsADependencyOnALicenceItem()
    {
        const FakeItem needsNvidia(QStringLiteral("needs-nvidia"), gw::Level::NiceToHave, false, false,
                                   {QStringLiteral("nvidia")});
        QCOMPARE(gw::Catalogue({&update, &nvidia, &needsNvidia}).orderProblems(),
                 QStringList{"needs-nvidia depends on licence item nvidia"});
    }
    // GRND-0216 (V-169): dependencies are followed two steps: an app needing
    // Flathub pulls Flathub, and Flathub, which installs, pulls the update;
    // switching the update off takes both with it.
    void aTwoStepChainIsFollowedBothWays()
    {
        const FakeItem app(QStringLiteral("app"), gw::Level::NiceToHave, false, false, {QStringLiteral("flathub")});
        const gw::Catalogue chain({&update, &flathub, &app});
        const auto r = results({{"update", S::NotDone}, {"flathub", S::NotDone}, {"app", S::NotDone}});
        gw::Selection s;
        QStringList pulled = chain.switchOn(s, QStringLiteral("app"), r);
        pulled.sort();
        QCOMPARE(pulled, QStringList({"flathub", "update"}));
        QCOMPARE(sorted(s), QStringList({"app", "flathub", "update"}));
        pulled = chain.switchOff(s, QStringLiteral("update"), r);
        pulled.sort();
        QCOMPARE(pulled, QStringList({"app", "flathub"}));
        QVERIFY(s.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TstSelection)
#include "tst_selection.moc"
