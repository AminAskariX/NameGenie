#pragma once
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QSet>

namespace ng {
inline bool validRules(const QJsonObject &o) {
    for (const auto &key : {"prefix","suffix","search","replacement","filter"})
        if (!o.value(key).isString() || o.value(key).toString().size() > 4096) return false;
    for (const auto &key : {"regex","normalize","numbered","ascending"})
        if (!o.value(key).isBool()) return false;
    const auto start = o.value("start"), digits = o.value("digits");
    return start.isDouble() && start.toInt(-1) >= 0 && start.toInt(-1) <= 1000000000 &&
        digits.isDouble() && digits.toInt(-1) >= 1 && digits.toInt(-1) <= 12;
}
inline bool validPreset(const QJsonObject &o) {
    const QString name = o.value("name").toString();
    if (name.trimmed().isEmpty() || name.size() > 64 || !validRules(o)) return false;
    if (o.contains("scope")) {
        const auto mode=o.value("scope");
        if (!mode.isDouble() || mode.toDouble()!=mode.toInt(-1) || mode.toInt(-1)<0 || mode.toInt(-1)>2) return false;
    }
    return !o.contains("folderRules") || (o.value("folderRules").isObject() && validRules(o.value("folderRules").toObject()));
}
inline QJsonArray readPresets(const QByteArray &data) {
    if (data.size() > 1024 * 1024) return {};
    const auto doc = QJsonDocument::fromJson(data);
    if (!doc.isArray()) return {};
    QJsonArray result;
    QSet<QString> names;
    for (const auto &entry : doc.array()) {
        const auto o = entry.toObject();
        const auto key = o.value("name").toString().toCaseFolded();
        if (result.size() >= 50) break;
        if (!validPreset(o) || names.contains(key)) continue;
        names.insert(key);
        result.append(o);
    }
    return result;
}
}
