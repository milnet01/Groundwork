// runChecks keeps every result and never lets "couldn't tell" go without a
// reason.
#include "core/checkrunner.h"

#include <QTemporaryDir>
#include <QtTest>

namespace {

class FakeItem : public gw::Item
{
public:
    FakeItem(QString id, gw::CheckResult result) : m_id(std::move(id)), m_result(std::move(result)) {}
    QString id() const override { return m_id; }
    gw::Level level() const override { return gw::Level::Essentials; }
    QString title() const override { return m_id; }
    QString applySentence() const override { return {}; }
    gw::CheckResult check(const gw::CheckContext &) const override { return m_result; }
    QList<gw::Step> applySteps(const gw::SystemIdentity &, const gw::CheckContext &) const override { return {}; }

private:
    QString m_id;
    gw::CheckResult m_result;
};

// Waits up to 3 s for the other check to start too: Done when it did.
class MeetingItem : public FakeItem
{
public:
    MeetingItem(QString id, std::atomic_int *started) : FakeItem(std::move(id), {}), m_started(started) {}
    gw::CheckResult check(const gw::CheckContext &) const override
    {
        ++*m_started;
        QDeadlineTimer deadline(3000);
        while (*m_started < 2 && !deadline.hasExpired())
            QThread::msleep(5);
        return {*m_started >= 2 ? gw::CheckState::Done : gw::CheckState::NotDone, {}};
    }

private:
    std::atomic_int *m_started;
};

} // namespace

class TstCheckRunner : public QObject
{
    Q_OBJECT
private slots:
    void keepsEveryResult()
    {
        QTemporaryDir root;
        const FakeItem done(QStringLiteral("a"), {gw::CheckState::Done, {}});
        const FakeItem notDone(QStringLiteral("b"), {gw::CheckState::NotDone, {}});
        const auto results = gw::runChecks({&done, &notDone}, gw::CheckContext(gw::FileReader(root.path())));
        QCOMPARE(results.size(), 2);
        QCOMPARE(results.value(QStringLiteral("a")).state, gw::CheckState::Done);
        QCOMPARE(results.value(QStringLiteral("b")).state, gw::CheckState::NotDone);
    }

    // GRND-0197: each check mostly waits on a program it starts, so they run
    // side by side; one at a time, startup took 10 s (measured 2026-12-23).
    void checksRunTogether()
    {
        QTemporaryDir root;
        std::atomic_int started = 0;
        const MeetingItem a(QStringLiteral("a"), &started);
        const MeetingItem b(QStringLiteral("b"), &started);
        const auto results = gw::runChecks({&a, &b}, gw::CheckContext(gw::FileReader(root.path())));
        QCOMPARE(results.value(QStringLiteral("a")).state, gw::CheckState::Done);
        QCOMPARE(results.value(QStringLiteral("b")).state, gw::CheckState::Done);
    }

    void couldNotTellAlwaysHasAReason()
    {
        QTemporaryDir root;
        const FakeItem unknown(QStringLiteral("u"), {gw::CheckState::CouldNotTell, {}});
        const auto results = gw::runChecks({&unknown}, gw::CheckContext(gw::FileReader(root.path())));
        QVERIFY(!results.value(QStringLiteral("u")).detail.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TstCheckRunner)
#include "tst_checkrunner.moc"
