#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRegularExpression>
#include <QVersionNumber>
#include <QCryptographicHash>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QStandardPaths>
#include <QDir>
#include <QUrl>
#include <memory>
#include <functional>
#include "Localization.h"

namespace ng {
struct ReleaseAsset {
    QString version;
    QString name;
    QUrl url;
    QByteArray digest;
    qint64 size = 0;
    bool valid() const { return !version.isEmpty() && !digest.isEmpty() && size > 0 && url.isValid(); }
};
inline bool parseStableRelease(const QByteArray &json, const QString &assetName, ReleaseAsset &out) {
    out = {};
    QJsonParseError err;
    const auto doc = QJsonDocument::fromJson(json, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) return false;
    const auto root = doc.object();
    const QString tag = root.value("tag_name").toString();
    if (!QRegularExpression("^v(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)$").match(tag).hasMatch() ||
        !root.value("draft").isBool() || !root.value("prerelease").isBool() ||
        root.value("draft").toBool() || root.value("prerelease").toBool()) return false;
    if (assetName != "NameGenie-Setup-x64.exe" && assetName != "NameGenie-windows-x64.zip") return false;
    for (const auto &value : root.value("assets").toArray()) {
        const auto asset = value.toObject();
        if (asset.value("name").toString() != assetName) continue;
        const QString expected = QStringLiteral("https://github.com/AminAskariX/NameGenie/releases/download/") + tag + "/" + assetName;
        const QString digest = asset.value("digest").toString();
        const qint64 size = qint64(asset.value("size").toDouble());
        if (asset.value("state").toString() != "uploaded" || asset.value("browser_download_url").toString() != expected ||
            !QRegularExpression("^sha256:[0-9a-fA-F]{64}$").match(digest).hasMatch() ||
            size < 1 || size > 256LL * 1024 * 1024) return false;
        out = {tag.mid(1), assetName, QUrl(expected), QByteArray::fromHex(digest.mid(7).toLatin1()), size};
        return true;
    }
    return false;
}
inline bool newerVersion(const QString &candidate, const QString &current) {
    return QVersionNumber::compare(QVersionNumber::fromString(candidate), QVersionNumber::fromString(current)) > 0;
}

class UpdateClient : public QObject {
public:
    explicit UpdateClient(QObject *parent = nullptr) : QObject(parent), network(this) {}
    bool busy() const { return active != nullptr; }
    void check(const QString &assetName, std::function<void(ReleaseAsset, QString)> done) {
        if (busy()) return;
        QNetworkRequest req(QUrl("https://api.github.com/repos/AminAskariX/NameGenie/releases/latest"));
        req.setRawHeader("Accept", "application/vnd.github+json");
        req.setRawHeader("User-Agent", "NameGenie-updater");
        req.setTransferTimeout(15000);
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        auto *reply = network.get(req);
        active = reply;
        auto data = std::make_shared<QByteArray>();
        connect(reply, &QNetworkReply::readyRead, this, [reply, data]() {
            data->append(reply->readAll());
            if (data->size() > 2 * 1024 * 1024) reply->abort();
        });
        connect(reply, &QNetworkReply::finished, this, [this,reply,data,assetName,done]() {
            active = nullptr;
            data->append(reply->readAll());
            ReleaseAsset result;
            const bool ok = reply->error() == QNetworkReply::NoError &&
                reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200 &&
                data->size() <= 2 * 1024 * 1024 && parseStableRelease(*data, assetName, result);
            reply->deleteLater();
            done(result, ok ? QString() : text("Could not verify the latest release. Check your connection or visit GitHub.", "تأیید آخرین نسخه ممکن نشد. اتصال اینترنت را بررسی کنید یا به گیت‌هاب مراجعه کنید."));
        });
    }
    void download(const ReleaseAsset &asset, std::function<void(qint64,qint64)> progress,
                  std::function<void(QString,QString)> done) {
        if (busy() || !asset.valid()) return;
        const QString downloads = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
        if (downloads.isEmpty() || !QDir().mkpath(downloads)) {
            done({}, text("Downloads folder unavailable.", "پوشه دانلود در دسترس نیست."));
            return;
        }
        auto dir = std::make_shared<QTemporaryDir>(QDir(downloads).filePath("NameGenie-update-XXXXXX"));
        if (!dir->isValid()) { done({}, text("Cannot create update folder.", "ایجاد پوشه به‌روزرسانی ممکن نیست.")); return; }
        const QString path = QDir(dir->path()).filePath(asset.name);
        auto file = std::make_shared<QSaveFile>(path);
        file->setDirectWriteFallback(false);
        if (!file->open(QIODevice::WriteOnly)) { done({}, text("Cannot save update.", "ذخیره به‌روزرسانی ممکن نیست.")); return; }
        auto hash = std::make_shared<QCryptographicHash>(QCryptographicHash::Sha256);
        auto received = std::make_shared<qint64>(0);
        auto failed = std::make_shared<bool>(false);
        QNetworkRequest req(asset.url);
        req.setRawHeader("User-Agent", "NameGenie-updater");
        req.setTransferTimeout(30000);
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::UserVerifiedRedirectPolicy);
        auto *reply = network.get(req);
        active = reply;
        connect(reply, &QNetworkReply::redirected, this, [reply,failed](const QUrl &to) {
            const QString host = to.host().toLower();
            if (to.scheme() == "https" && to.userInfo().isEmpty() && (to.port() == -1 || to.port() == 443) &&
                (host == "github.com" || host == "release-assets.githubusercontent.com" || host == "objects.githubusercontent.com" || host == "github-releases.githubusercontent.com")) {
                reply->redirectAllowed();
            } else { *failed = true; reply->abort(); }
        });
        auto drain = [reply,file,hash,received,failed,asset]() {
            const auto part = reply->readAll();
            if (part.isEmpty() || *failed) return;
            *received += part.size();
            if (*received > asset.size || file->write(part) != part.size()) {
                *failed = true; reply->abort(); return;
            }
            hash->addData(part);
        };
        connect(reply, &QNetworkReply::readyRead, this, drain);
        connect(reply, &QNetworkReply::downloadProgress, this, [progress,asset](qint64 n, qint64) { progress(n, asset.size); });
        connect(reply, &QNetworkReply::finished, this, [this,reply,file,hash,received,failed,asset,dir,path,done,drain]() {
            drain();
            active = nullptr;
            const bool ok = !*failed && reply->error() == QNetworkReply::NoError &&
                reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200 &&
                *received == asset.size && hash->result() == asset.digest && file->commit();
            reply->deleteLater();
            if (ok) { dir->setAutoRemove(false); done(path, {}); }
            else { file->cancelWriting(); done({}, text("Download failed or SHA-256 did not match. No update was installed.", "دانلود ناموفق بود یا SHA-256 مطابقت نداشت. هیچ به‌روزرسانی نصب نشد.")); }
        });
    }
private:
    QNetworkAccessManager network;
    QNetworkReply *active = nullptr;
};
}
