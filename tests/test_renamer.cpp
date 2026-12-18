#include <QtTest>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include "../src/FileRenamer.h"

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
};
QTEST_GUILESS_MAIN(RenamerTest)
#include "test_renamer.moc"
