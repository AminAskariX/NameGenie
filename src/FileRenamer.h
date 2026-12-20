#ifndef FILERENAMER_H
#define FILERENAMER_H
#include <QString>
#include <functional>
#include <QByteArray>
#include <QStringList>
#include <QVector>
#include <QPair>
class FileRenamer {
public:
    explicit FileRenamer(const QString &folderPath);
    void setHistoryCommit(std::function<bool(const QByteArray &, QString *)> callback) { historyCommit = callback; }
    void setSelectedFiles(const QStringList &names) { selectedFiles = names; }
    void setPrefix(const QString &value);
    void setSuffix(const QString &value);
    void setNumbering(bool ascending);
    void setAdvanced(const QString &search, const QString &replacement, bool regex, const QString &filter, int start, int padding, bool normalize, bool numbered);
    QVector<QPair<QString, QString>> previewPairs(QString *error = nullptr) const;
    QStringList previewChanges(QString *error = nullptr) const;
    bool applyChanges(QString *error = nullptr);
    bool undo(QString *error = nullptr);
    bool redo(QString *error = nullptr);
    bool recoverStagedFiles(QString *error = nullptr);
    QStringList inspectRecovery(QString *error = nullptr) const;
    QByteArray historySnapshot() const;
    bool restoreSnapshot(const QByteArray &data, QString *error = nullptr);
    bool importHistory(const QString &path, QString *error = nullptr);
    bool exportHistory(const QString &path, QString *error = nullptr) const;
    bool canUndo() const { return !undoStack.isEmpty(); }
    bool canRedo() const { return !redoStack.isEmpty(); }
private:
    struct Change { QString original; QString target; QString temporary; QByteArray digest; };
    QVector<QVector<Change>> undoStack, redoStack;
    std::function<bool(const QByteArray &, QString *)> historyCommit;
    bool finishHistory(QString *error);
    bool execute(QVector<Change> changes, QString *error) const;
    QVector<Change> plan(QString *error) const;
    QString folderPath, prefix, suffix;
    QStringList selectedFiles;
    bool ascending = true, regex = false, normalize = false, numbered = true;
    QString search, replacement, filter;
    int start = 1, padding = 1;
};
#endif
