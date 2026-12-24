// The Wizard on Qt's offscreen display, with fake items and a fake Worker
// script: default toggles, dependency toggling with reasons, Apply's
// availability, the run page reading markers, and closing mid-run.
#include "core/statepaths.h"
#include "core/translations.h"
#include "gui/carrypages.h"
#include "gui/folderlistfield.h"
#include "gui/githubpages.h"
#include "gui/preparepages.h"
#include "gui/itemrow.h"
#include "gui/passwordchannel.h"
#include "gui/runpage.h"
#include "gui/switch.h"
#include "gui/themes.h"
#include "core/folderlist.h"
#include "gui/wizard.h"

#include <QAccessible>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QStandardItemModel>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QTemporaryDir>
#include <QtTest>

#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <ctime>
#include <thread>

namespace {

class FakeItem : public gw::Item
{
public:
    FakeItem(QString id, gw::Level level, bool installs, bool preparation = false)
        : m_id(std::move(id)), m_level(level), m_installs(installs), m_prep(preparation) {}
    QString id() const override { return m_id; }
    gw::Level level() const override { return m_level; }
    QString title() const override { return QStringLiteral("Title of ") + m_id; }
    QString applySentence() const override { return QStringLiteral("Does ") + m_id + QLatin1Char('.'); }
    bool installsPackages() const override { return m_installs; }
    bool isPreparation() const override { return m_prep; }
    gw::CheckResult check(const gw::CheckContext &) const override { return {}; }
    QList<gw::Step> applySteps(const gw::SystemIdentity &, const gw::CheckContext &) const override { return {}; }

private:
    QString m_id;
    gw::Level m_level;
    bool m_installs, m_prep;
};

const FakeItem update(QStringLiteral("update"), gw::Level::Essentials, false, true);
const FakeItem codecs(QStringLiteral("codecs"), gw::Level::Essentials, true);
class FakeValueItem : public FakeItem
{
public:
    using FakeItem::FakeItem;
    QString valuePrompt() const override { return QStringLiteral("Name:"); }
    bool isValidValue(const QString &v) const override { return !v.isEmpty() && !v.contains(QLatin1Char(' ')); }
};
const FakeValueItem hostname(QStringLiteral("hostname"), gw::Level::Configuration, false);
class FakeFolderListItem : public FakeItem
{
public:
    using FakeItem::FakeItem;
    QString valuePrompt() const override { return QStringLiteral("Folders:"); }
    bool valueIsFolderList() const override { return true; }
    QString whyRefused(const QString &path) const override
    {
        return path == QLatin1String("/etc") ? QStringLiteral("Not that one.") : QString();
    }
};
const FakeFolderListItem shares(QStringLiteral("network-shares"), gw::Level::Configuration, false);
const FakeItem fonts(QStringLiteral("fonts"), gw::Level::NiceToHave, true);
const gw::Catalogue catalogue({&update, &codecs, &hostname, &fonts});
class FakeIncluder : public FakeItem
{
public:
    using FakeItem::FakeItem;
    QStringList includes() const override { return {QStringLiteral("parser")}; }
};
const FakeItem parser(QStringLiteral("parser"), gw::Level::NiceToHave, false);
const FakeIncluder terminal(QStringLiteral("terminal"), gw::Level::NiceToHave, false);
const gw::Catalogue including({&parser, &terminal});
// GRND-0082: an item another one offers too.
class FakeOffered : public FakeItem
{
public:
    using FakeItem::FakeItem;
    QStringList alsoOfferedBy() const override { return {QStringLiteral("host")}; }
};
const FakeOffered assistant(QStringLiteral("assistant"), gw::Level::NiceToHave, false);
const FakeItem host(QStringLiteral("host"), gw::Level::NiceToHave, false);
const gw::Catalogue offering({&assistant, &host});
// Starting from a saved setup (GRND-0079): a kept item that is not on by
// default, and one that accepts a licence.
class FakeLicenceItem : public FakeItem
{
public:
    using FakeItem::FakeItem;
    bool acceptsLicence() const override { return true; }
};
const FakeItem firewall(QStringLiteral("firewall"), gw::Level::SystemSetup, false);
const gw::Catalogue withShares({&update, &firewall, &shares});
const FakeLicenceItem nvidia(QStringLiteral("nvidia"), gw::Level::Essentials, true);
const gw::Catalogue restoring({&update, &nvidia, &firewall});
// A kept item held off for now (GRND-0119).
class FakeHeldOffItem : public FakeItem
{
public:
    using FakeItem::FakeItem;
    bool startsSwitchedOff() const override { return true; }
};
const FakeHeldOffItem heldOff(QStringLiteral("disk-scheduler"), gw::Level::SystemSetup, false);
const gw::Catalogue restoringHeldOff({&update, &heldOff});
// A kept item that switches another off by including it (GRND-0098).
const gw::Catalogue restoringIncluding({&update, &parser, &terminal});

const QByteArray kFakeWorker = R"(#!/bin/sh
if [ -n "$FAKE_WORKER_LOG" ]; then echo "$*" >> "$FAKE_WORKER_LOG"; fi
if [ -n "$FAKE_ASK" ]; then echo "$GROUNDWORK_ASKPASS_SOCKET" > "$FAKE_ASK"; fi
shift 3
n=0
for id in "$@"; do
  n=$((n+1))
  echo "@@STEP_BEGIN@@|$id|$n|$#|$id"
  if [ -n "$FAKE_STOP" ]; then
    while [ ! -f "$FAKE_STOP" ]; do sleep 0.05; done
    echo "@@STEP_END@@|$id|ok|"; echo "@@DONE@@|1|0|1"; exit 5
  fi
  echo "@@ACTION@@|$id|Doing $id"
  echo "plain output line"
  echo "@@STEP_END@@|$id|ok|"
done
echo "@@DONE@@|$#|0|0"
)";

constexpr qint64 kGiB = gw::kGiB;

// A UEFI computer with 8 GiB of memory and four drives: a blank USB stick,
// the system's own drive, a spinning disk with Windows and free space, and
// a Windows disk whose free space fits openSUSE only without hibernating.
gw::DriveSurvey fakeSurvey()
{
    gw::Drive stick;
    stick.path = QStringLiteral("/dev/sdb");
    stick.model = QStringLiteral("Blank Stick");
    stick.serial = QStringLiteral("B1");
    stick.tran = QStringLiteral("usb");
    stick.size = 100 * kGiB;
    gw::Drive system;
    system.path = QStringLiteral("/dev/nvme0n1");
    system.model = QStringLiteral("System Drive");
    system.tran = QStringLiteral("nvme");
    system.size = 500 * kGiB;
    system.inUse = QStringLiteral("In use: /dev/nvme0n1p2 is mounted at /.");
    gw::Drive windows;
    windows.path = QStringLiteral("/dev/sdc");
    windows.model = QStringLiteral("Windows Disk");
    windows.pttype = QStringLiteral("gpt");
    windows.ptuuid = QStringLiteral("0b6f8a37-1c2d-4e5f-9a0b-1c2d3e4f5a6b");
    windows.size = 500 * kGiB;
    windows.rotational = true;
    windows.partitions = {{QStringLiteral("/dev/sdc1"), gw::kMiB, 100 * gw::kMiB, QStringLiteral("vfat"), {}, {}, {}},
                          {QStringLiteral("/dev/sdc2"), 101 * gw::kMiB, 200 * kGiB, QStringLiteral("ntfs"),
                           QStringLiteral("Windows"), {}, {}}};
    gw::Drive tight = windows;
    tight.path = QStringLiteral("/dev/sdd");
    tight.model = QStringLiteral("Tight Windows Disk");
    tight.ptuuid = QStringLiteral("5d2e9c41-7a3b-4c8d-9e0f-2a3b4c5d6e7f");
    tight.size = 229 * kGiB; // about 29 GiB free: 24 needed, 30 to hibernate
    for (gw::Partition &p : tight.partitions)
        p.path.replace(QLatin1String("sdc"), QLatin1String("sdd"));
    return {{stick, system, windows, tight}, gw::Firmware::Uefi, 8 * kGiB, {}};
}

} // namespace

class TstWizard : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    qint64 m_free = 100 * kGiB; // the save folder's free space
    gw::GithubSurvey m_github;  // what the GitHub job's pages read
    gw::Gathered m_systemFound; // the system settings gathering finds (GRND-0073)
    gw::Manifest m_saved;       // what the saved file holds
    gw::CheckState m_carriedState = gw::CheckState::NotDone; // what its items' checks say
    std::atomic<QThread *> m_readOn = nullptr, m_checkedOn = nullptr; // where the file was read and checked
    std::atomic<QThread *> m_surveyedOn = nullptr, m_spaceOn = nullptr; // where drives and free space were read
    QString m_refused; // why the reader refuses the file, when it does
    std::atomic_bool m_holdRead = false; // the reader waits while set
    std::atomic_bool m_holdChecks = false, m_checksEnded = false; // the checks wait while set
    QString m_surveyProblem; // why the drives could not be listed, when set
    gw::CheckResults m_moreResults; // further check results the startup checks give
    QByteArray m_path; // PATH as the tests found it

    std::unique_ptr<gw::Wizard> make(const QString &language = QStringLiteral("en"),
                                     const gw::Catalogue *items = &catalogue,
                                     QList<gw::Job> jobs = {gw::Job::SetUp}, bool live = false)
    {
        const QString worker = m_dir.filePath(QStringLiteral("fake-worker"));
        if (!QFile::exists(worker)) {
            QFile f(worker);
            if (f.open(QIODevice::WriteOnly))
                f.write(kFakeWorker);
            f.close();
            f.setPermissions(f.permissions() | QFile::ExeOwner);
        }
        gw::WizardSetup setup;
        setup.catalogue = items;
        setup.runChecks = [this] {
            while (m_holdChecks)
                QThread::msleep(5);
            m_checksEnded = true;
            gw::CheckResults r;
            r.insert(QStringLiteral("update"), {gw::CheckState::NotDone, QStringLiteral("2 waiting")});
            r.insert(QStringLiteral("codecs"), {gw::CheckState::NotDone, {}});
            r.insert(QStringLiteral("hostname"), {gw::CheckState::NotDone, {}});
            r.insert(QStringLiteral("fonts"), {gw::CheckState::NotDone, {}});
            r.insert(QStringLiteral("firewall"), {gw::CheckState::NotDone, {}});
            r.insert(QStringLiteral("nvidia"), {gw::CheckState::NotDone, {}});
            r.insert(m_moreResults);
            return r;
        };
        setup.readSetup = [this](const QString &, QString *why, QStringList *) {
            m_readOn = QThread::currentThread();
            while (m_holdRead)
                QThread::msleep(5);
            if (!m_refused.isEmpty()) {
                *why = m_refused;
                return std::optional<gw::Manifest>();
            }
            return std::optional(m_saved);
        };
        setup.checkItems = [this](const QList<const gw::Item *> &items) {
            m_checkedOn = QThread::currentThread();
            gw::CheckResults r;
            for (const gw::Item *item : items)
                r.insert(item->id(), {m_carriedState, {}});
            return r;
        };
        setup.system.id = QStringLiteral("opensuse-tumbleweed");
        setup.language = language;
        setup.workerProgram = worker;
        setup.stateDir = m_dir.filePath(QStringLiteral("state"));
        setup.jobs = jobs;
        setup.liveSystem = live;
        setup.surveyDrives = [this] {
            m_surveyedOn = QThread::currentThread();
            gw::DriveSurvey survey = fakeSurvey();
            if (!m_surveyProblem.isEmpty()) {
                survey.drives.clear();
                survey.problem = m_surveyProblem;
            }
            return survey;
        };
        setup.gatherSetup = [this] {
            gw::Gathered found = m_systemFound;
            found.packages = {QStringLiteral("act")};
            found.settings = {{QStringLiteral("Dolphin"), {QStringLiteral(".config/dolphinrc")}, false, 300},
                              {QStringLiteral("SSH keys"), {QStringLiteral(".ssh")}, true, 20}};
            return found;
        };
        setup.folderSpace = [this](const QString &) {
            m_spaceOn = QThread::currentThread();
            return gw::FolderSpace{m_free, QStringLiteral("ext4")};
        };
        setup.surveyGithub = [this] { return m_github; };
        auto w = std::make_unique<gw::Wizard>(setup);
        w->show();
        return w;
    }
    // The prepare job, from the first page to the page after choosing drive.
    std::unique_ptr<gw::Wizard> pickDrive(const QString &path)
    {
        auto w = make(QStringLiteral("en"), &catalogue, {gw::Job::SetUp, gw::Job::PrepareDrive});
        w->chooseJob(gw::Job::PrepareDrive);
        w->next();
        // The drives are listed off the window's thread.
        if (!QTest::qWaitFor([&] { return w->currentPage()->findChild<QRadioButton *>(path) != nullptr; }))
            return nullptr;
        auto *pick = w->currentPage()->findChild<QRadioButton *>(path);
        pick->click();
        w->next();
        return w;
    }
    static QLabel *shownLabel(QWidget *page, const QString &name)
    {
        auto *label = page->findChild<QLabel *>(name);
        return label && !label->isHidden() ? label : nullptr;
    }
    // The setup job started from m_saved, on the saved setup page.
    std::unique_ptr<gw::Wizard> fromSaved(const gw::Catalogue *items = &restoring)
    {
        auto w = make(QStringLiteral("en"), items);
        if (!QTest::qWaitFor([&] { return w->checksDone(); }))
            return nullptr;
        auto *on = w->currentPage()->findChild<QCheckBox *>(QStringLiteral("fromSaved"));
        auto *file = w->currentPage()->findChild<QLineEdit *>(QStringLiteral("savedFile"));
        if (!on || !file)
            return nullptr;
        on->click();
        file->setText(m_dir.filePath(QStringLiteral("groundwork-setup-pc-2026-10-20.tar")));
        w->next();
        // The file is read off the window's thread; the page moves on once it is.
        return QTest::qWaitFor([&] { return w->currentPage()->title() == QLatin1String("Your saved setup"); })
                   ? std::move(w)
                   : nullptr;
    }
    static gw::ZypperSource source(const QString &alias, bool gpgcheck)
    {
        gw::ZypperSource s;
        s.alias = alias;
        s.name = alias;
        s.baseurl = QStringLiteral("https://download.opensuse.org/repositories/") + alias + QLatin1Char('/');
        s.gpgcheck = gpgcheck;
        return s;
    }
    static void goToRunPage(gw::Wizard &w)
    {
        for (int i = 0; i < 10 && w.currentPage() != w.runPage(); ++i)
            w.next();
    }

private slots:
    // A theme chosen here is saved; keep it out of the real config folder.
    void initTestCase()
    {
        qputenv("XDG_CONFIG_HOME", m_dir.filePath(QStringLiteral("config")).toUtf8());
        m_path = qgetenv("PATH");
    }

    void cleanup()
    {
        gw::loadLanguage(QStringLiteral("en"));
        m_free = 100 * kGiB;
        m_github = {};
        m_systemFound = {};
        m_saved = {};
        m_carriedState = gw::CheckState::NotDone;
        m_refused.clear();
        qunsetenv("FAKE_WORKER_LOG");
        qunsetenv("FAKE_STOP"); // a stop test that failed early leaves it set
        qunsetenv("FAKE_ASK");
        m_holdChecks = false;
        m_moreResults.clear();
        // A test that failed early leaves its PATH or theme behind.
        qputenv("PATH", m_path);
        if (gw::currentTheme() != QLatin1String(gw::kFollowDesktop) || qEnvironmentVariableIsSet("GROUNDWORK_THEME")) {
            gw::chooseTheme(QString::fromLatin1(gw::kFollowDesktop));
            qunsetenv("GROUNDWORK_THEME");
        }
    }

    // Qt has no words of its own for Afrikaans, so the Wizard labels its
    // own buttons (GRND-0033). None may keep Qt's English.
    void itsButtonsSpeakTheChosenLanguage()
    {
        QVERIFY(gw::loadLanguage(QStringLiteral("af")));
        auto w = make();
        const QList<std::pair<QWizard::WizardButton, QString>> qtEnglish{
            {QWizard::BackButton, QStringLiteral("< &Back")},
            {QWizard::NextButton, QStringLiteral("&Next >")},
            {QWizard::FinishButton, QStringLiteral("&Finish")},
            {QWizard::CancelButton, QStringLiteral("Cancel")}};
        for (const auto &[which, english] : qtEnglish)
            QVERIFY2(w->buttonText(which) != english, qPrintable(english));
    }

    // A translation no native speaker has checked is marked as a draft in
    // the language choice; English carries no mark (GRND-0041; docs/
    // design.md, Text). Afrikaans awaits its check.
    void theLanguageChoiceMarksDrafts()
    {
        auto w = make();
        auto *languages = w->page(0)->findChild<QComboBox *>();
        QVERIFY(languages);
        const int en = languages->findData(QStringLiteral("en"));
        const int af = languages->findData(QStringLiteral("af"));
        QVERIFY(en >= 0 && af >= 0);
        QCOMPARE(languages->itemText(en), QStringLiteral("English"));
        const QString name = QLocale(QStringLiteral("af")).nativeLanguageName();
        QVERIFY2(languages->itemText(af).contains(name) && languages->itemText(af) != name,
                 qPrintable(languages->itemText(af)));
    }

    // A language whose script no installed font covers is named in English
    // and cannot be chosen, so it never shows as empty boxes (GRND-0035).
    void aLanguageWithoutItsFontCannotBeChosen()
    {
        QVERIFY(gw::fontShowsLanguage(QStringLiteral("en")));
        QVERIFY(gw::fontShowsLanguage(QStringLiteral("af")));
        auto w = make();
        auto *languages = w->page(0)->findChild<QComboBox *>();
        auto *model = qobject_cast<QStandardItemModel *>(languages->model());
        QVERIFY(model);
        for (int i = 0; i < languages->count(); ++i) {
            const QString code = languages->itemData(i).toString();
            const bool shows = gw::fontShowsLanguage(code);
            QVERIFY2(model->item(i)->isEnabled() == shows, qPrintable(code));
            if (!shows)
                QVERIFY2(!languages->itemText(i).contains(QLocale(code).nativeLanguageName()), qPrintable(code));
        }
    }

    // In a draft language, the first page says so; in English it says nothing.
    void theFirstPageSaysWhenItsLanguageIsADraft()
    {
        {
            auto w = make();
            auto *notice = w->page(0)->findChild<QLabel *>(QStringLiteral("draftNotice"));
            QVERIFY(!notice || notice->isHidden());
        }
        QVERIFY(gw::loadLanguage(QStringLiteral("af")));
        auto w = make(QStringLiteral("af"));
        auto *notice = w->page(0)->findChild<QLabel *>(QStringLiteral("draftNotice"));
        QVERIFY(notice);
        QVERIFY(!notice->isHidden());
        QVERIFY(!notice->text().isEmpty());
    }

    void defaultsFollowTheSelectionRule()
    {
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        QVERIFY(w->row(QStringLiteral("codecs"))->isChecked());
        QVERIFY(w->row(QStringLiteral("update"))->isChecked()); // pulled by codecs
        QVERIFY(!w->row(QStringLiteral("hostname"))->isChecked());
        QVERIFY(!w->row(QStringLiteral("fonts"))->isChecked());
    }

    // The update is a preparation, always "not done"; "not done — No
    // updates were waiting" read as a contradiction (GRND-0051). Its row
    // says what it found, with no state word.
    void aPreparationRowSaysWhatItFoundWithoutAStateWord()
    {
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        QStringList texts;
        for (auto *label : w->row(QStringLiteral("update"))->findChildren<QLabel *>())
            texts << label->text();
        QVERIFY2(texts.contains(QStringLiteral("2 waiting")), qPrintable(texts.join(QLatin1Char('|'))));
        for (auto *label : w->row(QStringLiteral("codecs"))->findChildren<QLabel *>())
            texts << label->text();
        QVERIFY2(texts.contains(QStringLiteral("not done")), qPrintable(texts.join(QLatin1Char('|'))));
    }

    void switchingOffADependencySwitchesOffWhatNeedsIt()
    {
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        w->row(QStringLiteral("update"))->toggle()->click();
        QVERIFY(!w->row(QStringLiteral("codecs"))->isChecked());
        QVERIFY(w->row(QStringLiteral("codecs"))->reason().contains(QLatin1String("Title of update")));
    }

    // A note stays only while what it says is true (GRND-0047): switching
    // the needed item back on, or the row itself, clears it.
    void aSwitchedOffNoteGoesWhenItNoLongerHolds()
    {
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        auto *codecsRow = w->row(QStringLiteral("codecs"));
        w->row(QStringLiteral("update"))->toggle()->click();
        QVERIFY(!codecsRow->reason().isEmpty());
        w->row(QStringLiteral("update"))->toggle()->click();
        QVERIFY(!codecsRow->isChecked()); // design: switching on pulls only what it needs
        QVERIFY2(codecsRow->reason().isEmpty(), qPrintable(codecsRow->reason()));
    }

    void aSwitchedOffNoteGoesWhenItsRowIsSwitchedBackOn()
    {
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        auto *codecsRow = w->row(QStringLiteral("codecs"));
        w->row(QStringLiteral("update"))->toggle()->click();
        QVERIFY(!codecsRow->reason().isEmpty());
        codecsRow->toggle()->click(); // pulls the update back on
        QVERIFY(codecsRow->isChecked());
        QVERIFY2(codecsRow->reason().isEmpty(), qPrintable(codecsRow->reason()));
    }

    void aSwitchedOnNoteGoesWhenItNoLongerHolds()
    {
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        auto *updateRow = w->row(QStringLiteral("update"));
        updateRow->toggle()->click(); // everything off
        w->row(QStringLiteral("fonts"))->toggle()->click();
        QVERIFY(!updateRow->reason().isEmpty());
        w->row(QStringLiteral("fonts"))->toggle()->click();
        QVERIFY2(updateRow->reason().isEmpty(), qPrintable(updateRow->reason()));
    }

    // GRND-0081: switching on an item that includes a switched-on one
    // switches it off and says why, until the includer is switched off.
    void switchingOnAnIncluderSwitchesOffWhatItIncludesAndSaysWhy()
    {
        auto w = make(QStringLiteral("en"), &including);
        QTRY_VERIFY(w->checksDone());
        auto *parserRow = w->row(QStringLiteral("parser"));
        parserRow->toggle()->click();
        QVERIFY(parserRow->isChecked());
        w->row(QStringLiteral("terminal"))->toggle()->click();
        QVERIFY(!parserRow->isChecked());
        QVERIFY2(parserRow->reason().contains(QString(QChar(0x2068) + QStringLiteral("Title of terminal") + QChar(0x2069) + QStringLiteral(" includes it"))),
                 qPrintable(parserRow->reason()));
        w->row(QStringLiteral("terminal"))->toggle()->click();
        QVERIFY2(parserRow->reason().isEmpty(), qPrintable(parserRow->reason()));
    }

    // GRND-0082: while an item that offers another is switched on, the
    // other's row says so, whether or not it is on itself.
    void anItemOfferedByASwitchedOnOneSaysSo()
    {
        auto w = make(QStringLiteral("en"), &offering);
        QTRY_VERIFY(w->checksDone());
        auto *assistantRow = w->row(QStringLiteral("assistant"));
        QVERIFY2(assistantRow->reason().isEmpty(), qPrintable(assistantRow->reason()));
        w->row(QStringLiteral("host"))->toggle()->click();
        QCOMPARE(assistantRow->reason(), QChar(0x2068) + QStringLiteral("Title of host") + QChar(0x2069) + QStringLiteral(" offers this too."));
        assistantRow->toggle()->click();
        QVERIFY(assistantRow->isChecked());
        QCOMPARE(assistantRow->reason(), QChar(0x2068) + QStringLiteral("Title of host") + QChar(0x2069) + QStringLiteral(" offers this too."));
        w->row(QStringLiteral("host"))->toggle()->click();
        QVERIFY2(assistantRow->reason().isEmpty(), qPrintable(assistantRow->reason()));
    }

    void switchingOnAnInstallPullsTheUpdateAndSaysWhy()
    {
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        w->row(QStringLiteral("update"))->toggle()->click(); // everything off
        w->row(QStringLiteral("fonts"))->toggle()->click();
        QVERIFY(w->row(QStringLiteral("update"))->isChecked());
        QVERIFY(w->row(QStringLiteral("update"))->reason().contains(QLatin1String("Title of fonts")));
    }

    void applyIsUnavailableWithNothingSwitchedOn()
    {
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        w->row(QStringLiteral("update"))->toggle()->click(); // everything off
        for (int i = 0; i < 10 && !w->currentPage()->isCommitPage(); ++i)
            w->next();
        QVERIFY(w->currentPage()->isCommitPage());
        QVERIFY(!w->currentPage()->isComplete());
    }

    void runPageShowsTheWorkersProgress()
    {
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        QCOMPARE(w->workerArguments(),
                 QStringList({"--worker", "--lang", "en", "update", "codecs"}));
        goToRunPage(*w);
        QTRY_VERIFY(w->runPage()->isComplete());
        QVERIFY(w->runPage()->statusOf(QStringLiteral("codecs")).contains(QLatin1String("done")));
        QCOMPARE(w->runPage()->summary(), QStringLiteral("All done."));
    }

    // After a run, a button re-checks the system and goes back to the
    // first level page, so more can be picked without a restart (GRND-0105).
    void backToMyChoicesChecksAgainAndReturnsToTheLevels()
    {
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        goToRunPage(*w);
        QTRY_VERIFY(w->runPage()->isComplete());
        auto *back = w->runPage()->findChild<QPushButton *>(QStringLiteral("backToChoices"));
        QVERIFY(back && !back->isHidden());
        const QString firstLevel = w->page(w->pageIds().at(1))->title();

        // The run set codecs up, so the second check finds it done.
        m_moreResults = {{QStringLiteral("codecs"), {gw::CheckState::Done, {}}}};
        const auto reset = qScopeGuard([this] { m_moreResults.clear(); });
        back->click();
        QTRY_COMPARE(w->currentPage()->title(), firstLevel);
        QCOMPARE(w->results().value(QStringLiteral("codecs")).state, gw::CheckState::Done);
        QVERIFY(!w->selection().contains(QStringLiteral("codecs")));
        QCOMPARE(w->runPage()->summary(), QString());
        QCOMPARE(w->runPage()->statusOf(QStringLiteral("codecs")), QString());

        // A row switched on now runs, and the page shows only this run.
        w->row(QStringLiteral("hostname"))->toggle()->click();
        goToRunPage(*w);
        QTRY_VERIFY(w->runPage()->isComplete());
        QVERIFY(w->runPage()->statusOf(QStringLiteral("hostname")).contains(QLatin1String("done")));
        QCOMPARE(w->runPage()->statusOf(QStringLiteral("codecs")), QString());
        const QList<QLabel *> labels = w->runPage()->findChildren<QLabel *>();
        QCOMPARE(std::count_if(labels.cbegin(), labels.cend(),
                               [](const QLabel *l) { return l->property("title").isValid(); }),
                 w->runOrder().size()); // this run's rows alone
    }

    void offersOneUpOnlyWhenItIsInstalled()
    {
        // A fake oneup on PATH that leaves a mark when started.
        const QString bin = m_dir.filePath(QStringLiteral("oneup-bin"));
        QDir().mkpath(bin);
        const QString mark = m_dir.filePath(QStringLiteral("oneup-started"));
        QFile f(bin + QStringLiteral("/oneup"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("#!/bin/sh\ntouch '" + mark.toUtf8() + "'\n");
        f.close();
        QVERIFY(f.setPermissions(f.permissions() | QFile::ExeOwner));

        // No oneup: not /usr/bin, where OneUp installs it (GRND-0080).
        const QString empty = m_dir.filePath(QStringLiteral("empty-bin"));
        QDir().mkpath(empty);
        qputenv("PATH", empty.toUtf8());
        {
            auto w = make();
            QTRY_VERIFY(w->checksDone());
            goToRunPage(*w);
            QTRY_VERIFY(w->runPage()->isComplete());
            QVERIFY(w->runPage()->oneUpButton()->isHidden());
        }
        qputenv("PATH", bin.toUtf8() + ":/usr/bin:/bin");
        {
            auto w = make();
            QTRY_VERIFY(w->checksDone());
            goToRunPage(*w);
            QTRY_VERIFY(w->runPage()->isComplete());
            QVERIFY(!w->runPage()->oneUpButton()->isHidden());
            w->runPage()->oneUpButton()->click();
            QTRY_VERIFY(QFile::exists(mark));
        }
    }

    void aValueItemNeedsAValidValueAndPassesIt()
    {
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        gw::ItemRow *row = w->row(QStringLiteral("hostname"));
        QVERIFY(row->valueField());
        row->toggle()->click();
        row->valueField()->setText(QStringLiteral("bad name"));
        QVERIFY(!w->valuesValid());
        for (int i = 0; i < 10 && !w->currentPage()->isCommitPage(); ++i)
            w->next();
        QVERIFY(!w->currentPage()->isComplete()); // Apply unavailable
        row->valueField()->setText(QStringLiteral("lounge-pc"));
        QVERIFY(w->valuesValid());
        QVERIFY(w->currentPage()->isComplete());
        const QStringList args = w->workerArguments();
        QVERIFY(args.join(QLatin1Char(' ')).contains(QLatin1String("--set hostname=lounge-pc")));
        QVERIFY(w->row(QStringLiteral("codecs"))->valueField() == nullptr);
    }

    // GRND-0178: a folder-list row in the window hands its folders to the
    // Worker whole, as one --set value.
    void aFolderListRowPassesItsFoldersToTheWorker()
    {
        m_moreResults.insert(QStringLiteral("network-shares"), {gw::CheckState::NotDone, {}});
        auto w = make(QStringLiteral("en"), &withShares);
        QTRY_VERIFY(w->checksDone());
        gw::ItemRow *row = w->row(QStringLiteral("network-shares"));
        QVERIFY(row && row->folderList());
        if (!row->toggle()->isChecked())
            row->toggle()->click();
        row->folderList()->addFolder(QStringLiteral("/mnt/a b"));
        QVERIFY(w->valuesValid());
        const QStringList args = w->workerArguments();
        const qsizetype set = args.indexOf(QStringLiteral("--set"));
        QVERIFY2(set >= 0, qPrintable(args.join(QLatin1Char(' '))));
        QCOMPARE(args.value(set + 1), QStringLiteral(R"(network-shares=[{"path":"/mnt/a b","write":false}])"));
        QVERIFY(args.contains(QStringLiteral("network-shares")));
    }

    // A row taking a list of folders (GRND-0066, INV-12): nothing to apply
    // on a fresh row, a new folder starts look-only, and a row that opened
    // with folders can give up its last one. The file dialog is not opened.
    void aFolderListGivesItsValue()
    {
        const FakeFolderListItem shares(QStringLiteral("shares"), gw::Level::Configuration, false);
        const gw::CheckResult fresh{gw::CheckState::NotDone, {}};
        gw::ItemRow row(shares, fresh);
        QVERIFY(row.takesValue());
        QVERIFY(row.valueField() == nullptr);
        gw::FolderListField *list = row.folderList();
        QVERIFY(list);
        QCOMPARE(row.value(), QString());

        list->addFolder(QStringLiteral("/mnt/a b"));
        QCOMPARE(row.value(), QStringLiteral(R"([{"path":"/mnt/a b","write":false}])"));
        auto *write = list->findChild<gw::Switch *>();
        QVERIFY(write);
        QVERIFY(!write->isChecked());
        write->click();
        QCOMPARE(row.value(), QStringLiteral(R"([{"path":"/mnt/a b","write":true}])"));

        // Refused: not added, and why is shown.
        list->addFolder(QStringLiteral("/etc"));
        QCOMPARE(list->refusal(), QStringLiteral("Not that one."));
        QCOMPARE(row.value(), QStringLiteral(R"([{"path":"/mnt/a b","write":true}])"));
        list->addFolder(QStringLiteral("/mnt/a b"));
        QVERIFY(!list->refusal().isEmpty());

        const auto buttons = list->findChildren<QPushButton *>();
        for (QPushButton *button : buttons)
            if (button->text() == QLatin1String("Remove"))
                button->click();
        QCOMPARE(row.value(), QString()); // fresh, so still nothing to apply

        gw::CheckResult opened{gw::CheckState::Done, {}};
        opened.currentValue = QStringLiteral(R"([{"path":"/mnt/old","write":true}])");
        opened.heldFolders.insert(QStringLiteral("/mnt/theirs"), QStringLiteral("Theirs"));
        gw::ItemRow filled(shares, opened);
        QCOMPARE(filled.value(), opened.currentValue);
        filled.folderList()->addFolder(QStringLiteral("/mnt/theirs"));
        QVERIFY2(filled.folderList()->refusal().contains(QLatin1String("Theirs")),
                 qPrintable(filled.folderList()->refusal()));
        const auto oldButtons = filled.folderList()->findChildren<QPushButton *>();
        for (QPushButton *button : oldButtons)
            if (button->text() == QLatin1String("Remove"))
                button->click();
        QCOMPARE(filled.value(), QStringLiteral("[]"));
    }

    // Each row's choice is an on/off switch, not a tick box (GRND-0069):
    // the track fills with the theme's accent when on and empty when off,
    // grows with the font, toggles from the keyboard, and tells a screen
    // reader it is a checkable control named for the item.
    void eachRowIsAnOnOffSwitch()
    {
        gw::ItemRow row(codecs, {gw::CheckState::NotDone, {}});
        QCheckBox *toggle = row.toggle();
        QPalette palette = toggle->palette();
        const QColor accent(0x12, 0xc4, 0x5a);
        palette.setColor(QPalette::Highlight, accent);
        toggle->setPalette(palette);
        row.show();
        QVERIFY(QTest::qWaitForWindowExposed(&row));

        const auto accentPixels = [&] {
            const QImage image = toggle->grab().toImage();
            int count = 0;
            for (int y = 0; y < image.height(); ++y)
                for (int x = 0; x < image.width(); ++x)
                    count += QColor(image.pixel(x, y)) == accent;
            return count;
        };
        row.setChecked(false);
        QCOMPARE(accentPixels(), 0);
        row.setChecked(true);
        const int side = toggle->fontMetrics().height();
        const int onAtNormal = accentPixels();
        // A track wider than it is tall; a tick box of the same height
        // would hold at most side * side.
        QVERIFY2(onAtNormal > side * side, qPrintable(QStringLiteral("%1 <= %2").arg(onAtNormal).arg(side * side)));

        QFont large = row.font();
        large.setPointSizeF(large.pointSizeF() * 2);
        row.setFont(large);
        QVERIFY2(accentPixels() > 2 * onAtNormal, qPrintable(QString::number(accentPixels())));

        toggle->setFocus();
        QTest::keyClick(toggle, Qt::Key_Space);
        QVERIFY(!row.isChecked());

        QAccessibleInterface *accessible = QAccessible::queryAccessibleInterface(toggle);
        QVERIFY(accessible);
        QCOMPARE(accessible->role(), QAccessible::CheckBox);
        QVERIFY(accessible->state().checkable);
        QCOMPARE(accessible->text(QAccessible::Name), codecs.title());
    }

    // The release check's Essentials page showed two of its six rows until
    // the window was maximised (GRND-0049). It opens showing them all.
    void aLevelsRowsShowWithoutScrolling()
    {
        QList<FakeItem> six;
        for (int i = 0; i < 6; ++i)
            six.append(FakeItem(QStringLiteral("item%1").arg(i), gw::Level::Essentials, false));
        QList<const gw::Item *> items;
        for (const FakeItem &item : six)
            items.append(&item);
        const gw::Catalogue sixRows(items);
        auto w = make(QStringLiteral("en"), &sixRows);
        QTRY_VERIFY(w->checksDone());
        w->next();
        auto *scroll = w->currentPage()->findChild<QScrollArea *>();
        QVERIFY(scroll);
        QTRY_COMPARE(scroll->verticalScrollBar()->maximum(), 0);
    }

    // The window changed size at every step and, on Wayland, was seen to
    // close and reopen (user, 2026-10-30; GRND-0109). It keeps one size.
    void aStepKeepsTheWindowsSize()
    {
        QList<FakeItem> six;
        for (int i = 0; i < 6; ++i)
            six.append(FakeItem(QStringLiteral("item%1").arg(i), gw::Level::Essentials, false));
        QList<const gw::Item *> items;
        for (const FakeItem &item : six)
            items.append(&item);
        const gw::Catalogue sixRows(items);
        auto w = make(QStringLiteral("en"), &sixRows);
        QTRY_VERIFY(w->checksDone());
        const QSize opened = w->size();
        for (int step = 0; step < 3; ++step) {
            w->next();
            QCoreApplication::processEvents();
            QCOMPARE(w->size(), opened);
        }
    }

    // Opened at the welcome page's own width, the window was narrow, and
    // its rows wrapped until fitting them took the screen's whole height
    // (user, 2026-10-29). It opens wide: a hundred and fifty characters, or
    // two thirds of a smaller screen.
    void theWindowOpensWide()
    {
        auto w = make();
        const QRect screen = w->screen()->availableGeometry();
        const int wide = qMin(screen.width() * 2 / 3, w->fontMetrics().averageCharWidth() * 150);
        QVERIFY2(w->width() >= wide, qPrintable(QStringLiteral("%1 < %2").arg(w->width()).arg(wide)));
        QVERIFY(w->width() <= screen.width());
    }

    // With room to spare beside them, the rows ran down one long column
    // (user, 2026-10-30). A wide window shows them in two, in reading
    // order; a narrower one, as at a large font, goes back to one.
    void aWideWindowShowsRowsInTwoColumns()
    {
        QList<FakeItem> three;
        for (int i = 0; i < 3; ++i)
            three.append(FakeItem(QStringLiteral("item%1").arg(i), gw::Level::Essentials, false));
        QList<const gw::Item *> items;
        for (const FakeItem &item : three)
            items.append(&item);
        const gw::Catalogue threeRows(items);
        auto w = make(QStringLiteral("en"), &threeRows);
        QTRY_VERIFY(w->checksDone());
        w->next();
        const gw::ItemRow *first = w->row(QStringLiteral("item0"));
        const gw::ItemRow *second = w->row(QStringLiteral("item1"));
        const gw::ItemRow *third = w->row(QStringLiteral("item2"));

        w->resize(w->fontMetrics().averageCharWidth() * 150, w->height());
        QTRY_VERIFY(second->x() > first->x());
        QCOMPARE(second->y(), first->y());
        QCOMPARE(third->x(), first->x());
        QVERIFY(third->y() > first->y());

        w->resize(w->fontMetrics().averageCharWidth() * 100, w->height());
        QTRY_COMPARE(second->x(), first->x());
        QVERIFY(second->y() > first->y());
        QVERIFY(third->y() > second->y());
    }

    // Opened as tall as the screen allowed, the window was far taller than
    // wide on a large screen (user, 2026-10-30). It opens forty-eight lines
    // tall, or as tall as a smaller screen allows.
    void theWindowOpensNoTallerThanItNeeds()
    {
        auto w = make();
        const int lines = w->fontMetrics().lineSpacing() * 48;
        QVERIFY2(w->height() <= lines, qPrintable(QStringLiteral("%1 > %2").arg(w->height()).arg(lines)));
    }

    // The first page offers colours, following the desktop until one is
    // chosen; a choice paints the window, outlives a change of language
    // (GRND-0050), and is kept for the next run (GRND-0072).
    void theFirstPageOffersColoursThatOutliveALanguageChange()
    {
        auto w = make();
        auto *choice = w->page(0)->findChild<QComboBox *>(QStringLiteral("themes"));
        QVERIFY(choice);
        QCOMPARE(choice->currentData().toString(), QString::fromLatin1(gw::kFollowDesktop));
        choice->setCurrentIndex(choice->findData(QStringLiteral("high-contrast-dark")));
        QCOMPARE(QApplication::palette().color(QPalette::Window), QColor(Qt::black));
        QCOMPARE(qgetenv("GROUNDWORK_THEME"), QByteArray("high-contrast-dark"));

        auto rebuilt = make(QStringLiteral("af"));
        auto *again = rebuilt->page(0)->findChild<QComboBox *>(QStringLiteral("themes"));
        QCOMPARE(again->currentData().toString(), QStringLiteral("high-contrast-dark"));

        gw::applyTheme(QString::fromLatin1(gw::kFollowDesktop));
        qunsetenv("GROUNDWORK_THEME");
        gw::restoreTheme();
        QCOMPARE(gw::currentTheme(), QStringLiteral("high-contrast-dark"));
    }

    // The first page says Groundwork is not an openSUSE or SUSE product
    // (user request, 2026-10-16).
    void theFirstPageSaysItIsIndependent()
    {
        auto w = make();
        auto *disclaimer = w->page(0)->findChild<QLabel *>(QStringLiteral("disclaimer"));
        QVERIFY(disclaimer);
        QVERIFY(!disclaimer->isHidden());
        QVERIFY(disclaimer->text().contains(QLatin1String("not endorsed")));
    }

    // GRND-0077: one job built, so the first page shows no choice.
    void oneJobShowsNoChoice()
    {
        auto w = make();
        QVERIFY(!w->currentPage()->findChild<QWidget *>(QStringLiteral("jobs")));
        QCOMPARE(w->chosenJob(), gw::Job::SetUp);
        QTRY_VERIFY(w->checksDone());
        QVERIFY(w->button(QWizard::NextButton)->isEnabled());
    }

    // GRND-0077: with more than one job built, the first page offers each,
    // the first chosen.
    void severalJobsAreOfferedAsAChoice()
    {
        auto w = make(QStringLiteral("en"), &catalogue,
                      {gw::Job::SetUp, gw::Job::CarryOver, gw::Job::PrepareDrive});
        auto *jobs = w->currentPage()->findChild<QWidget *>(QStringLiteral("jobs"));
        QVERIFY(jobs);
        const auto choices = jobs->findChildren<QRadioButton *>();
        QCOMPARE(choices.size(), 3);
        QVERIFY(choices[0]->isChecked());
        QCOMPARE(w->chosenJob(), gw::Job::SetUp);
        choices[2]->setChecked(true);
        QCOMPARE(w->chosenJob(), gw::Job::PrepareDrive);
    }

    // GRND-0077: a live system keeps nothing, so it is offered only
    // preparing a drive; its checks never run.
    void aLiveSystemIsOfferedOnlyPreparingADrive()
    {
        auto w = make(QStringLiteral("en"), &catalogue,
                      {gw::Job::SetUp, gw::Job::CarryOver, gw::Job::PrepareDrive}, true);
        QCOMPARE(w->offeredJobs(), QList<gw::Job>{gw::Job::PrepareDrive});
        QVERIFY(!w->currentPage()->findChild<QWidget *>(QStringLiteral("jobs")));
        QTest::qWait(200);
        QVERIFY(!w->checksDone());
    }

    // GRND-0077: until preparing a drive is built, a live system is offered
    // nothing, and the first page says why.
    void aLiveSystemWithNothingBuiltSaysWhy()
    {
        auto w = make(QStringLiteral("en"), &catalogue, {gw::Job::SetUp}, true);
        QVERIFY(w->offeredJobs().isEmpty());
        QVERIFY(!w->chosenJob());
        bool said = false;
        for (auto *label : w->currentPage()->findChildren<QLabel *>())
            said = said || label->text().contains(QStringLiteral("live system"));
        QVERIFY(said);
        QVERIFY(!w->button(QWizard::NextButton)->isEnabled());
    }

    // The carry job, from the first page to what was gathered.
    std::unique_ptr<gw::Wizard> gathered()
    {
        auto w = make(QStringLiteral("en"), &catalogue, {gw::Job::SetUp, gw::Job::CarryOver});
        w->chooseJob(gw::Job::CarryOver);
        if (!QTest::qWaitFor([&] { return w->checksDone(); }))
            return nullptr;
        w->next();
        if (!QTest::qWaitFor([&] { return w->currentPage()->isComplete(); }))
            return nullptr;
        return w;
    }

    // GRND-0078, INV-2: a secret starts switched off; switched on, it says
    // the file will hold its passwords or keys.
    void aSecretStartsOffAndWarnsWhenSwitchedOn()
    {
        auto w = gathered();
        QVERIFY(w);
        auto *dolphin = w->currentPage()->findChild<QCheckBox *>(QStringLiteral("setting:Dolphin"));
        auto *ssh = w->currentPage()->findChild<QCheckBox *>(QStringLiteral("setting:SSH keys"));
        auto *warning = w->currentPage()->findChild<QLabel *>(QStringLiteral("secretWarning:SSH keys"));
        QVERIFY(dolphin && ssh && warning);
        QVERIFY(dolphin->isChecked());
        QVERIFY(!ssh->isChecked());
        QVERIFY(warning->isHidden());
        ssh->click();
        QVERIFY(!warning->isHidden());
        QVERIFY(warning->text().contains(QLatin1String("Anyone with the file can read them.")));
        QVERIFY(!w->currentPage()->findChild<QLabel *>(QStringLiteral("secretWarning:Dolphin")));
    }

    // GRND-0078, spec 4.5: Save writes what the switches keep to the
    // choices file, and the Worker is started with it.
    void saveWritesTheChoicesAndStartsTheWorker()
    {
        auto w = gathered();
        QVERIFY(w);
        w->next(); // the save page
        QTRY_VERIFY(w->currentPage()->isComplete()); // once the folder's room is known
        w->next(); // Save
        QCOMPARE(w->currentPage(), w->carryRunPage());
        QVERIFY(w->carryArguments().contains(QStringLiteral("--save-setup")));
        QFile file(w->carryChoice().choicesPath);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QJsonObject choices = QJsonDocument::fromJson(file.readAll()).object();
        QVERIFY(choices.value("output").toString().endsWith(QLatin1String(".tar")));
        const QJsonObject manifest = choices.value("manifest").toObject();
        QCOMPARE(manifest.value("format").toInt(), 1);
        QCOMPARE(manifest.value("packages").toArray(), QJsonArray{"act"});
        const QJsonArray settings = manifest.value("settings").toArray();
        QCOMPARE(settings.size(), 1); // the secret stayed off
        QCOMPARE(settings.first().toObject().value("name").toString(), QStringLiteral("Dolphin"));
    }

    // GRND-0073 spec 4.2: the rows, with a printer starting off and warning.
    void theSystemRowsStartAsTheSpecSays()
    {
        m_systemFound.firewallFound = true;
        m_systemFound.printers = {QStringLiteral("Office")};
        m_systemFound.mounts = {{QStringLiteral("UUID=1"), QStringLiteral("/mnt/Games"), QStringLiteral("ext4"), QStringLiteral("nofail")}};
        m_systemFound.shares = {{QStringLiteral("/mnt/Games/PC Games"), false}, {QStringLiteral("/mnt/Games/Music"), true}};
        m_systemFound.sharesNotCarried = {QStringLiteral("Private is not carried: it asks for a password.")};
        auto w = gathered();
        QVERIFY(w);
        QWizardPage *page = w->currentPage();
        auto *firewall = page->findChild<QCheckBox *>(QStringLiteral("system:firewall"));
        auto *printers = page->findChild<QCheckBox *>(QStringLiteral("system:printers"));
        auto *warning = page->findChild<QLabel *>(QStringLiteral("secretWarning:system:printers"));
        auto *mount = page->findChild<QCheckBox *>(QStringLiteral("mount:/mnt/Games"));
        auto *share = page->findChild<QCheckBox *>(QStringLiteral("share:/mnt/Games/Music"));
        QVERIFY(firewall && printers && warning && mount && share);
        QVERIFY(firewall->isChecked());
        QVERIFY(firewall->text().contains(QLatin1String("password")));
        QVERIFY(!printers->isChecked());
        QVERIFY(printers->text().contains(QLatin1String("Office")));
        QVERIFY(warning->isHidden());
        printers->click();
        QVERIFY(!warning->isHidden());
        QVERIFY(mount->isChecked());
        QVERIFY(mount->text().contains(QLatin1String("/mnt/Games")));
        QVERIFY(share->isChecked());
        bool named = false;
        for (const QCheckBox *row : page->findChildren<QCheckBox *>())
            named = named || (row->text().contains(QLatin1String("Private")) && !row->isEnabled());
        for (const QLabel *label : page->findChildren<QLabel *>())
            named = named || label->text().contains(QLatin1String("Private"));
        QVERIFY(named);
    }

    // GRND-0073 spec 4.5: what Save writes, and the room each root kind adds.
    void saveRecordsTheSystemKinds()
    {
        m_systemFound.firewallFound = true;
        m_systemFound.printers = {QStringLiteral("Office")};
        m_systemFound.mounts = {{QStringLiteral("UUID=1"), QStringLiteral("/mnt/Games"), QStringLiteral("ext4"), QStringLiteral("nofail")}};
        m_systemFound.shares = {{QStringLiteral("/mnt/Games/Music"), true}};
        auto w = gathered();
        QVERIFY(w);
        w->next(); // the save page
        QCOMPARE(w->carryChoice().systemKinds, QStringList{"firewall"}); // printers start off
        m_free = gw::kSystemPartAllowance / 2;
        w->back();
        w->next();
        QTRY_VERIFY(!w->currentPage()->findChild<QLabel *>(QStringLiteral("saveProblem"))->text().isEmpty());
        QVERIFY(!w->currentPage()->isComplete()); // the allowance does not fit
        m_free = 100 * kGiB;
        w->back();
        w->next();
        w->next(); // Save
        QFile file(w->carryChoice().choicesPath);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QJsonObject choices = QJsonDocument::fromJson(file.readAll()).object();
        QCOMPARE(choices.value("systemKinds").toArray(), QJsonArray{"firewall"});
        const QJsonObject manifest = choices.value("manifest").toObject();
        QCOMPARE(manifest.value("mounts").toArray().size(), 1);
        QCOMPARE(manifest.value("shares").toArray().first().toObject().value("path").toString(), QStringLiteral("/mnt/Games/Music"));
        QCOMPARE(manifest.value("shares").toArray().first().toObject().value("write").toBool(), true);
    }

    // GRND-0073 spec 4.6: rows for each kind, printers marked, and the shares
    // going to network-shares' own list, joined with what it holds.
    void aSavedSetupsSystemPartsBecomeRows()
    {
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.systemParts = {{QStringLiteral("Firewall"), {gw::kFirewallPart}, false, 10},
                               {QStringLiteral("Printers"), {gw::kPrintersPart}, true, 10}};
        m_saved.mounts = {{QStringLiteral("UUID=1"), QStringLiteral("/mnt/Games"), QStringLiteral("ext4"), QStringLiteral("nofail")},
                          {QStringLiteral("UUID=2"), QStringLiteral("/mnt/Other"), QStringLiteral("ext4"), QStringLiteral("nofail")}};
        m_saved.shares = {{QStringLiteral("/mnt/Games/Music"), true}, {QStringLiteral("/mnt/Games/Dropped"), false}};
        auto w = fromSaved(&withShares);
        QVERIFY(w);
        for (const QString &id : {gw::kCarriedFirewallId, gw::kCarriedPrintersId, gw::kCarriedMountsId}) {
            QVERIFY2(w->row(id), qPrintable(id));
            QVERIFY2(w->selection().contains(id), qPrintable(id)); // kept, so on
        }
        QVERIFY(w->selection().contains(QStringLiteral("firewall"))); // what the firewall part needs
        QWizardPage *page = w->currentPage();
        QVERIFY(page->findChild<QLabel *>(QStringLiteral("secretMark:Printers")));
        QVERIFY(w->savedSetup()->holdsSecrets());
        page->findChild<QCheckBox *>(gw::kCarriedMountsId + QStringLiteral("//mnt/Other"))->click();
        page->findChild<QCheckBox *>(QStringLiteral("network-shares//mnt/Games/Dropped"))->click();
        w->next();
        QVERIFY(w->selection().contains(QStringLiteral("network-shares")));
        const QString value = w->row(QStringLiteral("network-shares"))->value();
        QCOMPARE(gw::parseFolderList(value)->size(), 1);
        QCOMPARE(gw::parseFolderList(value)->first().path, QStringLiteral("/mnt/Games/Music"));
        QVERIFY(gw::parseFolderList(value)->first().write);
        goToRunPage(*w);
        QFile file(w->restoreChoicesPath());
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QJsonObject manifest = QJsonDocument::fromJson(file.readAll()).object().value("manifest").toObject();
        QCOMPARE(manifest.value("mounts").toArray().size(), 1);
        QCOMPARE(manifest.value("shares").toArray().size(), 1);
        QCOMPARE(manifest.value("settings").toArray().size(), 2); // the two parts' rows
    }

    // GRND-0126: a saved share switched off after going back leaves
    // network-shares' list, and forgetting the saved file takes its shares
    // with it.
    void savedSharesFollowTheirSwitches()
    {
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.shares = {{QStringLiteral("/mnt/Games/Music"), true}, {QStringLiteral("/mnt/Games/Dropped"), false}};
        auto w = fromSaved(&withShares);
        QVERIFY(w);
        QWizardPage *page = w->currentPage();
        auto listed = [&w] {
            QStringList paths;
            if (const auto folders = gw::parseFolderList(w->row(QStringLiteral("network-shares"))->value()))
                for (const gw::ListedFolder &folder : *folders)
                    paths << folder.path;
            return paths;
        };
        w->next();
        QCOMPARE(listed(), (QStringList{QStringLiteral("/mnt/Games/Music"), QStringLiteral("/mnt/Games/Dropped")}));
        w->back();
        QCOMPARE(w->currentPage(), page);
        page->findChild<QCheckBox *>(QStringLiteral("network-shares//mnt/Games/Dropped"))->click();
        w->next();
        QCOMPARE(listed(), QStringList{QStringLiteral("/mnt/Games/Music")});
        w->clearSavedSetup();
        QCOMPARE(listed(), QStringList{});
    }

    // GRND-0065: the job, from the first page to its Start page, read.
    std::unique_ptr<gw::Wizard> githubJob()
    {
        auto w = make(QStringLiteral("en"), &catalogue, {gw::Job::SetUp, gw::Job::GitHubProjects});
        w->chooseJob(gw::Job::GitHubProjects);
        w->next();
        if (!QTest::qWaitFor([&] { return w->currentPage()->isComplete(); }))
            return nullptr;
        return w;
    }
    static gw::GithubSurvey signedInSurvey()
    {
        gw::GithubSurvey survey;
        survey.signedIn = true;
        survey.account = QStringLiteral("someone");
        survey.repositories = {{QStringLiteral("someone/mine"), false, false, 1024},
                               {QStringLiteral("someone/secret"), true, false, 2048},
                               {QStringLiteral("someone/theirs"), false, true, 4096}};
        return survey;
    }
    static QString pageText(QWizardPage *page)
    {
        QStringList words;
        for (const QLabel *label : page->findChildren<QLabel *>())
            if (!label->isHidden())
                words << label->text();
        return words.join(QLatin1Char('\n'));
    }

    void aLiveSystemIsNotOfferedTheGithubJob()
    {
        auto w = make(QStringLiteral("en"), &catalogue, {gw::Job::GitHubProjects, gw::Job::PrepareDrive}, true);
        QCOMPARE(w->offeredJobs(), QList<gw::Job>{gw::Job::PrepareDrive});
    }

    // Spec 4.2: missing programs are named, and Next installs them.
    void aMissingProgramIsInstalledFirst()
    {
        m_github.missing = {QStringLiteral("gh")};
        auto w = githubJob();
        QVERIFY(w);
        QVERIFY2(pageText(w->currentPage()).contains(QLatin1String("gh")), qPrintable(pageText(w->currentPage())));
        m_github = signedInSurvey(); // once installed
        w->next();
        QCOMPARE(w->currentPage(), w->githubInstallPage());
        QCOMPARE(w->githubChoice().toolsArguments(), QStringList({"--worker", "--github-tools", "--lang", "en"}));
        // The fake Worker ends ok, so the sign-in is read again and it leads on.
        QTRY_VERIFY(w->currentPage()->isComplete());
        w->next();
        QVERIFY(pageText(w->currentPage()).contains(QLatin1String("someone")));
    }

    // GRND-0115: two missing programs are "them", not "it".
    void twoMissingProgramsAreThem()
    {
        m_github.missing = {QStringLiteral("git"), QStringLiteral("gh")};
        auto w = githubJob();
        QVERIFY(w);
        const QString text = pageText(w->currentPage());
        QVERIFY2(text.contains(QLatin1String("installs them")), qPrintable(text));
    }

    // Spec 4.2: nothing leads on from an install that failed.
    void aFailedInstallLeadsNowhere()
    {
        m_github.missing = {QStringLiteral("gh")};
        auto w = githubJob();
        QVERIFY(w);
        w->githubChoice().prefix = {QStringLiteral("--no-such-prefix")};
        w->githubChoice().program = QStringLiteral("/nonexistent/groundwork-worker");
        w->next();
        QTRY_VERIFY(!w->githubInstallPage()->isRunning());
        QTest::qWait(100);
        QVERIFY(!w->currentPage()->isComplete());
    }

    // GRND-0177: nor from one that ran and exited with an error.
    void anInstallExitingWithAnErrorLeadsNowhere()
    {
        m_github.missing = {QStringLiteral("gh")};
        auto w = githubJob();
        QVERIFY(w);
        w->githubChoice().program = QStringLiteral("/bin/sh");
        w->githubChoice().prefix = {QStringLiteral("-c"), QStringLiteral("exit 3")};
        m_github = signedInSurvey(); // a survey read after it would lead on
        w->next();
        QCOMPARE(w->currentPage(), w->githubInstallPage());
        QTRY_VERIFY(!w->githubInstallPage()->isRunning());
        QTest::qWait(100);
        QVERIFY(!w->currentPage()->isComplete());
    }

    // Spec 4.2: not signed in, the Sign in page comes next; signed in, it is
    // skipped.
    void onlyASignedOutComputerSignsIn()
    {
        auto w = githubJob();
        QVERIFY(w);
        w->next();
        QVERIFY(w->currentPage()->findChild<QPushButton *>(QStringLiteral("signIn")));

        m_github = signedInSurvey();
        auto signedIn = githubJob();
        QVERIFY(signedIn);
        signedIn->next();
        QVERIFY(!signedIn->currentPage()->findChild<QPushButton *>(QStringLiteral("signIn")));
        QVERIFY(pageText(signedIn->currentPage()).contains(QLatin1String("someone")));
    }

    // INV-2 on the page; the switch-all buttons; Next needs one on.
    void theProjectsPageStartsForksOff()
    {
        m_github = signedInSurvey();
        auto w = githubJob();
        QVERIFY(w);
        w->next();
        QWizardPage *page = w->currentPage();
        auto *mine = page->findChild<QCheckBox *>(QStringLiteral("repo:someone/mine"));
        auto *secret = page->findChild<QCheckBox *>(QStringLiteral("repo:someone/secret"));
        auto *theirs = page->findChild<QCheckBox *>(QStringLiteral("repo:someone/theirs"));
        QVERIFY(mine && secret && theirs);
        QVERIFY(mine->isChecked());
        QVERIFY(secret->isChecked());
        QVERIFY(!theirs->isChecked());
        QVERIFY(secret->text().contains(QLatin1String("Private")));
        QVERIFY(!mine->text().contains(QLatin1String("Private")));
        QVERIFY(page->isComplete());
        page->findChild<QPushButton *>(QStringLiteral("allOff"))->click();
        QVERIFY(!mine->isChecked() && !secret->isChecked());
        QVERIFY(!page->isComplete());
        page->findChild<QPushButton *>(QStringLiteral("allOn"))->click();
        QVERIFY(mine->isChecked() && secret->isChecked() && theirs->isChecked());
        QVERIFY(page->isComplete());
    }

    // Spec 6: a damaged list touches nothing; a full one says it may be cut.
    void theProjectsPageSaysWhatItCouldNotRead()
    {
        m_github = signedInSurvey();
        m_github.repositories.clear();
        m_github.listDamaged = true;
        auto damaged = githubJob();
        QVERIFY(damaged);
        damaged->next();
        QVERIFY(!damaged->currentPage()->isComplete());
        QVERIFY(pageText(damaged->currentPage()).contains(QLatin1String("read the list")));

        m_github.listDamaged = false;
        for (int i = 0; i < gw::kGithubListLimit; ++i)
            m_github.repositories.append({QStringLiteral("someone/p%1").arg(i), false, false, 1});
        auto full = githubJob();
        QVERIFY(full);
        full->next();
        QVERIFY(pageText(full->currentPage()).contains(QLatin1String("first 1000")));
    }

    // Spec 4.5: the folder page writes what is kept, and the copy starts.
    void theFolderPageWritesTheChoicesAndTheCopyStarts()
    {
        m_github = signedInSurvey();
        auto w = githubJob();
        QVERIFY(w);
        w->next();
        w->githubChoice().folder = m_dir.filePath(QStringLiteral("Projects"));
        w->next();
        QVERIFY(w->currentPage()->isComplete());
        QVERIFY2(pageText(w->currentPage()).contains(QLatin1String("about")), qPrintable(pageText(w->currentPage())));
        w->next();
        QCOMPARE(w->currentPage(), w->githubCopyPage());
        QCOMPARE(w->githubChoice().copyArguments(),
                 QStringList({"--worker", "--copy-github", w->githubChoice().choicesPath, "--lang", "en"}));
        QFile file(w->githubChoice().choicesPath);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QString why;
        const auto read = gw::readGithubChoices(file.readAll(), &why);
        QVERIFY2(read, qPrintable(why));
        QCOMPARE(read->folder, m_dir.filePath(QStringLiteral("Projects")));
        QCOMPARE(read->repos, QStringList({"someone/mine", "someone/secret"})); // the fork stayed off
    }

    // Spec 4.6: too little room warns and does not stop; an unusable folder stops.
    void theFolderPageWarnsOfRoomAndRefusesABadFolder()
    {
        m_github = signedInSurvey();
        m_free = 100;
        auto w = githubJob();
        QVERIFY(w);
        w->next();
        w->githubChoice().folder = m_dir.filePath(QStringLiteral("Projects"));
        w->next();
        QVERIFY(w->currentPage()->isComplete());
        QTRY_VERIFY(shownLabel(w->currentPage(), QStringLiteral("githubRoom")));
        w->back();
        w->githubChoice().folder = QStringLiteral("/usr/projects");
        w->next();
        QVERIFY(!w->currentPage()->isComplete());
        QVERIFY(shownLabel(w->currentPage(), QStringLiteral("githubFolderProblem")));
    }

    // Spec 4.2: the last page of a set-up run offers the job.
    void theLastPageOfARunOffersTheJob()
    {
        m_github = signedInSurvey();
        auto w = make(QStringLiteral("en"), &catalogue, {gw::Job::SetUp, gw::Job::GitHubProjects});
        QTRY_VERIFY(w->checksDone());
        goToRunPage(*w);
        QCOMPARE(w->currentPage(), w->runPage());
        auto *offer = w->runPage()->findChild<QPushButton *>(QStringLiteral("copyGithub"));
        QVERIFY(offer);
        QVERIFY(!offer->isVisible());
        QTRY_VERIFY(offer->isVisible());
        offer->click();
        QTRY_COMPARE(w->chosenJob(), gw::Job::GitHubProjects);
        QTRY_VERIFY(w->currentId() > 0 && w->currentPage()->isComplete());
        QCOMPARE(w->nextId() > 0, true);
        w->next();
        QVERIFY(pageText(w->currentPage()).contains(QLatin1String("someone")));
    }

    // Closing the window during a copy stops it between projects (INV-8's
    // other half), as on any run.
    void closingDuringACopyAsksItToStop()
    {
        m_github = signedInSurvey();
        auto w = githubJob();
        QVERIFY(w);
        const QString stop = gw::stopFilePath(m_dir.filePath(QStringLiteral("state")));
        QFile::remove(stop);
        qputenv("FAKE_STOP", stop.toUtf8());
        w->next();
        w->githubChoice().folder = m_dir.filePath(QStringLiteral("Projects"));
        w->next();
        w->next();
        QTRY_VERIFY(w->githubCopyPage()->isRunning());
        w->close();
        QVERIFY(QFile::exists(stop));
        QVERIFY(!w->isVisible());
        QTRY_VERIFY(!w->githubCopyPage()->isRunning());
        qunsetenv("FAKE_STOP");
    }

    // GRND-0078, INV-9 shown: Save waits for room, and says why.
    void saveWaitsForRoom()
    {
        m_free = 100; // bytes; cleanup() puts it back
        auto w = gathered();
        QVERIFY(w);
        w->next();
        QTRY_VERIFY(!w->currentPage()->findChild<QLabel *>(QStringLiteral("saveProblem"))->text().isEmpty());
        QVERIFY(!w->currentPage()->isComplete());
        QLabel *problem = shownLabel(w->currentPage(), QStringLiteral("saveProblem"));
        QVERIFY(problem);
        QVERIFY2(problem->text().contains(QLatin1String("Dolphin")), qPrintable(problem->text()));
    }

    // GRND-0076, INV-1 shown: a drive in use is listed, greyed, saying why.
    void aDriveInUseCannotBeChosen()
    {
        auto w = make(QStringLiteral("en"), &catalogue, {gw::Job::SetUp, gw::Job::PrepareDrive});
        w->chooseJob(gw::Job::PrepareDrive);
        w->next();
        QTRY_VERIFY(w->currentPage()->findChild<QRadioButton *>(QStringLiteral("/dev/nvme0n1")));
        auto *system = w->currentPage()->findChild<QRadioButton *>(QStringLiteral("/dev/nvme0n1"));
        QVERIFY(!system->isEnabled());
        bool said = false;
        for (auto *label : w->currentPage()->findChildren<QLabel *>())
            said = said || label->text().contains(QLatin1String("mounted at /"));
        QVERIFY(said);
        QVERIFY(!w->currentPage()->isComplete()); // nothing chosen yet
        w->currentPage()->findChild<QRadioButton *>(QStringLiteral("/dev/sdb"))->click();
        QVERIFY(w->currentPage()->isComplete());
    }

    // GRND-0076, spec 4.3: Windows on the drive brings its checklist first,
    // and Continue needs no switch; a blank drive goes straight to layouts.
    void windowsOnTheDriveShowsTheChecklistFirst()
    {
        auto w = pickDrive(QStringLiteral("/dev/sdc"));
        QVERIFY(w);
        QCOMPARE(w->currentPage()->objectName(), QStringLiteral("windowsChecklist"));
        QVERIFY(w->currentPage()->isComplete());
        QVERIFY(w->currentPage()->findChildren<QCheckBox *>().isEmpty());
        w->next();
        QVERIFY(w->currentPage()->findChild<QWidget *>(QStringLiteral("hibernate")));
        // Beside Windows is offered, in the free space.
        QVERIFY(w->currentPage()->findChild<QRadioButton *>(
            QStringLiteral("suggestion%1").arg(int(gw::Suggestion::Beside))));

        auto blank = pickDrive(QStringLiteral("/dev/sdb"));
        QVERIFY(blank);
        QVERIFY(blank->currentPage()->findChild<QWidget *>(QStringLiteral("hibernate")));
    }

    // The user, 2026-10-16: on a drive with Windows, the layout page starts
    // on the choice that keeps it; wiping it takes a deliberate click.
    void aDriveWithWindowsStartsBesideIt()
    {
        auto w = pickDrive(QStringLiteral("/dev/sdc"));
        QVERIFY(w);
        w->next(); // past Windows' checklist
        auto *beside = w->currentPage()->findChild<QRadioButton *>(
            QStringLiteral("suggestion%1").arg(int(gw::Suggestion::Beside)));
        QVERIFY(beside);
        QVERIFY(beside->isChecked());
    }

    // GRND-0084, the user 2026-10-16: when room to hibernate grows swap past
    // the free space beside Windows, the page chooses nothing, rather than
    // falling back to the whole drive, which erases Windows.
    void besideWindowsThatStopsFittingChoosesNothing()
    {
        auto w = pickDrive(QStringLiteral("/dev/sdd"));
        QVERIFY(w);
        w->next(); // past Windows' checklist
        QWizardPage *page = w->currentPage();
        const QString besideName = QStringLiteral("suggestion%1").arg(int(gw::Suggestion::Beside));
        QVERIFY(page->findChild<QRadioButton *>(besideName)->isChecked());
        auto *hibernate = page->findChild<QCheckBox *>(QStringLiteral("hibernate"));
        QVERIFY(!hibernate->isChecked());
        hibernate->click();
        QVERIFY(!page->findChild<QRadioButton *>(besideName)); // no longer fits
        for (auto *pick : page->findChildren<QRadioButton *>())
            QVERIFY2(!pick->isChecked(), qPrintable(pick->objectName()));
        QVERIFY(!page->isComplete());
        QVERIFY(hibernate->isEnabled()); // so the user can turn it back off

        hibernate->click();
        QVERIFY(page->findChild<QRadioButton *>(besideName));
        QVERIFY(!page->isComplete()); // still the user's pick
    }

    // GRND-0091: a list that failed says so, rather than asking for a drive
    // to be plugged in.
    void aFailedDriveListSaysSo()
    {
        m_surveyProblem = QStringLiteral("lsblk broke.");
        const auto reset = qScopeGuard([this] { m_surveyProblem.clear(); });
        auto w = make(QStringLiteral("en"), &catalogue, {gw::Job::SetUp, gw::Job::PrepareDrive});
        w->chooseJob(gw::Job::PrepareDrive);
        w->next();
        const auto labelSays = [&](const QString &text) {
            const QList<QLabel *> labels = w->currentPage()->findChildren<QLabel *>();
            return std::any_of(labels.cbegin(), labels.cend(), [&](QLabel *label) { return label->text().contains(text); });
        };
        QTRY_VERIFY(labelSays(m_surveyProblem)); // the drives are listed off the window's thread
        bool said = false, plugIn = false;
        for (auto *label : w->currentPage()->findChildren<QLabel *>()) {
            said = said || label->text().contains(m_surveyProblem);
            plugIn = plugIn || label->text().contains(QLatin1String("Plug one in"));
        }
        QVERIFY(said);
        QVERIFY(!plugIn);
    }

    // GRND-0076, INV-9 on the page: 8 GiB of swap is more than 5 % of a
    // 100 GiB stick, so the switch starts off and says its share; on a
    // 500 GiB disk it starts on.
    void roomToHibernateStartsByItsShare()
    {
        auto w = pickDrive(QStringLiteral("/dev/sdb"));
        QVERIFY(w);
        auto *hibernate = w->currentPage()->findChild<QCheckBox *>(QStringLiteral("hibernate"));
        QVERIFY(hibernate);
        QVERIFY(!hibernate->isChecked());
        QLabel *note = shownLabel(w->currentPage(), QStringLiteral("hibernateNote"));
        QVERIFY(note);
        QVERIFY2(note->text().contains(QLatin1String("GiB")) && note->text().contains(QLatin1String("%")),
                 qPrintable(note->text()));
        // GRND-0091: the note is for the switch while off for that reason.
        hibernate->click();
        QVERIFY(!shownLabel(w->currentPage(), QStringLiteral("hibernateNote")));
        hibernate->click();
        QVERIFY(shownLabel(w->currentPage(), QStringLiteral("hibernateNote")));

        auto big = pickDrive(QStringLiteral("/dev/sdc"));
        QVERIFY(big);
        big->next(); // past Windows' checklist
        QVERIFY(big->currentPage()->findChild<QCheckBox *>(QStringLiteral("hibernate"))->isChecked());
        QVERIFY(!shownLabel(big->currentPage(), QStringLiteral("hibernateNote")));
    }

    // GRND-0076's VM run: at the window's first size, the layout page
    // squeezed its wrapped text, overlapping the notes and cutting off the
    // last partition. Every page of the job shows each line at its full
    // height. A live system, as in the run: only this job's pages size the
    // window. The text is half as large again, as a larger desktop font
    // makes it.
    void thePreparePagesSqueezeNoText()
    {
        auto w = make(QStringLiteral("en"), &catalogue, {gw::Job::SetUp, gw::Job::PrepareDrive}, true);
        QFont large = w->font();
        large.setPointSizeF(large.pointSizeF() * 1.5);
        w->setFont(large);
        w->show();
        w->next();
        QTRY_VERIFY(w->currentPage()->findChild<QRadioButton *>(QStringLiteral("/dev/sdc"))); // listed off the window's thread
        w->currentPage()->findChild<QRadioButton *>(QStringLiteral("/dev/sdc"))->click();
        w->next();
        for (int page = 0; page < 3; ++page) { // Windows' checklist, the layout, confirm
            if (page == 1) // the layout with the most lines
                w->currentPage()->findChild<QRadioButton *>(
                                     QStringLiteral("suggestion%1").arg(int(gw::Suggestion::Beside)))
                    ->click();
            if (page == 2)
                QVERIFY(w->currentPage()->isCommitPage()); // read it, never apply it
            QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
            int checked = 0;
            for (QLabel *label : w->currentPage()->findChildren<QLabel *>()) {
                if (!label->isVisible() || !label->wordWrap())
                    continue;
                ++checked;
                QVERIFY2(label->height() >= label->heightForWidth(label->width()),
                         qPrintable(w->currentPage()->title() + QStringLiteral(": ") + label->text()));
            }
            QVERIFY(checked > 0);
            if (page < 2)
                w->next();
        }
    }

    // The pre-push gate, GRND-0076: a run page destroyed while its Worker's
    // output was still unread read that output during its own destruction,
    // after its rows were gone, and crashed.
    void aRunPageClosedWithOutputWaitingDoesNotCrash()
    {
        auto *page = new gw::RunPage;
        page->start(QStringLiteral("sh"),
                    {QStringLiteral("-c"), QStringLiteral("echo '@@STEP_BEGIN@@|a|1|1|a'; echo '@@HINT@@|a|b'; sleep 5")},
                    {{QStringLiteral("a"), QStringLiteral("A")}});
        QThread::msleep(300); // the lines wait in the pipe; no event reads them
        delete page;
    }

    // A Worker that cannot start ends the run, saying so; the page does not
    // wait for it. A second run says its own outcome, not the first one's.
    void aWorkerThatCannotStartEndsTheRun()
    {
        gw::RunPage page;
        QSignalSpy finished(&page, &gw::RunPage::runFinished);
        page.start(QStringLiteral("sh"), {QStringLiteral("-c"), QStringLiteral("echo '@@DONE@@|1|0|0'")}, {});
        QTRY_COMPARE(finished.size(), 1);
        QCOMPARE(page.summary(), gw::RunPage::tr("All done."));
        page.start(QStringLiteral("/nonexistent/groundwork-worker"), {}, {});
        QTRY_COMPARE(finished.size(), 2);
        QVERIFY(page.isComplete());
        QCOMPARE(page.summary(), gw::RunPage::tr("Groundwork stopped unexpectedly. The details below say why."));
    }

    // GRND-0157: a refused password no longer ends the run, so the end
    // says items were skipped for it rather than "All done."
    void aRefusedPasswordSaysItemsWereSkipped()
    {
        gw::RunPage page;
        QSignalSpy finished(&page, &gw::RunPage::runFinished);
        page.start(QStringLiteral("sh"),
                   {QStringLiteral("-c"), QStringLiteral("echo '@@AUTH@@|failed'; echo '@@DONE@@|1|0|0'")}, {});
        QTRY_COMPARE(finished.size(), 1);
        QCOMPARE(page.summary(), gw::RunPage::tr("Finished, but the password was not accepted, so the items that "
                                                 "need it were skipped. Run Groundwork again to do them."));
        page.start(QStringLiteral("sh"),
                   {QStringLiteral("-c"), QStringLiteral("echo '@@AUTH@@|failed'; echo '@@DONE@@|0|2|0'")}, {});
        QTRY_COMPARE(finished.size(), 2);
        QVERIFY(page.summary().contains(gw::RunPage::tr("%n other item(s) could not be completed.", nullptr, 2)));
        page.start(QStringLiteral("sh"), {QStringLiteral("-c"), QStringLiteral("echo '@@DONE@@|1|0|0'")}, {});
        QTRY_COMPARE(finished.size(), 3);
        QCOMPARE(page.summary(), gw::RunPage::tr("All done.")); // a later run starts afresh
    }

    // GRND-0122: a progress bar counts finished rows, and a large line
    // names the row now running; once the run ends, the line goes.
    void theRunPageShowsProgressAndWhatItIsDoing()
    {
        gw::RunPage page;
        QSignalSpy finished(&page, &gw::RunPage::runFinished);
        auto *bar = page.findChild<QProgressBar *>();
        auto *now = page.findChild<QLabel *>(QStringLiteral("nowDoing"));
        QVERIFY(bar && now);
        // Step b runs until the test has looked, then ends: no fixed wait.
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString go = dir.filePath(QStringLiteral("go"));
        page.start(QStringLiteral("sh"),
                   {QStringLiteral("-c"),
                    QStringLiteral("echo '@@STEP_BEGIN@@|a'; echo '@@STEP_END@@|a|ok'; echo '@@STEP_BEGIN@@|b'; "
                                   "echo '@@ACTION@@|b|Installing'; while [ ! -e \"$1\" ]; do sleep 0.05; done; "
                                   "echo '@@STEP_END@@|b|skip'; echo '@@DONE@@|1|0|0'"),
                    QStringLiteral("sh"), go},
                   {{QStringLiteral("a"), QStringLiteral("First")}, {QStringLiteral("b"), QStringLiteral("Second")}});
        QCOMPARE(bar->maximum(), 2);
        QTRY_COMPARE(now->text(), QStringLiteral("Second: Installing"));
        QCOMPARE(bar->value(), 1);
        QVERIFY(now->font().bold());
        QVERIFY(now->font().pointSizeF() > page.font().pointSizeF());
        QCOMPARE(now->textFormat(), Qt::PlainText);
        QVERIFY(QFile(go).open(QIODevice::WriteOnly));
        QTRY_COMPARE(finished.size(), 1);
        QCOMPARE(bar->value(), 2);
        QVERIFY(now->text().isEmpty());
        page.cleanupPage();
        QCOMPARE(bar->value(), 0);
    }

    // Audit 2026-10-29: a carried source's name comes from a saved file,
    // and Qt reads text with a tag in it as markup unless told otherwise.
    // No run page or row label reads its text as markup.
    void textFromASavedFileIsNeverMarkup()
    {
        // The labels holding a tag that show it as plain text.
        const auto plain = [](QWidget &widget) {
            int count = 0;
            for (QLabel *label : widget.findChildren<QLabel *>())
                count += label->text().contains(QLatin1String("<b>")) && label->textFormat() == Qt::PlainText;
            return count;
        };
        gw::RunPage page;
        QSignalSpy finished(&page, &gw::RunPage::runFinished);
        page.start(QStringLiteral("sh"),
                   {QStringLiteral("-c"),
                    QStringLiteral("echo '@@HINT@@|a|<b>h</b>'; echo '@@UNSUPPORTED@@|<b>u</b>'")},
                   {{QStringLiteral("a"), QStringLiteral("<b>a</b>")}});
        QTRY_COMPARE(finished.size(), 1);
        QCOMPARE(plain(page), 3); // the row, the hint and the summary

        class Marked : public FakeItem
        {
        public:
            using FakeItem::FakeItem;
            QString applySentence() const override { return QStringLiteral("<b>Does</b> it."); }
        };
        const Marked item(QStringLiteral("carried-source:x"), gw::Level::Configuration, false);
        gw::ItemRow row(item, {gw::CheckState::NotDone, QStringLiteral("<b>2</b>")});
        row.setReason(QStringLiteral("<b>why</b>"));
        QCOMPARE(plain(row), 3); // the state, the sentence and the reason
    }

    // GRND-0076's VM run, in Arabic: the drive's partition lines put their
    // bullets on the wrong side and showed "/dev/vda3" as "dev/vda3/". Each
    // line runs the window's way, and its path, filesystem and label keep
    // their own direction.
    void aDrivesLinesReadRightToLeft()
    {
        QApplication::setLayoutDirection(Qt::RightToLeft);
        auto w = pickDrive(QStringLiteral("/dev/sdc"));
        QVERIFY(w);
        QApplication::setLayoutDirection(Qt::LeftToRight);
        QVERIFY(w);
        w->back(); // the drive page, where the lines were read right to left
        bool seen = false;
        for (QLabel *label : w->currentPage()->findChildren<QLabel *>()) {
            if (!label->text().contains(QLatin1String("/dev/sdc1")))
                continue;
            seen = true;
            for (const QString &line : label->text().split(QLatin1Char('\n'))) {
                QVERIFY2(line.startsWith(QChar(0x200F)), qPrintable(line));
                if (line.contains(QLatin1String("/dev/sdc")))
                    QVERIFY2(line.contains(QRegularExpression(QStringLiteral(u"⁨/dev/sdc\\d*⁩"))),
                             qPrintable(line));
            }
        }
        QVERIFY(seen);
    }

    // GRND-0076, spec 4.3: a custom layout goes on only when it is valid.
    void aCustomLayoutMustBeValid()
    {
        auto w = pickDrive(QStringLiteral("/dev/sdb"));
        QVERIFY(w);
        w->currentPage()->findChild<QRadioButton *>(QStringLiteral("custom"))->click();
        auto *editor = w->currentPage()->findChild<gw::CustomLayoutEditor *>();
        QVERIFY(editor && !editor->isHidden());
        QVERIFY(w->currentPage()->isComplete()); // it starts as the whole-drive layout
        editor->removePartition(editor->count() - 1); // the system partition
        QVERIFY(!w->currentPage()->isComplete());
        QVERIFY(shownLabel(w->currentPage(), QStringLiteral("layoutProblem")));
        editor->addPartition({gw::Use::System, std::nullopt});
        QVERIFY(w->currentPage()->isComplete());
        QVERIFY(!shownLabel(w->currentPage(), QStringLiteral("layoutProblem")));
    }

    // GRND-0076, INV-2: Apply on the confirm page is unavailable until the
    // "I understand" switch is on. Then the layout file is written and the
    // Worker started with it.
    void applyWaitsForTheIUnderstandSwitch()
    {
        auto w = pickDrive(QStringLiteral("/dev/sdb"));
        QVERIFY(w);
        w->next();
        QVERIFY(w->currentPage()->isCommitPage());
        auto *understand = w->currentPage()->findChild<QCheckBox *>(QStringLiteral("understand"));
        QVERIFY(understand);
        QVERIFY(!understand->isChecked());
        QVERIFY(!w->currentPage()->isComplete());
        QVERIFY(!w->button(QWizard::CommitButton)->isEnabled());
        understand->click();
        QVERIFY(w->currentPage()->isComplete());
        QVERIFY(w->button(QWizard::CommitButton)->isEnabled());
        understand->click();
        QVERIFY(!w->button(QWizard::CommitButton)->isEnabled());
        understand->click();

        const QString layoutPath = m_dir.filePath(QStringLiteral("state/layout.json"));
        QFile::remove(layoutPath);
        w->button(QWizard::CommitButton)->click();
        QCOMPARE(w->currentPage(), w->prepareRunPage());
        QFile file(layoutPath);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QString why;
        const auto read = gw::readLayoutFile(file.readAll(), &why);
        QVERIFY2(read, qPrintable(why));
        QCOMPARE(read->drive.path, QStringLiteral("/dev/sdb"));
        QCOMPARE(read->drive.serial, QStringLiteral("B1"));
        QCOMPARE(w->prepareArguments(),
                 QStringList({"--worker", "--prepare-drive", layoutPath, "--lang", "en"}));
        QTRY_VERIFY(w->prepareRunPage()->isComplete());
    }

    void closingMidRunAsksTheWorkerToStopAndWaits()
    {
        const QString stop = m_dir.filePath(QStringLiteral("state/stop.request"));
        QFile::remove(stop);
        qputenv("FAKE_STOP", stop.toUtf8());
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        goToRunPage(*w);
        QTRY_VERIFY(w->runPage()->isRunning());
        w->close();
        QVERIFY(QFile::exists(stop));
        QVERIFY(!w->isVisible());
        QTRY_VERIFY(!w->runPage()->isRunning()); // the Worker finished its step and stopped
        qunsetenv("FAKE_STOP");
    }

    // Audit 2026-10-29: where the stop request cannot be written, the
    // Worker is never told, so the window stays and says the run goes on.
    void aStopThatCannotBeAskedKeepsTheWindowSayingSo()
    {
        if (::getuid() == 0)
            QSKIP("root writes into a folder it cannot write to");
        const QString state = m_dir.filePath(QStringLiteral("state"));
        const QString release = m_dir.filePath(QStringLiteral("release-the-fake-worker"));
        QFile::remove(QDir(state).filePath(QStringLiteral("stop.request")));
        QFile::remove(release);
        QVERIFY(QDir().mkpath(state));
        qputenv("FAKE_STOP", release.toUtf8());
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        goToRunPage(*w);
        QTRY_VERIFY(w->runPage()->isRunning());
        QFile::setPermissions(state, QFile::ReadOwner | QFile::ExeOwner);
        w->close();
        QFile::setPermissions(state, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        QVERIFY(!QFile::exists(QDir(state).filePath(QStringLiteral("stop.request"))));
        QVERIFY(w->isVisible());
        auto *told = w->findChild<QMessageBox *>();
        QVERIFY(told && told->isVisible());
        QFile done(release);
        QVERIFY(done.open(QIODevice::WriteOnly));
        QTRY_VERIFY(!w->runPage()->isRunning());
        qunsetenv("FAKE_STOP");
    }

    // GRND-0079, INV-1: a held-off item kept in the file waits too (GRND-0119).
    void aKeptHeldOffItemWaits()
    {
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.items = {QStringLiteral("disk-scheduler")};
        m_moreResults = {{QStringLiteral("disk-scheduler"), {gw::CheckState::NotDone, {}}}};
        auto w = fromSaved(&restoringHeldOff);
        QVERIFY(w);
        w->next();
        QVERIFY(!w->selection().contains(QStringLiteral("disk-scheduler")));
        QCOMPARE(w->row(QStringLiteral("disk-scheduler"))->reason(), QStringLiteral("You had this before."));
    }

    // GRND-0079, INV-1: a kept item not done starts switched on on leaving
    // the saved setup page; one that accepts a licence waits, noted.
    void keptItemsStartOnButALicenceWaits()
    {
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.items = {QStringLiteral("firewall"), QStringLiteral("nvidia"), QStringLiteral("gone-item")};
        auto w = fromSaved();
        QVERIFY(w);
        QVERIFY(!w->selection().contains(QStringLiteral("firewall")));
        bool named = false;
        for (auto *label : w->currentPage()->findChildren<QLabel *>())
            named = named || (label->text().startsWith(QLatin1String("Not offered by this version: "))
                              && label->text().contains(QLatin1String("gone-item")));
        QVERIFY(named);
        w->next();
        QVERIFY(w->selection().contains(QStringLiteral("firewall")));
        QVERIFY(!w->selection().contains(QStringLiteral("nvidia")));
        QCOMPARE(w->row(QStringLiteral("nvidia"))->reason(), QStringLiteral("You had this before."));
    }

    // Audit 2026-10-29: a saved setup switched off after its page is
    // forgotten whole: the kept items it switched on, what its programs
    // pulled in, and its notes. What the user switched on stays.
    void aSavedSetupSwitchedOffLeavesNoneOfItsChoices()
    {
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.items = {QStringLiteral("firewall"), QStringLiteral("nvidia")};
        m_saved.packages = {QStringLiteral("act")};
        auto w = fromSaved();
        QVERIFY(w);
        w->next();
        QVERIFY(w->selection().contains(QStringLiteral("firewall")));
        QVERIFY(w->selection().contains(QStringLiteral("update")));
        w->userToggled(QStringLiteral("nvidia"), true); // the user's own say, needing update
        w->back();
        w->back();
        QCOMPARE(w->currentId(), 0);
        w->currentPage()->findChild<QCheckBox *>(QStringLiteral("fromSaved"))->click();
        w->next();
        QVERIFY(!w->savedSetup());
        QVERIFY(!w->selection().contains(QStringLiteral("firewall")));
        QVERIFY(!w->selection().contains(QStringLiteral("carried-packages")));
        QVERIFY(w->selection().contains(QStringLiteral("nvidia")));
        QVERIFY(w->selection().contains(QStringLiteral("update"))); // nvidia still needs it
    }

    // The same, with nothing of the user's own: what the programs pulled in
    // goes too, and so does the note on the item awaiting the user's say.
    void aSavedSetupSwitchedOffTakesWhatItPulledIn()
    {
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.items = {QStringLiteral("nvidia")};
        m_saved.packages = {QStringLiteral("act")};
        auto w = fromSaved();
        QVERIFY(w);
        w->next();
        QVERIFY(w->selection().contains(QStringLiteral("update")));
        QCOMPARE(w->row(QStringLiteral("nvidia"))->reason(), QStringLiteral("You had this before."));
        w->back();
        w->back();
        w->currentPage()->findChild<QCheckBox *>(QStringLiteral("fromSaved"))->click();
        w->next();
        QVERIFY(!w->savedSetup());
        QVERIFY(!w->selection().contains(QStringLiteral("update")));
        QVERIFY(w->row(QStringLiteral("nvidia"))->reason().isEmpty());
    }

    // GRND-0098: what a kept item switched off, by including it, comes
    // back on when the saved setup is switched off.
    void aSavedSetupSwitchedOffRestoresWhatItsItemsIncluded()
    {
        m_moreResults = {{QStringLiteral("parser"), {gw::CheckState::NotDone, {}}},
                         {QStringLiteral("terminal"), {gw::CheckState::NotDone, {}}}};
        const auto reset = qScopeGuard([this] { m_moreResults.clear(); });
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.items = {QStringLiteral("terminal")};
        auto w = fromSaved(&restoringIncluding);
        QVERIFY(w);
        if (!w->selection().contains(QStringLiteral("parser")))
            w->row(QStringLiteral("parser"))->toggle()->click();
        QVERIFY(w->selection().contains(QStringLiteral("parser")));
        w->next();
        QVERIFY(w->selection().contains(QStringLiteral("terminal")));
        QVERIFY(!w->selection().contains(QStringLiteral("parser")));
        w->back();
        w->back();
        w->currentPage()->findChild<QCheckBox *>(QStringLiteral("fromSaved"))->click();
        w->next();
        QVERIFY(!w->savedSetup());
        QVERIFY(!w->selection().contains(QStringLiteral("terminal")));
        QVERIFY(w->selection().contains(QStringLiteral("parser")));
        QVERIFY2(w->row(QStringLiteral("parser"))->reason().isEmpty(), qPrintable(w->row(QStringLiteral("parser"))->reason()));
    }

    // And what a carried row the user switched on pulled in goes with it.
    void aSavedSetupSwitchedOffTakesWhatItsRowsPulledIn()
    {
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.packages = {QStringLiteral("act")};
        m_carriedState = gw::CheckState::Done; // so its row starts off
        auto w = fromSaved();
        QVERIFY(w);
        QVERIFY(!w->selection().contains(QStringLiteral("update")));
        w->userToggled(QStringLiteral("carried-packages"), true);
        QVERIFY(w->selection().contains(QStringLiteral("update")));
        w->back();
        w->currentPage()->findChild<QCheckBox *>(QStringLiteral("fromSaved"))->click();
        w->next();
        QVERIFY(!w->savedSetup());
        QVERIFY(!w->selection().contains(QStringLiteral("update")));
    }

    // GRND-0111: a choice that stays, with nothing left to install, does
    // not hold on to the update the saved setup pulled in. With something
    // to install it does: aSavedSetupSwitchedOffLeavesNoneOfItsChoices.
    void aSavedSetupSwitchedOffTakesAnUpdateNothingStillNeeds()
    {
        gw::CheckResult nothingLeft;
        nothingLeft.state = gw::CheckState::NotDone;
        nothingLeft.nothingToInstall = true;
        m_moreResults = {{QStringLiteral("nvidia"), nothingLeft}};
        const auto reset = qScopeGuard([this] { m_moreResults.clear(); });
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.packages = {QStringLiteral("act")};
        m_carriedState = gw::CheckState::NotDone;
        auto w = fromSaved();
        QVERIFY(w);
        w->next();
        QVERIFY(w->selection().contains(QStringLiteral("update")));
        w->userToggled(QStringLiteral("nvidia"), true);
        w->back();
        w->back();
        w->currentPage()->findChild<QCheckBox *>(QStringLiteral("fromSaved"))->click();
        w->next();
        QVERIFY(!w->savedSetup());
        QVERIFY(w->selection().contains(QStringLiteral("nvidia")));
        QVERIFY(!w->selection().contains(QStringLiteral("update")));
    }

    // GRND-0105: after a run from a saved setup, going back to the choices
    // forgets that setup, so its rows and choices do not come round again.
    void backToMyChoicesForgetsTheSavedSetup()
    {
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.items = {QStringLiteral("firewall")};
        m_saved.packages = {QStringLiteral("act")};
        m_carriedState = gw::CheckState::NotDone;
        auto w = fromSaved();
        QVERIFY(w);
        w->next();
        const QString firstLevel = w->currentPage()->title();
        QVERIFY(w->selection().contains(QStringLiteral("firewall")));
        QVERIFY(w->row(QStringLiteral("carried-packages")));
        goToRunPage(*w);
        QTRY_VERIFY(w->runPage()->isComplete());
        auto *back = w->runPage()->findChild<QPushButton *>(QStringLiteral("backToChoices"));
        QVERIFY(back && !back->isHidden());
        back->click();
        QTRY_COMPARE(w->currentPage()->title(), firstLevel);
        QVERIFY(!w->savedSetup());
        QVERIFY(!w->row(QStringLiteral("carried-packages")));
        QVERIFY(!w->selection().contains(QStringLiteral("carried-packages")));
        QVERIFY(!w->selection().contains(QStringLiteral("firewall")));
        QVERIFY(!w->runOrder().contains(QStringLiteral("carried-packages")));
    }

    // Audit 2026-10-29: reading a saved file runs tar over it, and its
    // checks compare an archive that may be gigabytes on a stick. Both run
    // off the window's thread, as the startup checks do, so the window
    // keeps answering; the page moves on once they are done.
    void aSavedFileIsReadOffTheWindowsThread()
    {
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.packages = {QStringLiteral("act")};
        m_readOn = nullptr;
        m_checkedOn = nullptr;
        auto w = fromSaved();
        QVERIFY(w);
        QVERIFY(m_readOn.load() && m_readOn.load() != QThread::currentThread());
        QVERIFY(m_checkedOn.load() && m_checkedOn.load() != QThread::currentThread());
    }

    // GRND-0206: lsblk can wait on a slow drive, so the drives are listed
    // off the window's thread.
    void drivesAreListedOffTheWindowsThread()
    {
        m_surveyedOn = nullptr;
        auto w = make(QStringLiteral("en"), &catalogue, {gw::Job::SetUp, gw::Job::PrepareDrive});
        w->chooseJob(gw::Job::PrepareDrive);
        w->next();
        QTRY_VERIFY(w->currentPage()->findChild<QRadioButton *>(QStringLiteral("/dev/sdb")));
        QVERIFY(m_surveyedOn.load() && m_surveyedOn.load() != QThread::currentThread());
    }

    // GRND-0205: df and findmnt can wait on a slow drive, so the save page
    // asks for free space off the window's thread.
    void theSavePageAsksForRoomOffTheWindowsThread()
    {
        auto w = gathered();
        QVERIFY(w);
        m_spaceOn = nullptr;
        w->next();
        QTRY_VERIFY(m_spaceOn.load());
        QVERIFY(m_spaceOn.load() != QThread::currentThread());
        QTRY_VERIFY(w->currentPage()->isComplete());
    }

    // GRND-0207: the same on the GitHub job's folder page.
    void theProjectsFolderPageAsksForRoomOffTheWindowsThread()
    {
        m_github = signedInSurvey();
        auto w = githubJob();
        QVERIFY(w);
        w->next();
        w->githubChoice().folder = m_dir.filePath(QStringLiteral("Projects"));
        m_spaceOn = nullptr;
        w->next();
        QTRY_VERIFY(m_spaceOn.load());
        QVERIFY(m_spaceOn.load() != QThread::currentThread());
        QTRY_VERIFY(w->currentPage()->isComplete());
    }

    // While the file is read, the page stays and its Next waits.
    void nextWaitsWhileTheFileIsRead()
    {
        m_holdRead = true;
        const auto release = qScopeGuard([this] { m_holdRead = false; });
        auto w = make(QStringLiteral("en"), &restoring);
        QTRY_VERIFY(w->checksDone());
        w->currentPage()->findChild<QCheckBox *>(QStringLiteral("fromSaved"))->click();
        w->currentPage()->findChild<QLineEdit *>(QStringLiteral("savedFile"))->setText(QStringLiteral("x.tar"));
        w->next();
        QCOMPARE(w->currentId(), 0);
        QVERIFY(!w->currentPage()->isComplete());
        m_holdRead = false;
        QTRY_COMPARE(w->currentPage()->title(), QStringLiteral("Your saved setup"));
    }

    // GRND-0079 spec 4.1: a refused file keeps the page, saying why, once
    // the read off the window's thread ends.
    void aRefusedFileKeepsThePageSayingWhy()
    {
        m_refused = QStringLiteral("Not a saved setup.");
        auto w = make(QStringLiteral("en"), &restoring);
        QTRY_VERIFY(w->checksDone());
        w->currentPage()->findChild<QCheckBox *>(QStringLiteral("fromSaved"))->click();
        w->currentPage()->findChild<QLineEdit *>(QStringLiteral("savedFile"))->setText(QStringLiteral("x.tar"));
        w->next();
        QTRY_VERIFY(shownLabel(w->currentPage(), QStringLiteral("savedProblem")));
        QCOMPARE(shownLabel(w->currentPage(), QStringLiteral("savedProblem"))->text(), m_refused);
        QCOMPARE(w->currentId(), 0);
        QVERIFY(!w->savedSetup());
        QVERIFY(w->currentPage()->isComplete());
    }

    // GRND-0079's VM run, in Arabic and Hebrew: "26 Oct 2026 05:46:39"
    // showed as "Oct 2026 05:46:39 26", its day apart from the rest. The
    // date keeps its own direction, as the file's name does.
    // GRND-0090: a created time with no offset, from a hand-made file, is
    // read as UTC, as this program's own writer means it. Red only where
    // local time is not UTC.
    void aSavedTimeWithNoOffsetIsUtc()
    {
        m_saved.created = QStringLiteral("2026-10-26T05:46:39");
        // Away from UTC, so reading the time as local would show another hour.
        const QByteArray oldTz = qgetenv("TZ");
        const auto restoreTz = qScopeGuard([&] {
            oldTz.isNull() ? qunsetenv("TZ") : qputenv("TZ", oldTz);
            tzset();
        });
        qputenv("TZ", "Asia/Tokyo");
        tzset();
        auto w = fromSaved();
        QVERIFY(w);
        const QString date = QLocale().toString(
            QDateTime::fromString(m_saved.created + QLatin1Char('Z'), Qt::ISODate).toLocalTime(), QLocale::ShortFormat);
        bool seen = false;
        for (auto *label : w->currentPage()->findChildren<QLabel *>()) {
            if (!label->text().startsWith(QLatin1String("File: ")))
                continue;
            seen = true;
            QVERIFY2(label->text().endsWith(QChar(0x2068) + date + QChar(0x2069)), qPrintable(label->text()));
        }
        QVERIFY(seen);
    }

    // GRND-0090: the program's end waits for the checks, which read the
    // static catalogue, so its destructors never run under them.
    void theChecksAreWaitedForAtTheEnd()
    {
        m_holdChecks = true;
        m_checksEnded = false;
        auto w = make();
        std::thread release([this] {
            QThread::msleep(200);
            m_holdChecks = false;
        });
        QVERIFY(QMetaObject::invokeMethod(QCoreApplication::instance(), "aboutToQuit", Qt::DirectConnection));
        const bool ended = m_checksEnded;
        release.join();
        QVERIFY(ended);
    }

    // GRND-0090: the state folder, which holds the user's choices and
    // logs, is the user's alone.
    void theStateFolderIsTheUsersAlone()
    {
        const QString dir = m_dir.filePath(QStringLiteral("state-alone"));
        QVERIFY(gw::makeStateDir(dir));
        QCOMPARE(QFileInfo(dir).permissions() & ~(QFile::ReadUser | QFile::WriteUser | QFile::ExeUser),
                 QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        QVERIFY(QFile::setPermissions(dir, QFileInfo(dir).permissions() | QFile::ReadOther));
        QVERIFY(gw::makeStateDir(dir)); // a folder made before is narrowed too
        QVERIFY(!(QFileInfo(dir).permissions() & (QFile::ReadGroup | QFile::ReadOther | QFile::ExeOther)));
    }

    // GRND-0090: a second copy of the window is told one is open, so two
    // never share the choices and stop files.
    void aSecondCopyFindsTheFirst()
    {
        const QString dir = m_dir.filePath(QStringLiteral("state-lock"));
        QVERIFY(gw::makeStateDir(dir));
        QLockFile first(gw::wizardLockPath(dir));
        QLockFile second(gw::wizardLockPath(dir));
        QVERIFY(!gw::anotherCopyHolds(first));
        QVERIFY(gw::anotherCopyHolds(second));
        first.unlock();
        QVERIFY(!gw::anotherCopyHolds(second));
    }

    // GRND-0090: a name with an ampersand shows it, and makes no shortcut.
    void aSwitchShowsAnAmpersandAsWritten()
    {
        gw::Switch on(QStringLiteral("Bits &Pieces"));
        QCOMPARE(on.label(), QStringLiteral("Bits &Pieces"));
        QVERIFY(QKeySequence::mnemonic(on.text()).isEmpty());
    }

    // GRND-0090: with USER unset, the usual folder is never /run/media
    // itself or another account's media folder.
    void theUsualFolderIgnoresAMissingUser()
    {
        const bool hadUser = qEnvironmentVariableIsSet("USER");
        const QByteArray user = qgetenv("USER");
        qunsetenv("USER");
        const QString folder = gw::usualSetupFolder();
        if (hadUser) // else USER stays unset, not set to nothing
            qputenv("USER", user);
        QVERIFY2(folder == QDir::homePath() || folder.startsWith(QStringLiteral("/run/media/") + user + QLatin1Char('/')),
                 qPrintable(folder));
    }

    void theSavedDateKeepsItsOwnDirection()
    {
        m_saved.created = QStringLiteral("2026-10-26T05:46:39Z");
        auto w = fromSaved();
        QVERIFY(w);
        const QString date =
            QLocale().toString(QDateTime::fromString(m_saved.created, Qt::ISODate).toLocalTime(), QLocale::ShortFormat);
        bool seen = false;
        for (auto *label : w->currentPage()->findChildren<QLabel *>()) {
            if (!label->text().startsWith(QLatin1String("File: ")))
                continue;
            seen = true;
            QVERIFY2(label->text().endsWith(QChar(0x2068) + date + QChar(0x2069)), qPrintable(label->text()));
        }
        QVERIFY(seen);
    }

    // GRND-0079, INV-8: a source with signatures unchecked, or from a file
    // saved on another system, starts switched off, saying why; programs
    // start on, with the update they need.
    void aDoubtfulSourceStartsOffSayingWhy()
    {
        m_saved.systemId = QStringLiteral("opensuse-leap");
        m_saved.packages = {QStringLiteral("act")};
        m_saved.zypperSources = {source(QStringLiteral("unsigned"), false), source(QStringLiteral("games"), true)};
        auto w = fromSaved();
        QVERIFY(w);
        QVERIFY(!w->selection().contains(QStringLiteral("carried-source:unsigned")));
        QVERIFY(!w->selection().contains(QStringLiteral("carried-source:games")));
        QVERIFY(w->row(QStringLiteral("carried-source:unsigned"))->reason().contains(QLatin1String("signatures")));
        QVERIFY(w->row(QStringLiteral("carried-source:games"))->reason().contains(QLatin1String("different system")));
        QVERIFY(w->selection().contains(QStringLiteral("carried-packages")));
        QVERIFY(w->selection().contains(QStringLiteral("update")));
        auto *act = w->currentPage()->findChild<QCheckBox *>(QStringLiteral("carried-packages/\u2068act\u2069"));
        QVERIFY(act && act->isChecked());
    }

    // GRND-0088, INV-11: a Flathub app saved just for the user offers
    // "For everyone on this computer", off; switched on, the choices hold
    // it system-wide. No other app offers it.
    void aFlathubUserAppOffersEveryone()
    {
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.flatpaks = {{QStringLiteral("org.kde.kate"), QStringLiteral("flathub"), QStringLiteral("user")},
                            {QStringLiteral("org.kde.krita"), QStringLiteral("kdeapps"), QStringLiteral("user")},
                            {QStringLiteral("com.spotify.Client"), QStringLiteral("flathub"), QStringLiteral("system")}};
        auto w = fromSaved();
        QVERIFY(w);
        auto everyone = [&](const char *app) {
            return w->currentPage()->findChild<QCheckBox *>(QStringLiteral("everyone:") + QLatin1String(app));
        };
        QVERIFY(everyone("org.kde.kate") && !everyone("org.kde.kate")->isChecked());
        QVERIFY(everyone("org.kde.kate")->text().contains(QLatin1String("For everyone on this computer")));
        QVERIFY(!everyone("org.kde.krita"));
        QVERIFY(!everyone("com.spotify.Client"));
        everyone("org.kde.kate")->click();
        goToRunPage(*w);
        QFile choices(w->restoreChoicesPath());
        QVERIFY(choices.open(QIODevice::ReadOnly));
        const QJsonArray kept =
            QJsonDocument::fromJson(choices.readAll()).object().value("manifest").toObject().value("flatpaks").toArray();
        QCOMPARE(kept.size(), 3);
        for (const QJsonValue &app : kept) {
            const QString id = app.toObject().value("app").toString();
            QCOMPARE(app.toObject().value("installation").toString(),
                     id == QLatin1String("org.kde.krita") ? QStringLiteral("user") : QStringLiteral("system"));
        }
    }

    // GRND-0079, INV-9: after a run from a file holding secrets, nothing is
    // removed or deleted until a button is pressed.
    void secretsAreRemovedOrTheFileDeletedOnlyWhenPressed()
    {
        const QString log = m_dir.filePath(QStringLiteral("worker-calls"));
        QFile::remove(log);
        qputenv("FAKE_WORKER_LOG", log.toUtf8());
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.settings = {{QStringLiteral("SSH keys"), {QStringLiteral(".ssh")}, true, 20}};
        auto w = fromSaved();
        QVERIFY(w);
        QVERIFY(w->currentPage()->findChild<QLabel *>(QStringLiteral("secretMark:SSH keys")));
        goToRunPage(*w);
        QVERIFY(QTest::qWaitFor([&] { return w->runPage()->isComplete(); }));
        auto calls = [&] {
            QFile f(log);
            return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts)
                                               : QStringList();
        };
        QCOMPARE(calls().size(), 1);
        QVERIFY(calls().first().contains(QLatin1String("--setup-choices")));
        QFile choices(w->restoreChoicesPath());
        QVERIFY(choices.open(QIODevice::ReadOnly));
        QVERIFY(QJsonDocument::fromJson(choices.readAll()).object().value("manifest").toObject().contains("settings"));

        auto *offer = w->runPage()->findChild<QWidget *>(QStringLiteral("secretsOffer"));
        QVERIFY(offer && !offer->isHidden());
        w->runPage()->findChild<QPushButton *>(QStringLiteral("deleteSetupFile"))->click();
        auto *confirm = w->runPage()->findChild<QPushButton *>(QStringLiteral("confirmDelete"));
        QVERIFY(confirm && !confirm->isHidden());
        QTest::qWait(300); // a Worker started by the press would have run by now
        QVERIFY(!w->runPage()->isRunning());
        QCOMPARE(calls().size(), 1); // asked once more first
        w->runPage()->findChild<QPushButton *>(QStringLiteral("removeSecrets"))->click();
        QVERIFY(QTest::qWaitFor([&] { return calls().size() == 2 && w->runPage()->isComplete(); }));
        QVERIFY(calls().last().contains(QLatin1String("--remove-secrets")));
        QVERIFY(offer->isHidden());
    }

    // GRND-0079: confirming the deletion runs it.
    void deletingTheFileRunsOnceConfirmed()
    {
        const QString log = m_dir.filePath(QStringLiteral("worker-calls"));
        QFile::remove(log);
        qputenv("FAKE_WORKER_LOG", log.toUtf8());
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.settings = {{QStringLiteral("SSH keys"), {QStringLiteral(".ssh")}, true, 20}};
        auto w = fromSaved();
        QVERIFY(w);
        goToRunPage(*w);
        QVERIFY(QTest::qWaitFor([&] { return w->runPage()->isComplete(); }));
        w->runPage()->findChild<QPushButton *>(QStringLiteral("deleteSetupFile"))->click();
        w->runPage()->findChild<QPushButton *>(QStringLiteral("confirmDelete"))->click();
        QFile f(log);
        QVERIFY(QTest::qWaitFor([&] {
            return w->runPage()->isComplete() && f.open(QIODevice::ReadOnly)
                   && QString::fromUtf8(f.readAll()).contains(QLatin1String("--delete-setup-file"));
        }));
    }
    // A file's first line, trimmed, or empty.
    static QString firstLine(const QString &path)
    {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readLine()).trimmed() : QString();
    }
    // A run from a saved file holding secrets, ended, with the offer shown.
    std::unique_ptr<gw::Wizard> ranFromSecrets()
    {
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.settings = {{QStringLiteral("SSH keys"), {QStringLiteral(".ssh")}, true, 20}};
        auto w = fromSaved();
        if (!w)
            return nullptr;
        goToRunPage(*w);
        return QTest::qWaitFor([&] { return w->runPage()->isComplete(); }) ? std::move(w) : nullptr;
    }

    // GRND-0145: closed while the password is asked, the window refuses it,
    // so sudo gives up rather than waiting on a window no one can see.
    void closingWhileThePasswordIsAskedRefusesIt()
    {
        const QString socketFile = m_dir.filePath(QStringLiteral("askpass-socket"));
        const QString release = m_dir.filePath(QStringLiteral("release-the-asking-worker"));
        QFile::remove(socketFile);
        QFile::remove(release);
        qputenv("FAKE_ASK", socketFile.toUtf8());
        qputenv("FAKE_STOP", release.toUtf8()); // the Worker waits on sudo, which waits on the password
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        goToRunPage(*w);
        QString socket;
        QTRY_VERIFY(!(socket = firstLine(socketFile)).isEmpty());
        std::atomic_int asked = -1;
        QByteArray typed;
        std::unique_ptr<QThread> asker(
            QThread::create([&] { asked = int(gw::askWindow(socket, QStringLiteral("Password:"), &typed)); }));
        const auto end = qScopeGuard([&] {
            QFile done(release);
            (void)done.open(QIODevice::WriteOnly);
            w.reset();
            asker->wait();
        });
        asker->start();
        QTRY_VERIFY(w->runPage()->findChild<QDialog *>());
        w->close();
        QVERIFY(!w->isVisible());
        QTRY_COMPARE(asked.load(), int(gw::Asked::Cancelled));
    }

    // GRND-0146: a delete question left open is gone when a second saved
    // file's run ends, so "Yes" cannot delete a file it did not name.
    void aSecondSavedFileIsNotAskedAboutWithTheFirstsName()
    {
        auto w = ranFromSecrets();
        QVERIFY(w);
        w->runPage()->findChild<QPushButton *>(QStringLiteral("deleteSetupFile"))->click();
        auto *yes = w->runPage()->findChild<QPushButton *>(QStringLiteral("confirmDelete"));
        QVERIFY(yes->isVisibleTo(w->runPage()));
        w->runPage()->findChild<QPushButton *>(QStringLiteral("backToChoices"))->click();
        QTRY_VERIFY(w->currentPage() != w->runPage() && w->checksDone());
        while (w->currentId() != 0)
            w->back();
        w->currentPage()->findChild<QLineEdit *>(QStringLiteral("savedFile"))
            ->setText(m_dir.filePath(QStringLiteral("groundwork-setup-laptop-2026-10-21.tar")));
        w->next();
        QTRY_COMPARE(w->currentPage()->title(), QStringLiteral("Your saved setup"));
        goToRunPage(*w);
        QTRY_VERIFY(w->runPage()->isComplete());
        QVERIFY(w->runPage()->findChild<QWidget *>(QStringLiteral("secretsOffer"))->isVisibleTo(w->runPage()));
        QVERIFY(!yes->isVisibleTo(w->runPage()));
    }

    // GRND-0147: after "Back to my choices", Back skips the saved setup
    // page it forgot, whose rows are no longer the Wizard's.
    void backSkipsAForgottenSavedSetupPage()
    {
        auto w = ranFromSecrets();
        QVERIFY(w);
        w->runPage()->findChild<QPushButton *>(QStringLiteral("backToChoices"))->click();
        QTRY_VERIFY(w->currentPage() != w->runPage() && w->checksDone());
        w->back();
        QVERIFY2(w->currentPage()->title() != QLatin1String("Your saved setup"), "back on the forgotten page");
        QCOMPARE(w->currentId(), 0);
    }

    // GRND-0148: "Back to my choices" forgets the saved file at once, so
    // what acts on it goes too, before the checks end.
    void backToChoicesTakesTheSecretsOfferAtOnce()
    {
        auto w = ranFromSecrets();
        QVERIFY(w);
        auto *offer = w->runPage()->findChild<QWidget *>(QStringLiteral("secretsOffer"));
        QVERIFY(offer->isVisibleTo(w->runPage()));
        m_holdChecks = true;
        w->runPage()->findChild<QPushButton *>(QStringLiteral("backToChoices"))->click();
        QVERIFY(!offer->isVisibleTo(w->runPage()));
        m_holdChecks = false;
        QTRY_VERIFY(w->currentPage() != w->runPage());
    }

    // GRND-0163: while secrets are removed, nothing else can be started.
    void removingSecretsHidesTheOtherButtons()
    {
        auto w = ranFromSecrets();
        QVERIFY(w);
        auto *back = w->runPage()->findChild<QPushButton *>(QStringLiteral("backToChoices"));
        QVERIFY(back->isVisibleTo(w->runPage()));
        const QString release = m_dir.filePath(QStringLiteral("release-the-remover"));
        QFile::remove(release);
        qputenv("FAKE_STOP", release.toUtf8());
        w->runPage()->findChild<QPushButton *>(QStringLiteral("removeSecrets"))->click();
        QTRY_VERIFY(w->runPage()->isRunning());
        const bool hidden = !back->isVisibleTo(w->runPage());
        QFile done(release);
        QVERIFY(done.open(QIODevice::WriteOnly));
        QTRY_VERIFY(!w->runPage()->isRunning());
        QVERIFY(hidden);
        QVERIFY(back->isVisibleTo(w->runPage())); // back once the removal ends
    }

    // GRND-0164: the GitHub button pressed while "Back to my choices"
    // checks leaves the user in the GitHub job when the checks end.
    void aPendingBackToChoicesLeavesTheGithubJobAlone()
    {
        m_github = signedInSurvey();
        auto w = make(QStringLiteral("en"), &catalogue, {gw::Job::SetUp, gw::Job::GitHubProjects});
        QTRY_VERIFY(w->checksDone());
        goToRunPage(*w);
        QTRY_VERIFY(w->runPage()->isComplete());
        auto *github = w->runPage()->findChild<QPushButton *>(QStringLiteral("copyGithub"));
        QTRY_VERIFY(github->isVisible());
        m_holdChecks = true;
        w->runPage()->findChild<QPushButton *>(QStringLiteral("backToChoices"))->click();
        const bool githubHidden = !github->isVisibleTo(w->runPage());
        github->click();
        QTRY_VERIFY(w->chosenJob() == gw::Job::GitHubProjects && w->currentId() > 0);
        m_holdChecks = false;
        QTRY_VERIFY(w->checksDone());
        QTest::qWait(300); // both checks have ended
        QVERIFY2(w->currentId() != 0, "thrown back to the first page");
        QVERIFY(githubHidden);
    }

    // GRND-0162: the checks run again after the GitHub job starts, so the
    // set-up job waits for them, as at the start.
    void aRecheckHoldsTheSetupJobUntilItEnds()
    {
        m_github = signedInSurvey();
        auto w = make(QStringLiteral("en"), &catalogue, {gw::Job::SetUp, gw::Job::GitHubProjects});
        QTRY_VERIFY(w->checksDone());
        goToRunPage(*w);
        QTRY_VERIFY(w->runPage()->isComplete());
        auto *github = w->runPage()->findChild<QPushButton *>(QStringLiteral("copyGithub"));
        QTRY_VERIFY(github->isVisible());
        m_holdChecks = true;
        github->click();
        QTRY_VERIFY(w->chosenJob() == gw::Job::GitHubProjects && w->currentId() > 0);
        while (w->currentId() != 0)
            w->back();
        w->currentPage()->findChild<QWidget *>(QStringLiteral("jobs"))->findChildren<QRadioButton *>().first()->click();
        QCOMPARE(w->chosenJob(), gw::Job::SetUp);
        QVERIFY(!w->currentPage()->isComplete());
        m_holdChecks = false;
        QTRY_VERIFY(w->currentPage()->isComplete());
    }

    // GRND-0149: a long run scrolls rather than growing past the screen.
    void aLongRunScrolls()
    {
        gw::RunPage page;
        QList<QPair<QString, QString>> titles;
        for (int i = 0; i < 200; ++i)
            titles.append({QString::number(i), QStringLiteral("Step %1").arg(i)});
        page.start(QStringLiteral("true"), {}, titles);
        const int lines = page.fontMetrics().lineSpacing() * 40;
        QVERIFY2(page.minimumSizeHint().height() < lines,
                 qPrintable(QStringLiteral("%1 >= %2").arg(page.minimumSizeHint().height()).arg(lines)));
        QTRY_VERIFY(!page.isRunning());
    }

    // GRND-0150: a long list of changes scrolls on "Ready to apply".
    void aLongReviewListScrolls()
    {
        QList<FakeItem> sixty;
        for (int i = 0; i < 60; ++i)
            sixty.append(FakeItem(QStringLiteral("item%1").arg(i), gw::Level::Essentials, false));
        QList<const gw::Item *> items;
        for (const FakeItem &item : sixty)
            items.append(&item);
        const gw::Catalogue sixtyRows(items);
        auto w = make(QStringLiteral("en"), &sixtyRows);
        QTRY_VERIFY(w->checksDone());
        for (const FakeItem &item : sixty) {
            if (!w->selection().contains(item.id()))
                w->row(item.id())->toggle()->click();
        }
        QCOMPARE(w->runOrder().size(), 60);
        for (int i = 0; i < 10 && w->currentPage()->title() != QLatin1String("Ready to apply"); ++i)
            w->next();
        QCOMPARE(w->currentPage()->title(), QStringLiteral("Ready to apply"));
        const int lines = w->fontMetrics().lineSpacing() * 30;
        QVERIFY2(w->currentPage()->minimumSizeHint().height() < lines,
                 qPrintable(QStringLiteral("%1 >= %2").arg(w->currentPage()->minimumSizeHint().height()).arg(lines)));
    }

    // GRND-0165: with large text the first page scrolls rather than squeezing.
    void theFirstPageScrollsWithLargeText()
    {
        const QFont usual = QApplication::font();
        const auto restore = qScopeGuard([&] { QApplication::setFont(usual); });
        QFont large = usual;
        large.setPointSizeF(usual.pointSizeF() * 3);
        QApplication::setFont(large);
        auto w = make();
        const int half = w->screen()->availableGeometry().height() / 2;
        QVERIFY2(w->page(0)->minimumSizeHint().height() < half,
                 qPrintable(QStringLiteral("%1 >= %2").arg(w->page(0)->minimumSizeHint().height()).arg(half)));
    }

    // GRND-0166: a window whose pages ask for more than the screen, as with
    // large text, still opens within it.
    void theWindowOpensWithinTheScreen()
    {
        const QRect screen(0, 0, 1280, 720);
        const QSize size = gw::openingSize({3000, 2000}, screen, QFontMetrics(QApplication::font()), 30);
        QVERIFY2(size.width() <= 1280, qPrintable(QString::number(size.width())));
        QVERIFY2(size.height() <= 690, qPrintable(QString::number(size.height())));
    }
    // GRND-0219 (V-073): a refusal is about the last Add; removing a line
    // clears it.
    void removingALineClearsTheRefusal()
    {
        gw::ItemRow row(shares, {gw::CheckState::NotDone, {}});
        gw::FolderListField *list = row.folderList();
        QVERIFY(list);
        list->addFolder(QStringLiteral("/mnt/a"));
        list->addFolder(QStringLiteral("/etc"));
        QVERIFY(!list->refusal().isEmpty());
        const auto buttons = list->findChildren<QPushButton *>();
        for (QPushButton *button : buttons)
            if (button->text() == QLatin1String("Remove"))
                button->click();
        QCOMPARE(list->refusal(), QString());
    }

    // GRND-0220 (V-207): the window's list stops at the folder limit, and its
    // Add button goes grey.
    void theFolderListStopsAtItsLimit()
    {
        gw::ItemRow row(shares, {gw::CheckState::NotDone, {}});
        gw::FolderListField *list = row.folderList();
        QVERIFY(list);
        for (int i = 0; i < gw::kMaxListedFolders; ++i)
            QVERIFY(list->addFolder(QStringLiteral("/mnt/f%1").arg(i)));
        QVERIFY(!list->addFolder(QStringLiteral("/mnt/more")));
        // GRND-0219 (V-071): it says why.
        QVERIFY(list->refusal().contains(QString::number(gw::kMaxListedFolders)));
        QVERIFY(!row.value().contains(QLatin1String("/mnt/more")));
        const auto buttons = list->findChildren<QPushButton *>();
        const auto add = std::find_if(buttons.cbegin(), buttons.cend(),
                                      [](const QPushButton *b) { return b->text() != QLatin1String("Remove"); });
        QVERIFY(add != buttons.cend());
        QVERIFY(!(*add)->isEnabled());
    }

    // GRND-0219 (V-071): a saved file's share that does not fit on the list
    // is named, not dropped silently.
    void aSavedShareThatDoesNotFitIsNamed()
    {
        m_saved.systemId = QStringLiteral("opensuse-tumbleweed");
        m_saved.shares = {{QStringLiteral("/mnt/Games/Fits"), false}, {QStringLiteral("/mnt/Games/Over"), false}};
        auto w = fromSaved(&withShares);
        QVERIFY(w);
        gw::ItemRow *row = w->row(QStringLiteral("network-shares"));
        QVERIFY(row && row->folderList());
        for (int i = 1; i < gw::kMaxListedFolders; ++i)
            QVERIFY(row->folderList()->addFolder(QStringLiteral("/mnt/f%1").arg(i)));
        w->next();
        auto *notAdded = row->findChild<QLabel *>(QStringLiteral("notAdded"));
        QVERIFY(notAdded);
        QVERIFY(!notAdded->isHidden());
        QVERIFY2(notAdded->text().contains(QStringLiteral("/mnt/Games/Over")), qPrintable(notAdded->text()));
        QVERIFY(!notAdded->text().contains(QStringLiteral("/mnt/Games/Fits")));
    }

    // GRND-0219 (V-064): a size the box cannot show, BIOS boot's 8 MiB, is
    // kept exact until the user types another.
    void aBiosBootPartitionKeepsItsSize()
    {
        gw::CustomLayoutEditor editor;
        editor.setPartitions({{gw::Use::BiosBoot, 8 * gw::kMiB}, {gw::Use::System, std::nullopt}});
        QCOMPARE(editor.partitions().first().size, std::optional<qint64>(8 * gw::kMiB));
        auto *size = editor.findChild<QDoubleSpinBox *>();
        QVERIFY(size);
        size->setValue(2.0);
        QCOMPARE(editor.partitions().first().size, std::optional<qint64>(2 * gw::kGiB));
    }

    // GRND-0219 (V-069, V-070): a path in the BitLocker reminder and in the
    // layout's write error keeps its own direction in right-to-left text.
    void preparePagePathsKeepTheirDirection()
    {
        gw::PrepareChoice choice;
        gw::Drive drive;
        drive.path = QStringLiteral("/dev/sda");
        gw::Partition locked;
        locked.path = QStringLiteral("/dev/sda3");
        locked.size = gw::kGiB;
        locked.fstype = QStringLiteral("BitLocker");
        drive.partitions = {locked};
        choice.drive = drive;
        choice.layoutPath = QStringLiteral("/proc/groundwork-no-such/layout.json");
        auto shows = [](const QWidget &page, const QString &text) {
            const auto labels = page.findChildren<QLabel *>();
            return std::any_of(labels.cbegin(), labels.cend(), [&](const QLabel *l) { return l->text().contains(text); });
        };
        gw::WindowsPage windows(&choice);
        windows.initializePage();
        QVERIFY(shows(windows, gw::isolated(QStringLiteral("/dev/sda3"))));
        gw::ConfirmPage confirm(&choice);
        QVERIFY(!confirm.validatePage());
        QVERIFY(shows(confirm, gw::isolated(choice.layoutPath)));
    }

    // GRND-0220 (V-205): an account with no projects says so.
    void theProjectsPageSaysWhenThereAreNone()
    {
        m_github = signedInSurvey();
        m_github.repositories.clear();
        auto w = githubJob();
        QVERIFY(w);
        w->next();
        QVERIFY2(pageText(w->currentPage()).contains(QLatin1String("owns no projects")), qPrintable(pageText(w->currentPage())));
        QVERIFY(!w->currentPage()->isComplete());
    }

    // GRND-0219 (V-074): the page after signing in has no Back button, so
    // the message does not send the user there.
    void anUnreadableProjectListDoesNotSayGoBack()
    {
        m_github = signedInSurvey();
        m_github.listDamaged = true;
        auto w = githubJob();
        QVERIFY(w);
        w->next();
        const QString shown = pageText(w->currentPage());
        QVERIFY2(shown.contains(QLatin1String("Close the window")), qPrintable(shown));
        QVERIFY2(!shown.contains(QLatin1String("Go back")), qPrintable(shown));
    }

    // GRND-0220 (V-206): back and on again, with the same list, the switches
    // keep what the user chose.
    void theProjectsPageKeepsItsSwitchesOnTheSameList()
    {
        m_github = signedInSurvey();
        auto w = githubJob();
        QVERIFY(w);
        w->next();
        auto *mine = w->currentPage()->findChild<QCheckBox *>(QStringLiteral("repo:someone/mine"));
        QVERIFY(mine);
        mine->click();
        QVERIFY(!mine->isChecked());
        // Back to the page before and on again opens the projects page afresh.
        QWizardPage *projects = w->currentPage();
        w->back();
        QVERIFY(w->currentPage() != projects);
        w->next();
        QTRY_COMPARE(w->currentPage(), projects);
        mine = w->currentPage()->findChild<QCheckBox *>(QStringLiteral("repo:someone/mine"));
        QVERIFY(mine);
        QVERIFY(!mine->isChecked());
    }

    // GRND-0220 (V-211, V-212): with no folder chosen, the projects go to
    // Projects in the home folder; with room enough, no warning shows.
    void theFolderPageStartsAtProjectsAndWarnsOnlyWhenShort()
    {
        m_github = signedInSurvey();
        auto w = githubJob();
        QVERIFY(w);
        w->next();
        w->next();
        QCOMPARE(w->githubChoice().folder, QDir::homePath() + QStringLiteral("/Projects"));
        QTRY_VERIFY2(pageText(w->currentPage()).contains(QLatin1String("free")), qPrintable(pageText(w->currentPage())));
        QVERIFY(!shownLabel(w->currentPage(), QStringLiteral("githubRoom")));
    }
    // GRND-0220 (V-204): with a value still missing, the review page says why
    // Apply stays grey.
    void theReviewPageSaysAValueIsMissing()
    {
        auto w = make();
        QTRY_VERIFY(w->checksDone());
        gw::ItemRow *row = w->row(QStringLiteral("hostname"));
        QVERIFY(row && row->valueField());
        row->toggle()->click();
        row->valueField()->setText(QStringLiteral("bad name"));
        // next() does not stop at a page whose Apply is grey, so stop at the words.
        const QLatin1String missing("still needs a value");
        for (int i = 0; i < 10 && w->currentPage() != w->runPage() && !pageText(w->currentPage()).contains(missing); ++i)
            w->next();
        QVERIFY2(pageText(w->currentPage()).contains(missing), qPrintable(pageText(w->currentPage())));
        QVERIFY(!w->currentPage()->isComplete());
    }

    // GRND-0220 (V-208): printers switched on reach the saved choices.
    void printersSwitchedOnAreSaved()
    {
        m_systemFound.printers = {QStringLiteral("Office")};
        auto w = gathered();
        QVERIFY(w);
        auto *printers = w->currentPage()->findChild<gw::Switch *>(QStringLiteral("system:printers"));
        QVERIFY(printers);
        printers->click();
        w->next(); // the save page
        QCOMPARE(w->carryChoice().systemKinds, QStringList{"printers"});
    }

    // GRND-0219 (V-072): the program's end waits for gathering and for
    // GitHub's survey, which read file-level statics, rather than run its
    // destructors under them. Last here: it runs the event loop to its end.
    void quittingWaitsForGatheringAndTheGithubSurvey()
    {
        static std::atomic_bool gatherDone{false}, surveyDone{false};
        gw::CarryChoice carry;
        carry.gather = [] {
            QThread::msleep(500);
            gatherDone = true;
            return gw::Gathered{};
        };
        gw::GithubChoice github;
        github.survey = [] {
            QThread::msleep(500);
            surveyDone = true;
            return gw::GithubSurvey{};
        };
        {
            gw::GatherPage gather(&carry);
            gather.initializePage();
            gw::GithubStartPage start(&github);
            start.initializePage();
            QTimer::singleShot(0, qApp, &QCoreApplication::quit);
            QCoreApplication::exec();
        }
        QVERIFY(gatherDone);
        QVERIFY(surveyDone);
    }
    // GRND-0220 (V-209): when the run page starts the GitHub job, the first
    // page's choice shows that job, not the set-up job it started with.
    void theFirstPageShowsTheJobARunPageChose()
    {
        m_github = signedInSurvey();
        auto w = make(QStringLiteral("en"), &catalogue, {gw::Job::SetUp, gw::Job::GitHubProjects});
        QTRY_VERIFY(w->checksDone());
        auto checkedChoice = [&] {
            QWizardPage *first = w->page(w->startId());
            for (auto *choice : first->findChildren<QRadioButton *>())
                if (choice->isChecked())
                    return choice->text();
            return QString();
        };
        const QString setUp = checkedChoice();
        QVERIFY(!setUp.isEmpty());
        goToRunPage(*w);
        QCOMPARE(w->currentPage(), w->runPage());
        auto *offer = w->runPage()->findChild<QPushButton *>(QStringLiteral("copyGithub"));
        QVERIFY(offer);
        QTRY_VERIFY(offer->isVisible());
        offer->click();
        QTRY_COMPARE(w->chosenJob(), gw::Job::GitHubProjects);
        const QString shown = checkedChoice();
        QVERIFY(!shown.isEmpty());
        QVERIFY2(shown != setUp, qPrintable(shown));
    }
};

QTEST_MAIN(TstWizard)
#include "tst_wizard.moc"
