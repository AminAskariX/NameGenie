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
};
QTEST_GUILESS_MAIN(RenamerTest)
#include "test_renamer.moc"
