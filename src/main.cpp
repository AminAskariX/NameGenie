#include <QApplication>
#include <QFileDialog>
#include <QMainWindow>
#include <QMessageBox>
#include <memory>
#include <QFormLayout>
#include <QSpinBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QAction>
#include <QToolBar>
#include <QKeySequence>
#include "FileRenamer.h"
#include "HistoryStore.h"
#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include <QLockFile>
#include <QTemporaryDir>
#include <QTimer>
#include "ui_NameGenie.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("NameGenie");
    QMainWindow window;
    const bool smokeTest = app.arguments().contains(QStringLiteral("--smoke-test"));
    QTemporaryDir smokeDir;
    if (smokeTest && !smokeDir.isValid()) return 2;
    const QString dataDir = smokeTest ? smokeDir.path() : QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dataDir);
    QLockFile lock(QDir(dataDir).filePath("history.lock"));
    if (!lock.tryLock(0)) {
        if (smokeTest) return 3;
        QMessageBox::warning(nullptr, "NameGenie", "نمونه دیگری از برنامه فعال است یا مسیر داده در دسترس نیست.");
        return 1;
    }
    HistoryStore store(QDir(dataDir).filePath("history.sqlite"));
    QString storageError;
    const bool storageReady = store.open(&storageError);
    if (smokeTest && !storageReady) return 4;
    if (!storageReady) QMessageBox::warning(&window, "NameGenie", "ذخیره خودکار تاریخچه در دسترس نیست: " + storageError);
    QString activeFolder;
    Ui::MainWindow ui;
    ui.setupUi(&window);
    auto *form = new QFormLayout;
    auto *search = new QLineEdit, *replacement = new QLineEdit, *filter = new QLineEdit;
    filter->setPlaceholderText("*.jpg;*.png");
    auto *regex = new QCheckBox("Regex"), *normalize = new QCheckBox("اصلاح فارسی"), *numbered = new QCheckBox("شماره‌گذاری");
    numbered->setChecked(true);
    auto *start = new QSpinBox, *padding = new QSpinBox;
    start->setRange(0, 1000000000); start->setValue(1);
    padding->setRange(1, 12);
    form->addRow("جست‌وجو", search); form->addRow("جایگزینی", replacement);
    form->addRow("فیلتر", filter); form->addRow(regex); form->addRow(normalize);
    form->addRow(numbered); form->addRow("شروع", start); form->addRow("تعداد ارقام", padding);
    ui.verticalLayout->insertLayout(4, form);
    window.resize(900, 850);
    std::unique_ptr<FileRenamer> renamer;
    QStringList preview;
    auto persist = [&]() {
        if (!storageReady || !renamer) return;
        QString error;
        if (!store.save(activeFolder, renamer->historySnapshot(), &error))
            QMessageBox::warning(&window, "NameGenie", "عملیات انجام شد اما ذخیره تاریخچه ناموفق بود؛ خروجی دستی بگیرید: " + error);
    };
    auto *toolbar = window.addToolBar("تاریخچه عملیات");
    auto *undo = toolbar->addAction("بازگردانی");
    auto *redo = toolbar->addAction("اجرای مجدد");
    auto *exportHistory = toolbar->addAction("خروجی تاریخچه JSON");
    auto *importHistory = toolbar->addAction("ورود تاریخچه JSON");
    auto *inspectRecovery = toolbar->addAction("بررسی بازیابی");
    auto *recover = toolbar->addAction("بازیابی عملیات ناقص");
    undo->setShortcut(QKeySequence::Undo);
    redo->setShortcut(QKeySequence::Redo);
    auto refreshHistory = [&]() {
        importHistory->setEnabled(bool(renamer));
        inspectRecovery->setEnabled(bool(renamer));
        recover->setEnabled(bool(renamer));
        undo->setEnabled(renamer && renamer->canUndo());
        redo->setEnabled(renamer && renamer->canRedo());
        exportHistory->setEnabled(renamer && (renamer->canUndo() || renamer->canRedo()));
    };
    refreshHistory();
    auto replay = [&](bool reverse) {
        if (!renamer) return;
        if (QMessageBox::question(&window, "NameGenie", reverse ? "آخرین عملیات بازگردانده شود؟" : "عملیات مجدداً اجرا شود؟") != QMessageBox::Yes) return;
        QString error;
        if (!(reverse ? renamer->undo(&error) : renamer->redo(&error)))
            QMessageBox::warning(&window, "NameGenie", error.isEmpty() ? "عملیاتی موجود نیست." : error);
        preview.clear();
        ui.previewList->clear();
        refreshHistory();
    };
    QObject::connect(recover, &QAction::triggered, [&]() {
        if (!renamer) return;
        if (QMessageBox::question(&window, "NameGenie", "فقط پس از بررسی گزارش مورد اعتماد ادامه دهید. فایل‌های موقت و نهایی معتبر به نام اولیه بازمی‌گردند؛ گزارش فقط پس از اعتبارسنجی نهایی حذف می‌شود. ادامه؟") != QMessageBox::Yes) return;
        QString error;
        if (!renamer->recoverStagedFiles(&error))
            QMessageBox::warning(&window, "NameGenie", error);
        else QMessageBox::information(&window, "NameGenie", "بازگردانی و اعتبارسنجی نهایی انجام شد؛ قفل بازیابی آزاد شد.");
        preview.clear();
        ui.previewList->clear();
        refreshHistory();
    });
    QObject::connect(inspectRecovery, &QAction::triggered, [&]() {
        if (!renamer) return;
        QString error;
        const auto report = renamer->inspectRecovery(&error);
        if (!error.isEmpty()) {
            QMessageBox::warning(&window, "NameGenie", error);
            return;
        }
        QMessageBox dialog(&window);
        dialog.setWindowTitle("NameGenie");
        dialog.setText("نتیجه بررسی فقط خواندنی است؛ هیچ فایلی تغییر نکرد.");
        dialog.setDetailedText(report.join("\n"));
        dialog.exec();
    });
    QObject::connect(importHistory, &QAction::triggered, [&]() {
        if (!renamer) return;
        const QString path = QFileDialog::getOpenFileName(&window, "ورود تاریخچه", QString(), "JSON (*.json)");
        if (path.isEmpty()) return;
        if (QMessageBox::question(&window, "NameGenie", "فقط گزارش مورد اعتماد را وارد کنید. تاریخچه فعلی جایگزین می‌شود؛ هیچ فایلی اکنون تغییر نام نمی‌یابد. ادامه؟") != QMessageBox::Yes) return;
        QString error;
        if (!renamer->importHistory(path, &error)) {
            QMessageBox::warning(&window, "NameGenie", error);
            return;
        }
        preview.clear();
        ui.previewList->clear();
        refreshHistory();
        persist();
        QMessageBox::information(&window, "NameGenie", "تاریخچه بارگذاری شد.");
    });
    QObject::connect(exportHistory, &QAction::triggered, [&]() {
        if (!renamer) return;
        const QString path = QFileDialog::getSaveFileName(&window, "ذخیره گزارش تاریخچه", "NameGenie-history.json", "JSON (*.json)");
        if (path.isEmpty()) return;
        QString error;
        if (!renamer->exportHistory(path, &error))
            QMessageBox::warning(&window, "NameGenie", error);
        else QMessageBox::information(&window, "NameGenie", "گزارش ذخیره شد؛ شامل مسیر پوشه و نام فایل‌هاست.");
    });
    QObject::connect(undo, &QAction::triggered, [&]() { replay(true); });
    QObject::connect(redo, &QAction::triggered, [&]() { replay(false); });
    QObject::connect(ui.selectFolderButton, &QPushButton::clicked, [&]() {
        const QString path = QFileDialog::getExistingDirectory(&window, "انتخاب پوشه");
        if (!path.isEmpty()) {
            activeFolder = QDir(path).absolutePath();
            renamer.reset(new FileRenamer(activeFolder));
            if (storageReady) renamer->setHistoryCommit([&](const QByteArray &snapshot, QString *error) {
                return store.save(activeFolder, snapshot, error);
            });
            if (storageReady) {
                QByteArray snapshot;
                QString error;
                if (!store.load(activeFolder, snapshot, &error) ||
                    (!snapshot.isEmpty() && !renamer->restoreSnapshot(snapshot, &error)))
                    QMessageBox::warning(&window, "NameGenie", "بازیابی تاریخچه ناموفق بود: " + error);
            }
            refreshHistory();
            preview.clear();
            ui.previewList->clear();
            ui.selectFolderButton->setText(path);
            const QFileInfo recovery(QDir(activeFolder).filePath(".namegenie-recovery.json"));
            if (recovery.exists() || recovery.isSymLink())
                QMessageBox::warning(&window, "NameGenie", "گزارش عملیات ناقص در پوشه وجود دارد. قبل از تغییر نام، فایل‌های اصلی و موقت را بررسی کنید. گزارش را بدون بررسی حذف نکنید.");
        }
    });
    auto configure = [&]() {
        renamer->setPrefix(ui.prefixInput->text());
        renamer->setSuffix(ui.suffixInput->text());
        renamer->setNumbering(ui.ascendingCheckbox->isChecked());
        renamer->setAdvanced(search->text(), replacement->text(), regex->isChecked(), filter->text(), start->value(), padding->value(), normalize->isChecked(), numbered->isChecked());
    };
    QObject::connect(ui.previewButton, &QPushButton::clicked, [&]() {
        if (!renamer) { QMessageBox::information(&window, "NameGenie", "ابتدا پوشه را انتخاب کنید."); return; }
        configure();
        QString error;
        preview = renamer->previewChanges(&error);
        ui.previewList->clear();
        ui.previewList->addItems(preview);
        if (!error.isEmpty()) QMessageBox::warning(&window, "NameGenie", error);
    });
    QObject::connect(ui.startRenamingButton, &QPushButton::clicked, [&]() {
        if (!renamer || preview.isEmpty()) { QMessageBox::information(&window, "NameGenie", "ابتدا پیش‌نمایش را ببینید."); return; }
        configure();
        QString error;
        if (renamer->previewChanges(&error) != preview) {
            preview.clear();
            QMessageBox::warning(&window, "NameGenie", error.isEmpty() ? "فایل‌ها یا تنظیمات تغییر کرده‌اند؛ پیش‌نمایش را تازه کنید." : error);
            return;
        }
        if (QMessageBox::question(&window, "تأیید تغییر نام", "نام فایل‌های نمایش‌داده‌شده تغییر کند؟") != QMessageBox::Yes) return;
        if (renamer->previewChanges(&error) != preview) {
            preview.clear();
            ui.previewList->clear();
            QMessageBox::warning(&window, "NameGenie", "فایل‌ها هنگام تأیید تغییر کرده‌اند؛ پیش‌نمایش را تازه کنید.");
            return;
        }
        if (!renamer->applyChanges(&error)) QMessageBox::warning(&window, "NameGenie", error);
        else QMessageBox::information(&window, "NameGenie", "تغییر نام انجام شد.");
        refreshHistory();
        preview.clear();
        ui.previewList->clear();
    });
    window.show();
    if (smokeTest) {
        QString error;
        QByteArray loaded;
        const QByteArray sample = QByteArrayLiteral("smoke-test");
        if (!store.save(dataDir, sample, &error) || !store.load(dataDir, loaded, &error) || loaded != sample) return 5;
        QTimer::singleShot(500, &app, &QApplication::quit);
    }
    return app.exec();
}
