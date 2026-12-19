#pragma once
#include <QString>
#include <QByteArray>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QUuid>

class HistoryStore {
public:
    explicit HistoryStore(const QString &path)
        : connection(QUuid::createUuid().toString()), db(QSqlDatabase::addDatabase("QSQLITE", connection)) {
        db.setDatabaseName(path);
    }
    HistoryStore(const HistoryStore &) = delete;
    HistoryStore &operator=(const HistoryStore &) = delete;
    ~HistoryStore() {
        db.close();
        db = QSqlDatabase();
        QSqlDatabase::removeDatabase(connection);
    }
    bool open(QString *error) {
        if (!db.open()) return fail(db.lastError(), error);
        QSqlQuery q(db);
        if (!q.exec("CREATE TABLE IF NOT EXISTS history (folder TEXT PRIMARY KEY, snapshot BLOB NOT NULL, updated TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)"))
            return fail(q.lastError(), error);
        return true;
    }
    bool save(const QString &folder, const QByteArray &snapshot, QString *error) {
        if (snapshot.isEmpty() || snapshot.size() > 16 * 1024 * 1024) {
            if (error) *error = QStringLiteral("Invalid history snapshot size");
            return false;
        }
        QSqlQuery q(db);
        q.prepare("INSERT INTO history(folder,snapshot) VALUES(?,?) ON CONFLICT(folder) DO UPDATE SET snapshot=excluded.snapshot, updated=CURRENT_TIMESTAMP");
        q.addBindValue(folder);
        q.addBindValue(snapshot);
        return q.exec() || fail(q.lastError(), error);
    }
    bool load(const QString &folder, QByteArray &snapshot, QString *error) {
        snapshot.clear();
        QSqlQuery q(db);
        q.prepare("SELECT snapshot FROM history WHERE folder=?");
        q.addBindValue(folder);
        if (!q.exec()) return fail(q.lastError(), error);
        if (q.next()) snapshot = q.value(0).toByteArray();
        return true;
    }
private:
    static bool fail(const QSqlError &e, QString *error) {
        if (error) *error = e.text();
        return false;
    }
    QString connection;
    QSqlDatabase db;
};
