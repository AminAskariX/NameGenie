#include <QtTest>
#include <QCryptographicHash>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include "../src/FileRenamer.h"
#include "../src/Localization.h"
#include "../src/Presets.h"
#include "../src/UpdateClient.h"

class RenamerTest : public QObject {
    Q_OBJECT
    static bool create(const QString &path) {
        QFile f(path);
        return f.open(QIODevice::WriteOnly) && f.write("sample") == 6;
    }
private slots:
    void filteredNumbering() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("photo.jpg")));
        QVERIFY(create(dir.filePath("notes.txt")));
        FileRenamer r(tmp.path());
        r.setAdvanced("", "", false, " *.jpg ; *.png ", 7, 3, false, true);
        QString error;
        QCOMPARE(r.previewChanges(&error).size(), 1);
        QVERIFY2(r.applyChanges(&error), qPrintable(error));
        QVERIFY(dir.exists("photo007.jpg"));
        QVERIFY(dir.exists("notes.txt"));
        QVERIFY(!dir.exists("photo.jpg"));
    }
    void duplicateTargets() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("a1.txt")));
        QVERIFY(create(dir.filePath("a2.txt")));
        FileRenamer r(tmp.path());
        r.setAdvanced("[12]", "", true, "", 1, 1, false, false);
        QString error;
        QVERIFY(r.previewChanges(&error).isEmpty());
        QVERIFY(!error.isEmpty());
        QVERIFY(!r.applyChanges(&error));
        QVERIFY(dir.exists("a1.txt"));
        QVERIFY(dir.exists("a2.txt"));
    }
    void invalidRegex() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(create(QDir(tmp.path()).filePath("a.txt")));
        FileRenamer r(tmp.path());
        r.setAdvanced("[", "", true, "", 1, 1, false, false);
        QString error;
        QVERIFY(r.previewChanges(&error).isEmpty());
        QVERIFY(!error.isEmpty());
    }
    void noOp() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(create(QDir(tmp.path()).filePath("a.txt")));
        FileRenamer r(tmp.path());
        r.setAdvanced("", "", false, "", 1, 1, false, false);
        QString error;
        QVERIFY(r.previewChanges(&error).isEmpty());
        QVERIFY(!error.isEmpty());
        QVERIFY(!r.applyChanges(&error));
    }
    void undoRedo() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("a.txt")));
        FileRenamer r(tmp.path());
        r.setAdvanced("", "", false, "", 1, 1, false, false);
        r.setPrefix("x");
        QString error;
        QVERIFY(r.applyChanges(&error));
        QVERIFY(r.canUndo());
        QVERIFY(r.undo(&error));
        QVERIFY(dir.exists("a.txt"));
        QVERIFY(r.canRedo());
        QVERIFY(r.redo(&error));
        QVERIFY(dir.exists("xa.txt"));
        QVERIFY(!r.canRedo());
    }
    void undoModifiedFile() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("a.txt")));
        FileRenamer r(tmp.path());
        r.setAdvanced("", "", false, "", 1, 1, false, false);
        r.setPrefix("x");
        QString error;
        QVERIFY(r.applyChanges(&error));
        QFile modified(dir.filePath("xa.txt"));
        QVERIFY(modified.open(QIODevice::WriteOnly | QIODevice::Truncate));
        QCOMPARE(modified.write("edited"), qint64(6));
        modified.close();
        QVERIFY(!r.undo(&error));
        QVERIFY(!error.isEmpty());
        QVERIFY(r.canUndo());
        QVERIFY(dir.exists("xa.txt"));
        QVERIFY(!dir.exists("a.txt"));
    }
    void undoCollision() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("a.txt")));
        FileRenamer r(tmp.path());
        r.setAdvanced("", "", false, "", 1, 1, false, false);
        r.setPrefix("x");
        QString error;
        QVERIFY(r.applyChanges(&error));
        QVERIFY(create(dir.filePath("a.txt")));
        QVERIFY(!r.undo(&error));
        QVERIFY(r.canUndo());
        QVERIFY(dir.exists("a.txt"));
        QVERIFY(dir.exists("xa.txt"));
    }
    void historyRoundTrip() {
        QTemporaryDir tmp, reports;
        QVERIFY(tmp.isValid() && reports.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("a.txt")));
        FileRenamer r(tmp.path());
        r.setAdvanced("", "", false, "", 1, 1, false, false);
        r.setPrefix("x");
        QString error;
        QVERIFY2(r.applyChanges(&error), qPrintable(error));
        const auto path = QDir(reports.path()).filePath("history.json");
        QVERIFY2(r.exportHistory(path, &error), qPrintable(error));
        FileRenamer restored(tmp.path());
        QVERIFY2(restored.importHistory(path, &error), qPrintable(error));
        QVERIFY(dir.exists("xa.txt"));
        QVERIFY2(restored.undo(&error), qPrintable(error));
        QVERIFY(dir.exists("a.txt"));
        FileRenamer wrongFolder(reports.path());
        QVERIFY(!wrongFolder.importHistory(path, &error));
    }
    void historyRejectTraversal() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const auto path = QDir(tmp.path()).filePath("bad.json");
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        QJsonObject entry{{"original", "../outside.txt"}, {"target", "a.txt"}, {"sha256", QString(64, 'a')}};
        QJsonObject root{{"schemaVersion", 1}, {"folder", QDir(tmp.path()).absolutePath()},
            {"undo", QJsonArray{QJsonArray{entry}}}, {"redo", QJsonArray{}}};
        f.write(QJsonDocument(root).toJson());
        f.close();
        FileRenamer r(tmp.path());
        QString error;
        QVERIFY(!r.importHistory(path, &error));
        QVERIFY(!r.canUndo());
    }
    void unresolvedJournalBlocksRename() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("a.txt")));
        QVERIFY(create(dir.filePath(".namegenie-recovery.json")));
        FileRenamer r(tmp.path());
        r.setPrefix("x");
        r.setAdvanced("", "", false, "*.txt", 1, 1, false, false);
        QString error;
        QVERIFY(!r.applyChanges(&error));
        QVERIFY(!error.isEmpty());
        QVERIFY(dir.exists("a.txt"));
        QVERIFY(!dir.exists("xa.txt"));
    }
    void recoverFinalizedFile() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("xa.txt")));
        const QString journal = dir.filePath(".namegenie-recovery.json");
        QFile f(journal);
        QVERIFY(f.open(QIODevice::WriteOnly));
        const QString digest = QString::fromLatin1(QCryptographicHash::hash(QByteArray("sample"), QCryptographicHash::Sha256).toHex());
        QJsonObject entry{{"original", "a.txt"}, {"target", "xa.txt"},
            {"temporary", ".namegenie-12345678-1234-1234-1234-123456789abc.tmp"}, {"sha256", digest}};
        QJsonObject root{{"schemaVersion", 1}, {"folder", dir.absolutePath()}, {"entries", QJsonArray{entry}}};
        QVERIFY(f.write(QJsonDocument(root).toJson()) > 0);
        f.close();
        FileRenamer r(tmp.path());
        QString error;
        QVERIFY2(r.recoverStagedFiles(&error), qPrintable(error));
        QVERIFY(dir.exists("a.txt"));
        QVERIFY(!dir.exists("xa.txt"));
        QVERIFY(!QFile::exists(journal));
    }
    void historyCommitFailureRecovery() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("a.txt")));
        FileRenamer r(tmp.path());
        r.setAdvanced("", "", false, "*.txt", 1, 1, false, false);
        r.setPrefix("x");
        r.setHistoryCommit([](const QByteArray &, QString *error) {
            if (error) *error = "simulated storage failure";
            return false;
        });
        QString error;
        QVERIFY(!r.applyChanges(&error));
        QVERIFY(dir.exists("xa.txt"));
        QVERIFY(dir.exists(".namegenie-recovery.json"));
        FileRenamer restarted(tmp.path());
        QByteArray saved;
        restarted.setHistoryCommit([&](const QByteArray &snapshot, QString *) {
            saved = snapshot;
            return true;
        });
        QVERIFY2(restarted.recoverStagedFiles(&error), qPrintable(error));
        QVERIFY(dir.exists("a.txt"));
        QVERIFY(!dir.exists("xa.txt"));
        QVERIFY(!dir.exists(".namegenie-recovery.json"));
        QVERIFY(!restarted.canUndo());
        QVERIFY(!saved.isEmpty());
    }
    void reservedInternalTarget() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(create(QDir(tmp.path()).filePath("a.txt")));
        FileRenamer r(tmp.path());
        r.setAdvanced("", "", false, "*.txt", 1, 1, false, false);
        r.setPrefix(".namegenie-");
        QString error;
        QVERIFY(!r.applyChanges(&error));
        QVERIFY(QDir(tmp.path()).exists("a.txt"));
    }
    void overlappingChainRejected() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("a.txt")));
        QVERIFY(create(dir.filePath("xa.txt")));
        FileRenamer r(tmp.path());
        r.setAdvanced("", "", false, "*.txt", 1, 1, false, false);
        r.setPrefix("x");
        QString error;
        QVERIFY(!r.applyChanges(&error));
        QVERIFY(!error.isEmpty());
        QVERIFY(dir.exists("a.txt"));
        QVERIFY(dir.exists("xa.txt"));
        QVERIFY(!dir.exists("xxa.txt"));
        QVERIFY(!dir.exists(".namegenie-recovery.json"));
    }
    void occupiedDirectory() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("a.txt")));
        QVERIFY(dir.mkdir("xa.txt"));
        FileRenamer r(tmp.path());
        r.setPrefix("x");
        r.setAdvanced("", "", false, "", 1, 1, false, false);
        QString error;
        QVERIFY(!r.applyChanges(&error));
        QVERIFY(dir.exists("a.txt"));
    }
    void structuredPreview() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        const QString name = QStringLiteral("a  →  b.txt");
        QVERIFY(create(dir.filePath(name)));
        FileRenamer r(tmp.path());
        r.setAdvanced("", "", false, "*.txt", 1, 1, false, false);
        r.setPrefix("new_");
        QString error;
        const auto pairs = r.previewPairs(&error);
        QCOMPARE(pairs.size(), 1);
        QCOMPARE(pairs.first().first, name);
        QCOMPARE(pairs.first().second, QStringLiteral("new_") + name);
    }
    void localizedErrors() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        FileRenamer r(tmp.path());
        QString english, persian;
        ng::persian() = false;
        r.previewPairs(&english);
        ng::persian() = true;
        r.previewPairs(&persian);
        ng::persian() = false;
        QVERIFY(!english.isEmpty() && !persian.isEmpty());
        QVERIFY(english != persian);
    }
    void rootFolderProtected() {
        FileRenamer r(QDir::rootPath());
        QString error;
        QVERIFY(r.previewPairs(&error).isEmpty());
        QVERIFY(error.contains("protected"));
        QVERIFY(!r.applyChanges(&error));
        QVERIFY(!r.recoverStagedFiles(&error));
    }
    void selectedFilesOnly() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("one.txt")));
        QVERIFY(create(dir.filePath("two.txt")));
        FileRenamer r(tmp.path());
        r.setSelectedFiles({"two.txt"});
        r.setAdvanced("", "", false, "*.txt", 1, 1, false, false);
        r.setPrefix("new_");
        QString error;
        QCOMPARE(r.previewPairs(&error).size(), 1);
        QVERIFY2(r.applyChanges(&error), qPrintable(error));
        QVERIFY(dir.exists("one.txt"));
        QVERIFY(!dir.exists("new_one.txt"));
        QVERIFY(dir.exists("new_two.txt"));
    }
    void selectedFileCannotReplaceUnselected() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("one.txt")));
        QVERIFY(create(dir.filePath("two.txt")));
        FileRenamer r(tmp.path());
        r.setSelectedFiles({"one.txt"});
        r.setAdvanced("one", "two", false, "*.txt", 1, 1, false, false);
        QString error;
        QVERIFY(r.previewPairs(&error).isEmpty());
        QVERIFY(!r.applyChanges(&error));
        QVERIFY(dir.exists("one.txt") && dir.exists("two.txt"));
    }
    void inventoryWithoutRules() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("one.txt")));
        QVERIFY(create(dir.filePath("photo.jpg")));
        QVERIFY(dir.mkdir("Project.v1"));
        QVERIFY(create(dir.filePath("Project.v1/child.txt")));
        FileRenamer r(tmp.path());
        r.setAdvanced("", "", false, "", 1, 1, false, false);
        r.setScope(FileRenamer::Scope::Both);
        QString error;
        QCOMPARE(r.matchingEntries(&error).size(),3);
        QVERIFY(error.isEmpty());
        QVERIFY(r.previewPairs(&error).isEmpty());
        r.setScope(FileRenamer::Scope::Folders);
        const auto entries=r.matchingEntries(&error);
        QCOMPARE(entries.size(),1);
        QVERIFY(entries.first().directory);
        QCOMPARE(entries.first().name,QString("Project.v1"));
        r.setScope(FileRenamer::Scope::Files);
        r.setAdvanced("", "", false, "*.jpg", 1, 1, false, false);
        QCOMPARE(r.matchingEntries(&error).size(),1);
        QCOMPARE(r.matchingEntries().first().name,QString("photo.jpg"));
    }
    void independentMixedFolderRulesUndoRedo() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(dir.mkdir("Project.v1"));
        QVERIFY(create(dir.filePath("Project.v1/child.txt")));
        QVERIFY(create(dir.filePath("report.txt")));
        FileRenamer r(tmp.path());
        r.setScope(FileRenamer::Scope::Both);
        r.setPrefix("file_");
        r.setAdvanced("", "", false, "*.txt", 5, 2, false, true);
        r.setFolderRules("folder_", "", "", "", false, "Project*", 1, 2, false, true);
        QString error;
        QCOMPARE(r.previewPairs(&error).size(),2);
        QVERIFY2(r.applyChanges(&error),qPrintable(error));
        QVERIFY(dir.exists("folder_Project.v101/child.txt"));
        QVERIFY(dir.exists("file_report05.txt"));
        QVERIFY(!dir.exists("Project.v1"));
        const auto snapshot=r.historySnapshot();
        FileRenamer reopened(tmp.path());
        QVERIFY2(reopened.restoreSnapshot(snapshot,&error),qPrintable(error));
        QVERIFY2(reopened.undo(&error),qPrintable(error));
        QVERIFY(dir.exists("Project.v1/child.txt"));
        QVERIFY(dir.exists("report.txt"));
        QVERIFY2(reopened.redo(&error),qPrintable(error));
        QVERIFY(dir.exists("folder_Project.v101/child.txt"));
    }
    void folderCollisionAndSelection() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(dir.mkdir("A"));
        QVERIFY(dir.mkdir("B"));
        QVERIFY(create(dir.filePath("new_A")));
        FileRenamer r(tmp.path());
        r.setScope(FileRenamer::Scope::Folders);
        r.setSelectedFiles({"A"});
        r.setFolderRules("new_", "", "", "", false, "", 1, 2, false, false);
        QString error;
        QVERIFY(r.previewPairs(&error).isEmpty());
        QVERIFY(!r.applyChanges(&error));
        QVERIFY(dir.exists("A") && dir.exists("B"));
        QVERIFY(QFile::remove(dir.filePath("new_A")));
        QVERIFY2(r.applyChanges(&error),qPrintable(error));
        QVERIFY(dir.exists("new_A") && dir.exists("B"));
        QVERIFY(!dir.exists("new_B"));
        // A replacement folder at the old destination is not the original object.
        QVERIFY(dir.rename("new_A","moved_away"));
        QVERIFY(dir.mkdir("new_A"));
        QVERIFY(!r.undo(&error));
        QVERIFY(dir.exists("new_A") && dir.exists("moved_away"));
    }
    void folderJournalRecovery() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(dir.mkdir("Project"));
        QVERIFY(create(dir.filePath("Project/keep.txt")));
        FileRenamer r(tmp.path());
        r.setScope(FileRenamer::Scope::Folders);
        r.setFolderRules("new_", "", "", "", false, "", 1, 2, false, false);
        r.setHistoryCommit([](const QByteArray &, QString *error){ if(error)*error="storage failure"; return false; });
        QString error;
        QVERIFY(!r.applyChanges(&error));
        QVERIFY(dir.exists("new_Project/keep.txt"));
        QVERIFY(dir.exists(".namegenie-recovery.json"));
        FileRenamer restarted(tmp.path());
        const auto report=restarted.inspectRecovery(&error);
        QVERIFY2(!report.isEmpty(),qPrintable(error));
        restarted.setHistoryCommit([](const QByteArray &, QString *){return true;});
        QVERIFY2(restarted.recoverStagedFiles(&error),qPrintable(error));
        QVERIFY(dir.exists("Project/keep.txt"));
        QVERIFY(!dir.exists("new_Project"));
        QVERIFY(!dir.exists(".namegenie-recovery.json"));
    }
    void pendingChildJournalProtectsFolder() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(dir.mkdir("Project"));
        QVERIFY(create(dir.filePath("Project/.namegenie-recovery.json")));
        FileRenamer r(tmp.path());
        r.setScope(FileRenamer::Scope::Folders);
        r.setFolderRules("new_", "", "", "", false, "", 1, 2, false, false);
        QString error;
        QVERIFY(r.previewPairs(&error).isEmpty());
        QVERIFY(!r.applyChanges(&error));
        QVERIFY(dir.exists("Project/.namegenie-recovery.json"));
    }
    void analyzeSingleSnapshotAndInvalidRules() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("one.txt")));
        QVERIFY(create(dir.filePath("two.txt")));
        QVERIFY(dir.mkdir("Project"));
        FileRenamer r(tmp.path());
        r.setScope(FileRenamer::Scope::Both);
        r.setPrefix("hello_");
        r.setAdvanced("", "", false, "*.txt", 1, 2, false, false);
        r.setFolderRules("folder_", "", "", "", false, "*", 1, 2, false, false);
        auto result=r.analyze();
        QCOMPARE(result.entries.size(),3);
        QCOMPARE(result.changes.size(),3);
        QVERIFY(result.error.isEmpty() && !result.incomplete && !result.cancelled);
        r.setAdvanced("[", "", true, "*.txt", 1, 2, false, false);
        result=r.analyze();
        QCOMPARE(result.entries.size(),3);
        QVERIFY(result.changes.isEmpty() && !result.error.isEmpty());
        QVERIFY(dir.exists("one.txt") && dir.exists("Project"));
    }
    void previewRejectsChangedInventory() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        QVERIFY(create(dir.filePath("one.txt")));
        FileRenamer r(tmp.path());
        r.setPrefix("new_");
        r.setAdvanced("", "", false, "*.txt", 1, 2, false, false);
        const auto shown=r.analyze();
        QVERIFY(shown.error.isEmpty());
        QVERIFY(create(dir.filePath("two.txt")));
        QString error;
        QVERIFY(!r.applyPreview(shown.entries,shown.changes,&error));
        QVERIFY(!error.isEmpty());
        QVERIFY(dir.exists("one.txt") && dir.exists("two.txt"));
        QVERIFY(!dir.exists("new_one.txt") && !dir.exists(".namegenie-recovery.json"));
        const auto fresh=r.analyze();
        QVERIFY2(r.applyPreview(fresh.entries,fresh.changes,&error),qPrintable(error));
        QVERIFY(dir.exists("new_one.txt") && dir.exists("new_two.txt"));
    }
    void cancelledPreviewDoesNotGeneratePlan() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(create(QDir(tmp.path()).filePath("one.txt")));
        FileRenamer r(tmp.path());
        std::atomic_bool cancel{true};
        const auto result=r.analyze(false,&cancel);
        QVERIFY(result.cancelled);
        QVERIFY(result.changes.isEmpty());
        QVERIFY(QDir(tmp.path()).exists("one.txt"));
    }
    void oversizedFolderIsPartialAndNeverApplied() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        for (int i=0;i<FileRenamer::BatchLimit+1;++i) {
            QFile f(dir.filePath(QString("item_%1.txt").arg(i,5,10,QChar('0'))));
            QVERIFY(f.open(QIODevice::WriteOnly));
        }
        FileRenamer r(tmp.path());
        r.setPrefix("new_");
        r.setAdvanced("", "", false, "*.txt", 1, 2, false, false);
        const auto result=r.analyze();
        QVERIFY(result.incomplete && !result.error.isEmpty());
        QCOMPARE(result.entries.size(),FileRenamer::BatchLimit);
        QVERIFY(result.changes.isEmpty());
        QString error;
        QVERIFY(!r.applyChanges(&error));
        QVERIFY(!dir.exists("new_item_00000.txt"));
        r.setSelectedFiles({"item_00000.txt","item_00001.txt"});
        const auto selected=r.analyze();
        QVERIFY2(selected.error.isEmpty(),qPrintable(selected.error));
        QCOMPARE(selected.entries.size(),2);
        QCOMPARE(selected.changes.size(),2);
        QVERIFY2(r.applyPreview(selected.entries,selected.changes,&error),qPrintable(error));
        QVERIFY(dir.exists("new_item_00000.txt")&&dir.exists("new_item_00001.txt"));
        QVERIFY(dir.exists("item_00002.txt"));
    }
    void validateNamingTemplates() {
        QJsonObject p{{"name","Photos"},{"prefix","IMG_"},{"suffix",""},{"search",""},{"replacement",""},
            {"filter","*.jpg"},{"regex",false},{"normalize",false},{"numbered",true},{"ascending",true},{"start",1},{"digits",3}};
        QVERIFY(ng::validPreset(p));
        auto mixed=p; mixed["scope"]=2; mixed["folderRules"]=p;
        QVERIFY(ng::validPreset(mixed));
        mixed["scope"]=99;
        QVERIFY(!ng::validPreset(mixed));
        auto duplicate = p; duplicate["name"] = "photos";
        auto invalid = p; invalid["digits"] = 99;
        const auto array = ng::readPresets(QJsonDocument(QJsonArray{p,duplicate,invalid}).toJson());
        QCOMPARE(array.size(),1);
        QCOMPARE(array.first().toObject().value("prefix").toString(),QString("IMG_"));
    }
    void verifyUpdateMetadata() {
        QJsonObject asset{{"name","RenameX-Setup-x64.exe"},{"state","uploaded"},
            {"browser_download_url","https://github.com/AminAskariX/RenameX/releases/download/v0.4.0/RenameX-Setup-x64.exe"},
            {"digest","sha256:" + QString(64,'a')},{"size",12345}};
        QJsonObject release{{"tag_name","v0.4.0"},{"draft",false},{"prerelease",false},{"assets",QJsonArray{asset}}};
        ng::ReleaseAsset result;
        QVERIFY(ng::parseStableRelease(QJsonDocument(release).toJson(),"RenameX-Setup-x64.exe",result));
        QCOMPARE(result.version,QString("0.4.0"));
        QVERIFY(ng::newerVersion(result.version,"0.3.0"));
        // A retired or unrelated repository URL must never be used by the new updater.
        asset["browser_download_url"] = "https://github.com/AminAskariX/NameGenie/releases/download/v0.4.0/RenameX-Setup-x64.exe";
        release["assets"] = QJsonArray{asset};
        QVERIFY(!ng::parseStableRelease(QJsonDocument(release).toJson(),"RenameX-Setup-x64.exe",result));
        asset["browser_download_url"] = "https://github.com/AminAskariX/RenameX/releases/download/v0.4.0/RenameX-Setup-x64.exe";
        release["assets"] = QJsonArray{asset};
        QVERIFY(!ng::newerVersion("0.3.0","0.3.0"));
        asset["browser_download_url"] = "https://example.com/RenameX-Setup-x64.exe";
        release["assets"] = QJsonArray{asset};
        QVERIFY(!ng::parseStableRelease(QJsonDocument(release).toJson(),"RenameX-Setup-x64.exe",result));
        QVERIFY(!result.valid());
        asset["browser_download_url"] = "https://github.com/AminAskariX/RenameX/releases/download/v0.4.0/RenameX-Setup-x64.exe";
        asset["digest"] = "sha256:abc";
        release["assets"] = QJsonArray{asset};
        QVERIFY(!ng::parseStableRelease(QJsonDocument(release).toJson(),"RenameX-Setup-x64.exe",result));
    }
};
QTEST_GUILESS_MAIN(RenamerTest)
#include "test_renamer.moc"
