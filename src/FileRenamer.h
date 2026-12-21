#ifndef FILERENAMER_H
#define FILERENAMER_H
#include <QString>
#include <functional>
#include <QByteArray>
#include <QStringList>
#include <QVector>
#include <QPair>
#include <QSet>
#include <QHash>
#include <atomic>
class FileRenamer {
public:
    explicit FileRenamer(const QString &folderPath);
    void setHistoryCommit(std::function<bool(const QByteArray &, QString *)> callback) { historyCommit = callback; }
    enum class Scope { Files, Folders, Both };
    struct Entry { QString name; bool directory; bool operator==(const Entry &other) const { return name == other.name && directory == other.directory; } };
    struct PreviewResult {
        QVector<Entry> entries;
        QVector<QPair<QString, QString>> changes;
        QString error;
        bool cancelled = false;
        bool incomplete = false;
    };
    static constexpr int BatchLimit = 10000;
    static constexpr int ScanLimit = 250000;
    PreviewResult analyze(bool inventoryOnly = false, const std::atomic_bool *cancel = nullptr) const;
    void setScope(Scope value) { scope = value; }
    void setFolderRules(const QString &prefix, const QString &suffix, const QString &search, const QString &replacement,
                        bool regex, const QString &filter, int start, int padding, bool normalize, bool numbered);
    QVector<Entry> matchingEntries(QString *error = nullptr) const;
    void setSelectedFiles(const QStringList &names) { selectedFiles = names; }
    void setPrefix(const QString &value);
    void setSuffix(const QString &value);
    void setNumbering(bool ascending);
    void setAdvanced(const QString &search, const QString &replacement, bool regex, const QString &filter, int start, int padding, bool normalize, bool numbered);
    QVector<QPair<QString, QString>> previewPairs(QString *error = nullptr) const;
    QStringList previewChanges(QString *error = nullptr) const;
    bool applyChanges(QString *error = nullptr);
    bool applyPreview(const QVector<Entry> &expectedEntries, const QVector<QPair<QString,QString>> &expectedChanges, QString *error = nullptr);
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
    struct Change { QString original; QString target; QString temporary; QByteArray digest; bool directory = false; };
    QVector<QVector<Change>> undoStack, redoStack;
    std::function<bool(const QByteArray &, QString *)> historyCommit;
    bool finishHistory(QString *error);
    bool commitPlan(QVector<Change> changes, QString *error);
    bool execute(QVector<Change> changes, QString *error) const;
    struct Scan {
        QVector<Entry> entries;
        QHash<QString,int> occupied;
        QString error;
        bool cancelled = false;
        bool incomplete = false;
    };
    Scan scan(const std::atomic_bool *cancel = nullptr) const;
    QVector<Change> planFrom(const Scan &scan, QString *error, const std::atomic_bool *cancel = nullptr) const;
    QVector<Change> plan(QString *error) const;
    QString folderPath, prefix, suffix;
    QStringList selectedFiles;
    bool ascending = true, regex = false, normalize = false, numbered = true;
    QString search, replacement, filter;
    int start = 1, padding = 1;
    Scope scope = Scope::Files;
    QString folderPrefix, folderSuffix, folderSearch, folderReplacement, folderFilter;
    bool folderRegex = false, folderNormalize = false, folderNumbered = false;
    int folderStart = 1, folderPadding = 3;
};
#endif
