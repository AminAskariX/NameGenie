#include "FileRenamer.h"
#include "Localization.h"
#include <QCoreApplication>
#include <QDir>
#include <QSaveFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QCryptographicHash>
#include <QFile>

static QByteArray fingerprint(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file)) return {};
    return hash.result();
}
#include <QFileInfo>
#include <QSet>
#include <QUuid>
#include <algorithm>
#include <QRegularExpression>

FileRenamer::FileRenamer(const QString &path) : folderPath(path) {}
void FileRenamer::setPrefix(const QString &value) { prefix = value; }
void FileRenamer::setSuffix(const QString &value) { suffix = value; }
void FileRenamer::setNumbering(bool value) { ascending = value; }

void FileRenamer::setAdvanced(const QString &s, const QString &r, bool rx, const QString &f, int n, int p, bool norm, bool num) {
    search=s; replacement=r; regex=rx; filter=f; start=n; padding=p; normalize=norm; numbered=num;
}

static bool protectedFolder(const QString &path) {
    const QDir folder(path);
    if (folder.isRoot()) return true;
#ifdef Q_OS_WIN
    auto canonical = [](const QString &value) {
        const QDir dir(value);
        const auto real = dir.canonicalPath();
        return QDir::cleanPath(real.isEmpty() ? dir.absolutePath() : real).toCaseFolded();
    };
    const auto candidate = canonical(path);
    const QStringList roots{
        qEnvironmentVariable("WINDIR"), qEnvironmentVariable("SystemRoot"),
        qEnvironmentVariable("ProgramFiles"), qEnvironmentVariable("ProgramFiles(x86)"),
        qEnvironmentVariable("ProgramW6432"), qEnvironmentVariable("ProgramData"),
        QCoreApplication::applicationDirPath()
    };
    for (const auto &root : roots) {
        if (root.isEmpty()) continue;
        const auto resolved = canonical(root);
        if (candidate == resolved || candidate.startsWith(resolved + '/')) return true;
    }
#endif
    return false;
}

QVector<FileRenamer::Change> FileRenamer::plan(QString *error) const {
    if (protectedFolder(folderPath)) {
        if (error) *error = ng::text("System, installation and drive-root folders are protected.", "پوشه‌های سیستمی، محل نصب و ریشه درایو محافظت می‌شوند.");
        return {};
    }
    if (error) error->clear();
    QRegularExpression pattern(search);
    if (regex && !search.isEmpty() && !pattern.isValid()) {
        if (error) *error = pattern.errorString();
        return {};
    }
    QDir dir(folderPath);
    if (!dir.exists() || !QFileInfo(folderPath).isWritable()) {
        if (error) *error = ng::text("The folder is unavailable or not writable.", "پوشه در دسترس یا قابل نوشتن نیست.");
        return {};
    }
    QStringList filters;
    for (const auto &part : filter.split(';', Qt::SkipEmptyParts))
        if (!part.trimmed().isEmpty()) filters << part.trimmed();
    if (filters.isEmpty()) filters << QStringLiteral("*");
    QStringList names = dir.entryList(filters, QDir::Files | QDir::NoSymLinks, QDir::Name);
    names.erase(std::remove_if(names.begin(), names.end(), [](const QString &name) { return name.startsWith(".namegenie-", Qt::CaseInsensitive); }), names.end());
    if (!selectedFiles.isEmpty()) {
        QSet<QString> allowed;
        for (const auto &name : selectedFiles) allowed.insert(name);
        names.erase(std::remove_if(names.begin(), names.end(), [&](const QString &name) { return !allowed.contains(name); }), names.end());
    }
    if (!ascending) std::reverse(names.begin(), names.end());
    if (names.size() > 10000) {
        if (error) *error = ng::text("Batch exceeds recovery entry limit", "تعداد فایل‌ها از ظرفیت بازیابی بیشتر است.");
        return {};
    }
    if (names.isEmpty()) {
        if (error) *error = ng::text("No matching files were found.", "فایلی برای تغییر نام پیدا نشد.");
        return {};
    }
    QVector<Change> changes;
    QSet<QString> targets, sources;
    for (const auto &name : names) sources.insert(name);
    QSet<QString> blocked;
    for (const auto &entry : dir.entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
        if (!sources.contains(entry)) blocked.insert(entry.toCaseFolded());
    for (int i = 0; i < names.size(); ++i) {
        const QString name = names.at(i);
        const QString extension = QFileInfo(name).suffix();
        QString stem = extension.isEmpty() ? name : name.left(name.size() - extension.size() - 1);
        if (!search.isEmpty()) {
            if (regex) stem.replace(pattern, replacement);
            else stem.replace(search, replacement);
        }
        if (normalize) {
            stem.replace(QChar(0x064A), QChar(0x06CC));
            stem.replace(QChar(0x0643), QChar(0x06A9));
            for (int d=0; d<10; ++d) stem.replace(QChar(0x0660+d), QChar(0x06F0+d));
        }
        const QString target = prefix + stem + suffix + (numbered ? QString::number(qint64(start) + i).rightJustified(padding, '0') : QString()) +
            (extension.isEmpty() ? QString() : QStringLiteral(".") + extension);
        const QString key = target.toCaseFolded();
        static const QRegularExpression reserved(QStringLiteral("^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\\.|$)"), QRegularExpression::CaseInsensitiveOption);
        static const QRegularExpression controls(QStringLiteral("[\\x00-\\x1f]"));
        if (target.startsWith(".namegenie-", Qt::CaseInsensitive) || reserved.match(target).hasMatch() || controls.match(target).hasMatch() || target.toUtf8().size() > 255 || target.isEmpty() || target == "." || target == ".." ||
            target.contains('/') || target.contains('\\') || target.contains(':') ||
            target.contains('*') || target.contains('?') || target.contains('"') ||
            target.contains('<') || target.contains('>') || target.contains('|') ||
            target.endsWith(' ') || target.endsWith('.') ||
            targets.contains(key) || blocked.contains(key)) {
            if (error) *error = ng::text("Invalid or duplicate destination: %1", "نام مقصد نامعتبر یا تکراری است: %1").arg(target);
            return {};
        }
        targets.insert(key);
        if (name != target) changes.append({name, target, QString(), QByteArray()});
    }
    if (changes.isEmpty() && error) *error = ng::text("No changes are needed.", "هیچ تغییری لازم نیست.");
    return changes;
}

QVector<QPair<QString, QString>> FileRenamer::previewPairs(QString *error) const {
    QVector<QPair<QString, QString>> result;
    for (const auto &change : plan(error)) result.append(qMakePair(change.original, change.target));
    return result;
}

QStringList FileRenamer::previewChanges(QString *error) const {
    QStringList lines;
    for (const auto &change : plan(error))
        lines << change.original + QStringLiteral("  →  ") + change.target;
    return lines;
}

bool FileRenamer::applyChanges(QString *error) {
    auto changes = plan(error);
    if (changes.isEmpty()) return false;
    for (auto &change : changes) {
        change.digest = fingerprint(QDir(folderPath).filePath(change.original));
        if (change.digest.isEmpty()) {
            if (error) *error = ng::text("Cannot read file to verify it: %1", "خواندن فایل برای اعتبارسنجی ممکن نیست: %1").arg(change.original);
            return false;
        }
    }
    if (undoStack.size() >= 1000) {
        if (error) *error = ng::text("History capacity reached; export history before further operations", "ظرفیت تاریخچه تکمیل شد؛ پیش از ادامه از تاریخچه خروجی بگیرید.");
        return false;
    }
    if (!execute(changes, error)) return false;
    undoStack.append(changes);
    redoStack.clear();
    return finishHistory(error);
}

bool FileRenamer::undo(QString *error) {
    if (!canUndo()) return false;
    auto reverse = undoStack.last();
    for (auto &change : reverse) std::swap(change.original, change.target);
    if (!execute(reverse, error)) return false;
    redoStack.append(undoStack.takeLast());
    return finishHistory(error);
}

bool FileRenamer::redo(QString *error) {
    if (!canRedo()) return false;
    if (!execute(redoStack.last(), error)) return false;
    undoStack.append(redoStack.takeLast());
    return finishHistory(error);
}

bool FileRenamer::execute(QVector<Change> changes, QString *error) const {
    if (protectedFolder(folderPath)) {
        if (error) *error = ng::text("System, installation and drive-root folders are protected.", "پوشه‌های سیستمی، محل نصب و ریشه درایو محافظت می‌شوند.");
        return false;
    }
    if (error) error->clear();
    QDir dir(folderPath);
    const QString journalPath = dir.filePath(".namegenie-recovery.json");
    if (QFileInfo::exists(journalPath) || QFileInfo(journalPath).isSymLink()) {
        if (error) *error = ng::text("An incomplete operation journal exists. Inspect it before continuing.", "گزارش عملیات ناقص وجود دارد؛ قبل از ادامه آن را بررسی کنید.");
        return false;
    }
    QSet<QString> sources, targets, foldedSources;
    for (const auto &change : changes) {
        if (foldedSources.contains(change.original.toCaseFolded())) {
            if (error) *error = ng::text("Case-insensitive source collision", "تداخل نام مبدأ بدون توجه به بزرگی و کوچکی حروف");
            return false;
        }
        foldedSources.insert(change.original.toCaseFolded());
        const QFileInfo info(dir.filePath(change.original));
        if (!info.isFile() || info.isSymLink()) {
            if (error) *error = ng::text("Source file is missing or invalid: %1", "فایل مبدا موجود نیست یا معتبر نیست: %1").arg(change.original);
            return false;
        }
        if (change.digest.isEmpty() || fingerprint(info.absoluteFilePath()) != change.digest) {
            if (error) *error = ng::text("File contents changed or cannot be read: %1", "محتوای فایل تغییر کرده است یا قابل خواندن نیست: %1").arg(change.original);
            return false;
        }
        sources.insert(change.original);
    }
    for (const auto &entry : dir.entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
        if (!sources.contains(entry)) targets.insert(entry.toCaseFolded());
    for (const auto &change : changes) {
        const auto key = change.target.toCaseFolded();
        if (targets.contains(key)) {
            if (error) *error = ng::text("Destination is occupied: %1", "مقصد اشغال شده است: %1").arg(change.target);
            return false;
        }
        targets.insert(key);
    }
    if (changes.size() > 10000) {
        if (error) *error = ng::text("Batch exceeds recovery entry limit", "تعداد فایل‌ها از ظرفیت بازیابی بیشتر است.");
        return false;
    }
    // Until recovery supports cycles and case-only renames, do not create
    // transactions that the recovery engine cannot safely reverse.
    for (const auto &change : changes) {
        if (foldedSources.contains(change.target.toCaseFolded())) {
            if (error) *error = ng::text("Overlapping or case-only rename requires unsupported recovery mode", "تغییر نام هم‌پوشان یا تغییر صرفاً بزرگی و کوچکی حروف پشتیبانی نمی‌شود.");
            return false;
        }
    }
    QJsonArray entries;
    for (auto &change : changes) {
        do {
            change.temporary = QStringLiteral(".namegenie-%1.tmp").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
        } while (dir.exists(change.temporary));
        entries.append(QJsonObject{{"original", change.original}, {"target", change.target},
            {"temporary", change.temporary}, {"sha256", QString::fromLatin1(change.digest.toHex())}});
    }
    FileRenamer prior(folderPath);
    if (!prior.restoreSnapshot(historySnapshot(), error)) return false;
    const QByteArray journalData = QJsonDocument(QJsonObject{{"schemaVersion", 1}, {"folder", dir.absolutePath()}, {"entries", entries}, {"historyBefore", QString::fromLatin1(historySnapshot().toBase64())}}).toJson();
    if (journalData.size() > 16 * 1024 * 1024) {
        if (error) *error = ng::text("Recovery journal exceeds safe size limit", "حجم گزارش بازیابی از حد مجاز بیشتر است.");
        return false;
    }
    QFile journal(journalPath);
    if (!journal.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        if (error) *error = journal.errorString();
        return false;
    }
    if (journal.write(journalData) != journalData.size() || !journal.flush()) {
        journal.close();
        if (error) *error = ng::text("Could not write the recovery journal; no files were renamed.", "ثبت گزارش بازیابی ناموفق بود؛ هیچ فایلی تغییر نام نیافت.");
        return false;
    }
    journal.close();
    int staged = 0, completed = 0;
    for (auto &change : changes) {
        const QFileInfo source(dir.filePath(change.original));
        if (!source.isFile() || source.isSymLink() || fingerprint(source.absoluteFilePath()) != change.digest ||
            !QFile::rename(dir.filePath(change.original), dir.filePath(change.temporary))) goto rollback;
        ++staged;
    }
    for (auto &change : changes) {
        const QFileInfo stagedFile(dir.filePath(change.temporary));
        if (!stagedFile.isFile() || stagedFile.isSymLink() ||
            fingerprint(stagedFile.absoluteFilePath()) != change.digest ||
            !QFile::rename(stagedFile.absoluteFilePath(), dir.filePath(change.target))) goto rollback;
        ++completed;
    }
    return true;
rollback:
    bool restored = true;
    for (int i = completed - 1; i >= 0; --i)
        restored = QFile::rename(dir.filePath(changes[i].target), dir.filePath(changes[i].temporary)) && restored;
    for (int i = staged - 1; i >= 0; --i)
        restored = QFile::rename(dir.filePath(changes[i].temporary), dir.filePath(changes[i].original)) && restored;
    if (restored) QFile::remove(journalPath);
    if (error) *error = restored ? ng::text("Rename failed and files were restored.", "تغییر نام ناموفق بود و فایل‌ها بازگردانده شدند.")
                           : ng::text("Rollback was incomplete; inspect the folder.", "بازگردانی کامل نشد؛ فایل‌های پوشه را بررسی کنید.");
    return false;
}

QByteArray FileRenamer::historySnapshot() const {
    auto encode = [](const QVector<QVector<Change>> &stack) {
        QJsonArray batches;
        for (const auto &batch : stack) {
            QJsonArray entries;
            for (const auto &change : batch) {
                entries.append(QJsonObject{
                    {"original", change.original},
                    {"target", change.target},
                    {"sha256", QString::fromLatin1(change.digest.toHex())}
                });
            }
            batches.append(entries);
        }
        return batches;
    };
    QJsonObject root{
        {"schemaVersion", 1},
        {"folder", QDir(folderPath).absolutePath()},
        {"undo", encode(undoStack)},
        {"redo", encode(redoStack)}
    };
    return QJsonDocument(root).toJson();
}

bool FileRenamer::exportHistory(const QString &path, QString *error) const {
    if (error) error->clear();
    if (QFileInfo::exists(path) || QFileInfo(path).isSymLink()) {
        if (error) *error = ng::text("Choose a new filename for the report.", "برای گزارش یک نام جدید انتخاب کنید.");
        return false;
    }
    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    const QByteArray data = historySnapshot();
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
        if (error) *error = file.errorString();
        return false;
    }
    return true;
}

bool FileRenamer::importHistory(const QString &path, QString *error) {
    const QFileInfo journal(QDir(folderPath).filePath(".namegenie-recovery.json"));
    if (journal.exists() || journal.isSymLink()) {
        if (error) *error = ng::text("Resolve recovery journal before importing history", "پیش از ورود تاریخچه، گزارش بازیابی را بررسی و رفع کنید.");
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > 16 * 1024 * 1024) {
        if (error) *error = ng::text("Cannot read history report", "خواندن گزارش تاریخچه ممکن نیست.");
        return false;
    }
    return restoreSnapshot(file.readAll(), error);
}

bool FileRenamer::restoreSnapshot(const QByteArray &data, QString *error) {
    if (error) error->clear();
    auto fail = [&]() {
        if (error) *error = ng::text("The report is invalid or belongs to another folder.", "گزارش نامعتبر است یا به پوشه دیگری تعلق دارد.");
        return false;
    };
    if (data.size() > 16 * 1024 * 1024) return fail();
    QJsonParseError parse;
    const auto doc = QJsonDocument::fromJson(data, &parse);
    if (parse.error != QJsonParseError::NoError || !doc.isObject()) return fail();
    const auto root = doc.object();
    if (root.value("schemaVersion").toInt() != 1 ||
        root.value("folder").toString() != QDir(folderPath).absolutePath()) return fail();
    auto validName = [](const QString &name) {
        return !name.isEmpty() && name != "." && name != ".." &&
            !name.contains(QRegularExpression(QStringLiteral(R"([/\\:*?"<>|\x00-\x1f])"))) &&
            !name.endsWith(' ') && !name.endsWith('.') &&
            !name.startsWith(".namegenie-", Qt::CaseInsensitive) &&
            !QRegularExpression(QStringLiteral(R"(^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\.|$))"),
                QRegularExpression::CaseInsensitiveOption).match(name).hasMatch();
    };
    auto decode = [&](const QJsonValue &value, QVector<QVector<Change>> &stack) {
        if (!value.isArray() || value.toArray().size() > 1000) return false;
        for (const auto &batchValue : value.toArray()) {
            if (!batchValue.isArray() || batchValue.toArray().isEmpty() || batchValue.toArray().size() > 10000) return false;
            QVector<Change> batch;
            QSet<QString> sources, targets;
            for (const auto &entry : batchValue.toArray()) {
                if (!entry.isObject()) return false;
                const auto obj = entry.toObject();
                const QString original = obj.value("original").toString();
                const QString target = obj.value("target").toString();
                const QString hex = obj.value("sha256").toString();
                if (!validName(original) || !validName(target) || original == target ||
                    !QRegularExpression("^[0-9a-fA-F]{64}$").match(hex).hasMatch() ||
                    sources.contains(original.toCaseFolded()) || targets.contains(target.toCaseFolded())) return false;
                sources.insert(original.toCaseFolded());
                targets.insert(target.toCaseFolded());
                batch.append({original, target, QString(), QByteArray::fromHex(hex.toLatin1())});
            }
            stack.append(batch);
        }
        return true;
    };
    QVector<QVector<Change>> importedUndo, importedRedo;
    if (!decode(root.value("undo"), importedUndo) || !decode(root.value("redo"), importedRedo)) return fail();
    undoStack = importedUndo;
    redoStack = importedRedo;
    return true;
}

QStringList FileRenamer::inspectRecovery(QString *error) const {
    if (error) error->clear();
    QDir dir(folderPath);
    const QString path = dir.filePath(".namegenie-recovery.json");
    auto fail = [&]() -> QStringList {
        if (error) *error = ng::text("The recovery journal is invalid or unreadable.", "گزارش بازیابی نامعتبر یا غیرقابل خواندن است.");
        return {};
    };
    QFile file(path);
    if (QFileInfo(path).isSymLink() || !file.open(QIODevice::ReadOnly) ||
        file.size() > 16 * 1024 * 1024) return fail();
    QJsonParseError parse;
    const auto doc = QJsonDocument::fromJson(file.readAll(), &parse);
    if (parse.error != QJsonParseError::NoError || !doc.isObject()) return fail();
    const auto root = doc.object();
    if (root.value("schemaVersion").toInt() != 1 ||
        root.value("folder").toString() != dir.absolutePath() ||
        !root.value("entries").isArray()) return fail();
    const auto entries = root.value("entries").toArray();
    if (entries.isEmpty() || entries.size() > 10000) return fail();
    QStringList report;
    QSet<QString> temps;
    const QRegularExpression invalid(QStringLiteral(R"([/\\:*?"<>|\x00-\x1f])"));
    const QRegularExpression temporaryPattern(QStringLiteral(R"(^\.namegenie-[0-9a-fA-F-]{36}\.tmp$)"));
    const QRegularExpression hexPattern("^[0-9a-fA-F]{64}$");
    for (const auto &entry : entries) {
        if (!entry.isObject()) return fail();
        const auto obj = entry.toObject();
        const QString original = obj.value("original").toString();
        const QString target = obj.value("target").toString();
        const QString temporary = obj.value("temporary").toString();
        const QString hex = obj.value("sha256").toString();
        for (const auto &name : {original, target}) {
            if (name.isEmpty() || name == "." || name == ".." ||
                name.endsWith('.') || name.endsWith(' ') || invalid.match(name).hasMatch()) return fail();
        }
        if (!temporaryPattern.match(temporary).hasMatch() || temps.contains(temporary.toCaseFolded()) ||
            !hexPattern.match(hex).hasMatch()) return fail();
        temps.insert(temporary.toCaseFolded());
        const auto digest = QByteArray::fromHex(hex.toLatin1());
        QStringList matches;
        for (const auto &name : {original, temporary, target}) {
            const QFileInfo info(dir.filePath(name));
            if (info.isFile() && !info.isSymLink() && fingerprint(info.absoluteFilePath()) == digest)
                matches << name;
        }
        matches.removeDuplicates();
        report << QStringLiteral("%1 → %2 | %3").arg(original, target,
            matches.size() == 1 ? matches.first() :
            matches.isEmpty() ? ng::text("Missing or modified", "یافت نشد یا تغییر کرده") :
            ng::text("Ambiguous: %1", "مبهم: %1").arg(matches.join(", ")));
    }
    return report;
}

bool FileRenamer::recoverStagedFiles(QString *error) {
    if (protectedFolder(folderPath)) {
        if (error) *error = ng::text("System, installation and drive-root folders are protected.", "پوشه‌های سیستمی، محل نصب و ریشه درایو محافظت می‌شوند.");
        return false;
    }
    QString inspectionError;
    if (inspectRecovery(&inspectionError).isEmpty() || !inspectionError.isEmpty()) {
        if (error) *error = inspectionError;
        return false;
    }
    auto fail = [&](const QString &message) {
        if (error) *error = message;
        return false;
    };
    QDir dir(folderPath);
    const QString path = dir.filePath(".namegenie-recovery.json");
    QFile file(path);
    if (QFileInfo(path).isSymLink() || !file.open(QIODevice::ReadOnly) ||
        file.size() > 16 * 1024 * 1024)
        return fail(ng::text("Cannot read recovery manifest", "خواندن گزارش بازیابی ممکن نیست."));
    const auto root = QJsonDocument::fromJson(file.readAll()).object();
    file.close();
    if (root.value("schemaVersion").toInt() != 1 || root.value("folder").toString() != dir.absolutePath())
        return fail(ng::text("Invalid recovery manifest", "گزارش بازیابی نامعتبر است."));
    const auto entries = root.value("entries").toArray();
    if (entries.isEmpty() || entries.size() > 10000)
        return fail(ng::text("Invalid recovery entries", "ورودی‌های گزارش بازیابی نامعتبرند."));
    const QRegularExpression invalid(QStringLiteral(R"([/\\:*?"<>|\x00-\x1f])"));
    const QRegularExpression reserved(QStringLiteral(R"(^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\.|$))"), QRegularExpression::CaseInsensitiveOption);
    const QRegularExpression temporaryPattern(QStringLiteral(R"(^\.namegenie-[0-9a-fA-F-]{36}\.tmp$)"));
    const QRegularExpression hexPattern("^[0-9a-fA-F]{64}$");
    FileRenamer prior(folderPath);
    if (root.contains("historyBefore")) {
        if (!root.value("historyBefore").isString() || !prior.restoreSnapshot(QByteArray::fromBase64(root.value("historyBefore").toString().toLatin1()), error))
            return fail(ng::text("Invalid pre-operation history; no files changed", "تاریخچه پیش از عملیات نامعتبر است؛ هیچ فایلی تغییر نکرد."));
    } else if (historyCommit) {
        return fail(ng::text("Legacy journal requires manual reconciliation; no files changed", "گزارش قدیمی نیازمند بررسی دستی است؛ هیچ فایلی تغییر نکرد."));
    }
    QVector<Change> pending, verified;
    QSet<QString> finalSources;
    QSet<QString> originals, targets, temps, occupied;
    for (const auto &name : dir.entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
        occupied.insert(name.toCaseFolded());
    for (const auto &entry : entries) {
        const auto obj = entry.toObject();
        Change c{obj.value("original").toString(), obj.value("target").toString(), obj.value("temporary").toString(), {}};
        const auto hex = obj.value("sha256").toString();
        for (const auto &name : {c.original, c.target})
            if (name.isEmpty() || name.endsWith('.') || name.endsWith(' ') ||
                invalid.match(name).hasMatch() || reserved.match(name).hasMatch() ||
                name.startsWith(".namegenie-", Qt::CaseInsensitive))
                return fail(ng::text("Unsafe recovery filename", "نام فایل بازیابی ناامن است."));
        if (!temporaryPattern.match(c.temporary).hasMatch() || !hexPattern.match(hex).hasMatch() ||
            originals.contains(c.original.toCaseFolded()) || targets.contains(c.target.toCaseFolded()) ||
            temps.contains(c.temporary.toCaseFolded()))
            return fail(ng::text("Invalid or duplicate recovery entry", "ورودی بازیابی نامعتبر یا تکراری است."));
        originals.insert(c.original.toCaseFolded());
        targets.insert(c.target.toCaseFolded());
        temps.insert(c.temporary.toCaseFolded());
        c.digest = QByteArray::fromHex(hex.toLatin1());
        verified.append(c);
        const QFileInfo original(dir.filePath(c.original)), temp(dir.filePath(c.temporary));
        const QFileInfo finalFile(dir.filePath(c.target));
        const bool distinctTarget = c.target.toCaseFolded() != c.original.toCaseFolded();
        if (distinctTarget && occupied.contains(c.target.toCaseFolded())) {
            if (occupied.contains(c.original.toCaseFolded()) || occupied.contains(c.temporary.toCaseFolded()) ||
                !finalFile.isFile() || finalFile.isSymLink() || fingerprint(finalFile.absoluteFilePath()) != c.digest)
                return fail(ng::text("Ambiguous final destination; manual inspection required", "مقصد نهایی مبهم است؛ بررسی دستی لازم است."));
            finalSources.insert(c.target.toCaseFolded());
            pending.append(c);
            continue;
        }
        if (original.isFile() && !original.isSymLink() && fingerprint(original.absoluteFilePath()) == c.digest &&
            !occupied.contains(c.temporary.toCaseFolded())) continue;
        if (occupied.contains(c.original.toCaseFolded()) || !temp.isFile() || temp.isSymLink() ||
            fingerprint(temp.absoluteFilePath()) != c.digest)
            return fail(ng::text("Ambiguous recovery state; no files changed", "وضعیت بازیابی مبهم است؛ هیچ فایلی تغییر نکرد."));
        pending.append(c);
    }
    // Reject overlapping rename chains for this conservative recovery mode.
    for (const auto &key : targets)
        if (originals.contains(key)) return fail(ng::text("Overlapping recovery chain; manual inspection required", "زنجیره بازیابی هم‌پوشان است؛ بررسی دستی لازم است."));
    for (const auto &c : pending) {
        if (finalSources.contains(c.target.toCaseFolded())) {
            const QFileInfo source(dir.filePath(c.target));
            if (!source.isFile() || source.isSymLink() || fingerprint(source.absoluteFilePath()) != c.digest ||
                !QFile::rename(source.absoluteFilePath(), dir.filePath(c.temporary)))
                return fail(ng::text("Final-file staging interrupted; manifest retained", "آماده‌سازی فایل نهایی متوقف شد؛ گزارش حفظ شد."));
        }
    }
    for (const auto &c : pending) {
        const QFileInfo temp(dir.filePath(c.temporary));
        if (!temp.isFile() || temp.isSymLink() || fingerprint(temp.absoluteFilePath()) != c.digest ||
            !QFile::rename(temp.absoluteFilePath(), dir.filePath(c.original)))
            return fail(ng::text("Recovery interrupted; manifest retained for inspection", "بازیابی متوقف شد؛ گزارش برای بررسی حفظ شد."));
    }
    // Only finalize a fully restored pre-operation state.
    for (const auto &c : verified) {
        const QFileInfo original(dir.filePath(c.original)), temp(dir.filePath(c.temporary));
        if (!original.isFile() || original.isSymLink() ||
            fingerprint(original.absoluteFilePath()) != c.digest || temp.exists() || temp.isSymLink())
            return fail(ng::text("Final verification failed; manifest retained", "اعتبارسنجی نهایی ناموفق بود؛ گزارش حفظ شد."));
    }
    // Restore the pre-operation history even if SQLite had already committed.
    if (root.contains("historyBefore")) {
        const auto before = QByteArray::fromBase64(root.value("historyBefore").toString().toLatin1());
        if (!restoreSnapshot(before, error)) return false;
        if (historyCommit && !historyCommit(historySnapshot(), error)) return false;
    } else if (historyCommit) {
        return fail(ng::text("Legacy journal has no history snapshot; manual reconciliation required", "گزارش قدیمی فاقد تاریخچه است؛ بررسی دستی لازم است."));
    }
    if (!QFile::remove(path))
        return fail(ng::text("Files restored, but recovery manifest could not be removed", "فایل‌ها بازیابی شدند، اما گزارش بازیابی حذف نشد."));
    if (error) error->clear();
    return true;
}

bool FileRenamer::finishHistory(QString *error) {
    const QString path = QDir(folderPath).filePath(".namegenie-recovery.json");
    FileRenamer validated(folderPath);
    if (!validated.restoreSnapshot(historySnapshot(), error)) {
        if (error) *error = ng::text("History exceeds validation limits; recovery manifest retained", "تاریخچه از محدودیت اعتبارسنجی فراتر رفت؛ گزارش بازیابی حفظ شد.");
        return false;
    }
    if (historyCommit && !historyCommit(historySnapshot(), error)) {
        if (error) *error = ng::text("Files renamed, history commit failed; recovery manifest retained: ", "نام فایل‌ها تغییر کرد اما ثبت تاریخچه ناموفق بود؛ گزارش حفظ شد: ") + *error;
        return false;
    }
    if (!QFile::remove(path)) {
        if (error) *error = ng::text("Files renamed and history updated, but manifest cleanup failed.", "نام فایل‌ها و تاریخچه به‌روزرسانی شد، اما پاک‌سازی گزارش ناموفق بود.");
        return false;
    }
    return true;
}
