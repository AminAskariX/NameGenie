#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QSpinBox>
#include <QComboBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QSplitter>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFrame>
#include <QMenu>
#include <QToolButton>
#include <QAction>
#include <QFileDialog>
#include <QMessageBox>
#include <QKeySequence>
#include <QStandardPaths>
#include <QSettings>
#include <QLocale>
#include <QStyleFactory>
#include <QPalette>
#include <QColor>
#include <QFont>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QTemporaryDir>
#include <QTimer>
#include <QSignalBlocker>
#include <QAbstractItemView>
#include <memory>
#include <QIcon>
#include <QPixmap>
#include <QDialog>
#include <QDialogButtonBox>
#include <QInputDialog>
#include <QDesktopServices>
#include <QProcess>
#include <QProgressBar>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QCryptographicHash>
#include <QSslSocket>
#include <QItemSelectionModel>
#include "Presets.h"
#include "UpdateClient.h"
#include "FileRenamer.h"
#include "HistoryStore.h"
#include "Localization.h"

using ng::text;

static void setAppearance(QApplication &app, bool dark) {
    const QColor bg(dark ? "#151A1D" : "#F3F5F5");
    const QColor surface(dark ? "#20272B" : "#FFFFFF");
    const QColor line(dark ? "#354147" : "#CDD7D8");
    const QColor ink(dark ? "#E5EBEC" : "#202E32");
    const QColor muted(dark ? "#A5B5B8" : "#566C70");
    const QColor accent(dark ? "#67C5B7" : "#0A7568");
    QPalette p;
    p.setColor(QPalette::Window, bg);
    p.setColor(QPalette::WindowText, ink);
    p.setColor(QPalette::Base, surface);
    p.setColor(QPalette::AlternateBase, bg);
    p.setColor(QPalette::Text, ink);
    p.setColor(QPalette::Button, surface);
    p.setColor(QPalette::ButtonText, ink);
    p.setColor(QPalette::Highlight, accent);
    p.setColor(QPalette::HighlightedText, dark ? QColor("#122524") : QColor("#FFFFFF"));
    p.setColor(QPalette::PlaceholderText, muted);
    p.setColor(QPalette::Disabled, QPalette::Text, muted);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, muted);
    app.setPalette(p);
    const QString css = QStringLiteral(
        "QMainWindow { background: %1; }"
        "QWidget#workspace { background: %1; }"
        "QFrame#pane { border: 1px solid %3; border-radius: 6px; background: %2; }"
        "QLabel#brand { font-size: 24px; font-weight: 700; color: %4; }"
        "QLabel#heading { font-size: 15px; font-weight: 650; color: %4; }"
        "QLabel#section { font-size: 13px; font-weight: 650; color: %4; }"
        "QLabel#muted { color: %5; }"
        "QLineEdit, QSpinBox, QComboBox { min-height: 28px; padding: 3px 7px; border: 1px solid %3; border-radius: 4px; background: %2; color: %4; }"
        "QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border: 1px solid %6; }"
        "QPushButton, QToolButton { min-height: 29px; padding: 4px 11px; border: 1px solid %3; border-radius: 4px; background: %2; color: %4; }"
        "QPushButton:hover, QToolButton:hover { border-color: %6; }"
        "QPushButton:focus, QToolButton:focus { border: 2px solid %6; }"
        "QPushButton#primary { background: %6; color: %7; border-color: %6; font-weight: 650; }"
        "QPushButton:disabled, QToolButton:disabled, QPushButton#primary:disabled { background: %1; color: %5; border-color: %3; }"
        "QTableWidget { gridline-color: %3; border: 1px solid %3; background: %2; alternate-background-color: %1; }"
        "QHeaderView::section { border: 0; border-bottom: 1px solid %3; padding: 9px; background: %1; color: %4; font-weight: 650; }"
        "QTableWidget::item { padding: 5px; }"
        "QSplitter::handle { background: transparent; }"
        "QScrollArea { border: 0; background: %2; }"
        "QToolTip { color: %4; background: %2; border: 1px solid %3; }"
    ).arg(bg.name(), surface.name(), line.name(), ink.name(), muted.name(), accent.name(),
           dark ? QStringLiteral("#102724") : QStringLiteral("#FFFFFF"));
    app.setStyleSheet(css);
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("NameGenie");
    app.setWindowIcon(QIcon(":/brand/namegenie.png"));
    app.setStyle(QStyleFactory::create("Fusion"));
#ifdef Q_OS_WIN
    app.setFont(QFont(QStringLiteral("Segoe UI"), 10));
#endif
    const auto args = app.arguments();
    const bool smokeTest = args.contains(QStringLiteral("--smoke-test"));
    QStringList requestedFiles;
    for (int i = 1; i < args.size(); ++i)
        if (!args.at(i).startsWith("--")) requestedFiles.append(args.at(i));
    QTemporaryDir smokeDir;
    if (smokeTest && !smokeDir.isValid()) return 2;
    const QString dataDir = smokeTest ? smokeDir.path() : QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (dataDir.isEmpty() || !QDir().mkpath(dataDir)) return 2;
    QSettings prefs(QDir(dataDir).filePath("preferences.ini"), QSettings::IniFormat);
    QSettings installed(QDir(app.applicationDirPath()).filePath("installer-language.ini"), QSettings::IniFormat);
    QString initial = prefs.value("language", installed.value("language",
        QLocale::system().language() == QLocale::Persian ? "fa" : "en")).toString();
    QString expected;
    for (const auto &arg : args) {
        if (arg == "--language=fa") initial = "fa";
        else if (arg == "--language=en") initial = "en";
        else if (arg.startsWith("--expect-language=")) expected = arg.mid(QStringLiteral("--expect-language=").size());
    }
    ng::persian() = initial == "fa";
    if (smokeTest && !expected.isEmpty() && expected != (ng::persian() ? "fa" : "en")) return 6;
    ng::WidgetTranslator translator;
    if (ng::persian()) app.installTranslator(&translator);
    app.setLayoutDirection(ng::persian() ? Qt::RightToLeft : Qt::LeftToRight);
    QString version = QStringLiteral("0.3.0");
    QFile versionFile(QDir(app.applicationDirPath()).filePath("release-version.txt"));
    if (versionFile.open(QIODevice::ReadOnly)) {
        const auto candidate = QString::fromUtf8(versionFile.read(64)).trimmed();
        if (!candidate.isEmpty()) version = candidate;
    }
    app.setApplicationVersion(version);
    const bool dark = args.contains("--dark") || prefs.value("theme", "light").toString() == "dark";
    setAppearance(app, dark);

    QMainWindow window;
    const QString serverName = "NameGenie-" + QString::fromLatin1(
        QCryptographicHash::hash(dataDir.toUtf8(), QCryptographicHash::Sha256).toHex().left(24));
    QLockFile lock(QDir(dataDir).filePath("history.lock"));
    if (!lock.tryLock(0)) {
        if (smokeTest) return 3;
        if (!requestedFiles.isEmpty()) {
            QJsonArray list;
            for (const auto &path : requestedFiles) list.append(path);
            const auto payload = QJsonDocument(list).toJson(QJsonDocument::Compact) + '\n';
            if (payload.size() <= 1024 * 1024) {
                QLocalSocket socket;
                socket.connectToServer(serverName);
                if (socket.waitForConnected(1000)) {
                    socket.write(payload);
                    socket.flush();
                    if ((socket.bytesToWrite() == 0 || socket.waitForBytesWritten(1000)) &&
                        (socket.bytesAvailable() || socket.waitForReadyRead(2500)) && socket.readAll().trimmed() == "OK") return 0;
                }
            }
        }
        QMessageBox::warning(&window, "NameGenie", text("Another instance is active or busy. Close its dialog and try again.",
            "نمونه دیگری از برنامه فعال یا مشغول است. پنجره محاوره‌ای آن را ببندید و دوباره تلاش کنید."));
        return 1;
    }
    HistoryStore store(QDir(dataDir).filePath("history.sqlite"));
    QString storageError;
    const bool storageReady = store.open(&storageError);
    if (smokeTest && !storageReady) return 4;
    if (!storageReady) QMessageBox::warning(&window, "NameGenie", text("Local history is unavailable: ", "ذخیره محلی تاریخچه در دسترس نیست: ") + storageError);

    auto *root = new QWidget;
    root->setObjectName("workspace");
    auto *layout = new QVBoxLayout(root);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(12);
    window.setCentralWidget(root);
    auto label = [](const char *name = "") {
        auto *l = new QLabel;
        if (*name) l->setObjectName(name);
        return l;
    };
    auto button = [](const char *name = "") {
        auto *b = new QPushButton;
        if (*name) b->setObjectName(name);
        return b;
    };

    auto *header = new QHBoxLayout;
    auto *brand = label("brand");
    brand->setText("NameGenie");
    brand->setLayoutDirection(Qt::LeftToRight);
    auto *description = label("muted");
    description->setWordWrap(true);
    auto *brandGroup = new QVBoxLayout;
    brandGroup->setSpacing(2);
    brandGroup->addWidget(brand);
    brandGroup->addWidget(description);
    auto *logo = label();
    logo->setPixmap(QPixmap(":/brand/namegenie.png").scaled(42, 42, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setFixedSize(44, 44);
    header->addWidget(logo);
    header->addLayout(brandGroup, 1);
    auto *language = new QComboBox;
    language->addItem("English", "en");
    language->addItem(QStringLiteral("فارسی"), "fa");
    language->setCurrentIndex(ng::persian() ? 1 : 0);
    language->setAccessibleName("Language / زبان");
    auto *theme = new QComboBox;
    theme->addItem("Light", "light");
    theme->addItem("Dark", "dark");
    theme->setCurrentIndex(dark ? 1 : 0);
    auto *about = button();
    auto *updateIndicator = button();
    updateIndicator->hide();
    header->addWidget(language);
    header->addWidget(theme);
    header->addWidget(updateIndicator);
    header->addWidget(about);
    layout->addLayout(header);

    auto *folderRow = new QHBoxLayout;
    auto *folderLabel = label("section");
    auto *folderPath = new QLineEdit;
    folderPath->setReadOnly(true);
    folderPath->setLayoutDirection(Qt::LeftToRight);
    auto *browse = button();
    auto *chooseFiles = button();
    folderRow->addWidget(folderLabel);
    folderRow->addWidget(folderPath, 1);
    folderRow->addWidget(browse);
    folderRow->addWidget(chooseFiles);
    layout->addLayout(folderRow);
    auto *scopeRow = new QHBoxLayout;
    auto *scopeLabel = label("muted");
    auto *allFiles = button();
    scopeRow->addWidget(scopeLabel, 1);
    scopeRow->addWidget(allFiles);
    layout->addLayout(scopeRow);

    auto *split = new QSplitter(Qt::Horizontal);
    split->setChildrenCollapsible(false);
    split->setHandleWidth(12);
    layout->addWidget(split, 1);

    auto *left = new QFrame;
    left->setObjectName("pane");
    auto *leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(14, 12, 14, 12);
    leftLayout->setSpacing(10);
    auto *rulesHeading = label("heading");
    leftLayout->addWidget(rulesHeading);
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *ruleContents = new QWidget;
    auto *ruleLayout = new QVBoxLayout(ruleContents);
    ruleLayout->setContentsMargins(0, 0, 8, 0);
    ruleLayout->setSpacing(10);
    auto *presetHeading = label("section");
    ruleLayout->addWidget(presetHeading);
    auto *presetCombo = new QComboBox;
    ruleLayout->addWidget(presetCombo);
    auto *presetSave = button(), *presetLoad = button(), *presetDelete = button();
    auto *presetButtons = new QHBoxLayout;
    presetButtons->addWidget(presetLoad);
    presetButtons->addWidget(presetSave);
    presetButtons->addWidget(presetDelete);
    ruleLayout->addLayout(presetButtons);
    auto *presetHint = label("muted");
    presetHint->setWordWrap(true);
    ruleLayout->addWidget(presetHint);
    auto *namingHeading = label("section");
    ruleLayout->addWidget(namingHeading);
    auto *form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setRowWrapPolicy(QFormLayout::DontWrapRows);
    form->setHorizontalSpacing(8);
    form->setVerticalSpacing(8);
    auto *prefixLabel = label(), *suffixLabel = label(), *searchLabel = label(), *replacementLabel = label(), *filterLabel = label();
    auto *prefix = new QLineEdit, *suffix = new QLineEdit, *search = new QLineEdit, *replacement = new QLineEdit, *filter = new QLineEdit;
    for (auto *edit : {prefix, suffix, search, replacement, filter}) {
        edit->setMinimumWidth(84);
        edit->setLayoutDirection(Qt::LeftToRight);
    }
    form->addRow(prefixLabel, prefix);
    form->addRow(suffixLabel, suffix);
    form->addRow(searchLabel, search);
    form->addRow(replacementLabel, replacement);
    form->addRow(filterLabel, filter);
    ruleLayout->addLayout(form);
    auto *regex = new QCheckBox, *normalize = new QCheckBox;
    ruleLayout->addWidget(regex);
    ruleLayout->addWidget(normalize);
    auto *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Plain);
    ruleLayout->addWidget(line);
    auto *sequenceHeading = label("section");
    ruleLayout->addWidget(sequenceHeading);
    auto *numbered = new QCheckBox;
    numbered->setChecked(false);
    ruleLayout->addWidget(numbered);
    auto *seqForm = new QFormLayout;
    seqForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    seqForm->setVerticalSpacing(8);
    auto *start = new QSpinBox, *padding = new QSpinBox;
    start->setRange(0, 1000000000); start->setValue(1);
    padding->setRange(1, 12); padding->setValue(3);
    start->setEnabled(false); padding->setEnabled(false);
    auto *startLabel = label(), *paddingLabel = label(), *orderLabel = label();
    auto *order = new QComboBox;
    order->addItem("Ascending", true);
    order->addItem("Descending", false);
    seqForm->addRow(startLabel, start);
    seqForm->addRow(paddingLabel, padding);
    seqForm->addRow(orderLabel, order);
    ruleLayout->addLayout(seqForm);
    ruleLayout->addStretch();
    scroll->setWidget(ruleContents);
    leftLayout->addWidget(scroll, 1);
    auto *previewButton = button();
    auto *reset = button();
    auto *ruleButtons = new QHBoxLayout;
    ruleButtons->addWidget(reset);
    ruleButtons->addWidget(previewButton, 1);
    leftLayout->addLayout(ruleButtons);
    left->setMinimumWidth(285);
    split->addWidget(left);

    auto *right = new QFrame;
    right->setObjectName("pane");
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(14, 12, 14, 12);
    rightLayout->setSpacing(10);
    auto *previewHeading = label("heading");
    auto *count = label("muted");
    auto *previewHeader = new QHBoxLayout;
    previewHeader->addWidget(previewHeading, 1);
    previewHeader->addWidget(count);
    rightLayout->addLayout(previewHeader);
    auto *table = new QTableWidget(0, 2);
    table->setAlternatingRowColors(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(34);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->horizontalHeader()->setSectionsClickable(false);
    table->setWordWrap(false);
    table->setSortingEnabled(false);
    rightLayout->addWidget(table, 1);
    auto *previewHint = label("muted");
    previewHint->setWordWrap(true);
    rightLayout->addWidget(previewHint);
    auto *actionRow = new QHBoxLayout;
    auto *undo = button(), *redo = button();
    auto *history = new QToolButton;
    history->setPopupMode(QToolButton::InstantPopup);
    auto *historyMenu = new QMenu(history);
    auto *exportHistory = historyMenu->addAction("");
    auto *importHistory = historyMenu->addAction("");
    historyMenu->addSeparator();
    auto *inspectRecovery = historyMenu->addAction("");
    auto *recover = historyMenu->addAction("");
    history->setMenu(historyMenu);
    auto *apply = button("primary");
    actionRow->addWidget(undo);
    actionRow->addWidget(redo);
    actionRow->addWidget(history);
    actionRow->addStretch();
    actionRow->addWidget(apply);
    rightLayout->addLayout(actionRow);
    right->setMinimumWidth(405);
    split->addWidget(right);
    split->setStretchFactor(0, 0);
    split->setStretchFactor(1, 1);
    split->setSizes({340, 660});
    auto *status = label("muted");
    status->setWordWrap(true);
    layout->addWidget(status);

    QString activeFolder;
    QStringList selectedNames;
    QJsonArray presets = ng::readPresets(prefs.value("presets").toByteArray());
    std::unique_ptr<FileRenamer> renamer;
    QVector<QPair<QString, QString>> preview;
    bool stale = false;
    bool completed = false;
    auto refreshPresets = [&]() {
        const QString wanted = presetCombo->currentData().toString().isEmpty() ?
            prefs.value("lastPreset").toString() : presetCombo->currentData().toString();
        QSignalBlocker block(presetCombo);
        presetCombo->clear();
        presetCombo->addItem(text("Choose a saved template", "انتخاب قالب ذخیره‌شده"), QString());
        for (const auto &entry : presets) {
            const QString name = entry.toObject().value("name").toString();
            presetCombo->addItem(name, name);
        }
        const int index = presetCombo->findData(wanted);
        presetCombo->setCurrentIndex(index > 0 ? index : 0);
        presetLoad->setEnabled(presetCombo->currentIndex() > 0);
        presetDelete->setEnabled(presetCombo->currentIndex() > 0);
        presetHint->setText(text("%1 saved templates", "%1 قالب ذخیره‌شده").arg(presets.size()));
    };

    auto refreshState = [&]() {
        const bool hasFolder = bool(renamer);
        scopeLabel->setText(!hasFolder ? text("Select a folder or individual files.", "پوشه یا فایل‌های دلخواه را انتخاب کنید.") :
            selectedNames.isEmpty() ? text("Scope: all matching files in this folder", "دامنه: همه فایل‌های مطابق در این پوشه") :
            text("Scope: %1 selected files only", "دامنه: فقط %1 فایل انتخاب‌شده").arg(selectedNames.size()));
        allFiles->setEnabled(hasFolder && !selectedNames.isEmpty());
        previewButton->setEnabled(hasFolder);
        apply->setEnabled(hasFolder && !preview.isEmpty() && !stale);
        undo->setEnabled(hasFolder && renamer->canUndo());
        redo->setEnabled(hasFolder && renamer->canRedo());
        history->setEnabled(hasFolder);
        importHistory->setEnabled(hasFolder);
        inspectRecovery->setEnabled(hasFolder);
        recover->setEnabled(hasFolder);
        exportHistory->setEnabled(hasFolder && (renamer->canUndo() || renamer->canRedo()));
        count->setText(text("%1 proposed changes", "%1 تغییر پیشنهادی").arg(QLocale(ng::persian() ? QLocale::Persian : QLocale::English).toString(preview.size())));
        if (!hasFolder) status->setText(text("Choose a folder to begin.", "برای شروع یک پوشه انتخاب کنید."));
        else if (stale) status->setText(text("Rules changed. Generate a fresh preview.", "قوانین تغییر کردند؛ پیش‌نمایش را تازه کنید."));
        else if (!preview.isEmpty()) status->setText(text("Review the proposed names before applying.", "پیش از اجرا نام‌های پیشنهادی را بررسی کنید."));
        else if (completed) status->setText(text("Operation completed. History is available.", "عملیات انجام شد؛ تاریخچه در دسترس است."));
        else status->setText(text("Set naming rules, then generate a preview.", "قوانین نام‌گذاری را تنظیم و پیش‌نمایش را ایجاد کنید."));
    };
    auto invalidate = [&]() {
        stale = bool(renamer);
        completed = false;
        preview.clear();
        table->setRowCount(0);
        refreshState();
    };
    auto translateUi = [&]() {
        window.setWindowTitle(text("NameGenie — Batch rename", "NameGenie — تغییر نام گروهی"));
        description->setText(text("Batch file renaming · v", "تغییر نام گروهی فایل‌ها · نسخه ") + version);
        theme->setAccessibleName(text("Appearance", "ظاهر"));
        theme->setItemText(0, text("Light", "روشن"));
        theme->setItemText(1, text("Dark", "تیره"));
        about->setText(text("About & updates", "درباره و به‌روزرسانی"));
        updateIndicator->setText(text("Update available", "نسخه جدید موجود است"));
        chooseFiles->setText(text("Select files…", "انتخاب فایل‌ها…"));
        allFiles->setText(text("Use whole folder", "همه فایل‌های پوشه"));
        presetHeading->setText(text("Naming templates", "قالب‌های نام‌گذاری"));
        presetSave->setText(text("Save", "ذخیره"));
        presetLoad->setText(text("Recall", "فراخوانی"));
        presetDelete->setText(text("Delete", "حذف"));
        refreshPresets();
        folderLabel->setText(text("Folder", "پوشه"));
        folderPath->setPlaceholderText(text("No folder selected", "پوشه‌ای انتخاب نشده"));
        browse->setText(text("Browse…", "انتخاب…"));
        rulesHeading->setText(text("Rename rules", "قوانین تغییر نام"));
        namingHeading->setText(text("Name and filter", "نام و فیلتر"));
        prefixLabel->setText(text("Prefix", "پیشوند"));
        suffixLabel->setText(text("Suffix", "پسوند"));
        searchLabel->setText(text("Find", "جست‌وجو"));
        replacementLabel->setText(text("Replace", "جایگزینی"));
        filterLabel->setText(text("File filter", "فیلتر فایل"));
        prefix->setPlaceholderText(text("Optional", "اختیاری"));
        suffix->setPlaceholderText(text("Optional", "اختیاری"));
        search->setPlaceholderText(text("Text or pattern", "متن یا الگو"));
        replacement->setPlaceholderText(text("Replacement", "متن جایگزین"));
        filter->setPlaceholderText("*.jpg;*.png");
        regex->setText(text("Regular expression (Regex)", "عبارت منظم (Regex)"));
        normalize->setText(text("Normalize Persian characters", "اصلاح نویسه‌های فارسی"));
        sequenceHeading->setText(text("Sequence and order", "توالی و ترتیب"));
        numbered->setText(text("Add sequence number", "افزودن شماره ترتیبی"));
        startLabel->setText(text("Start at", "عدد شروع"));
        paddingLabel->setText(text("Digits", "تعداد ارقام"));
        orderLabel->setText(text("Order", "ترتیب"));
        order->setItemText(0, text("Ascending", "صعودی"));
        order->setItemText(1, text("Descending", "نزولی"));
        reset->setText(text("Reset", "پاک‌سازی"));
        previewButton->setText(text("Preview", "پیش‌نمایش"));
        previewHeading->setText(text("File preview", "پیش‌نمایش فایل‌ها"));
        table->setHorizontalHeaderLabels({text("Original name", "نام اصلی"), text("Proposed name", "نام پیشنهادی")});
        previewHint->setText(text("Only files in the selected folder are processed. Review every proposed name before confirming.",
            "فقط فایل‌های پوشه انتخاب‌شده پردازش می‌شوند. پیش از تأیید، نام‌های پیشنهادی را بررسی کنید."));
        undo->setText(text("Undo", "بازگردانی"));
        redo->setText(text("Redo", "اجرای مجدد"));
        history->setText(text("History", "تاریخچه"));
        exportHistory->setText(text("Export history (JSON)", "خروجی تاریخچه (JSON)"));
        importHistory->setText(text("Import history (JSON)", "ورود تاریخچه (JSON)"));
        inspectRecovery->setText(text("Inspect interrupted operation", "بررسی عملیات ناقص"));
        recover->setText(text("Recover interrupted operation", "بازیابی عملیات ناقص"));
        apply->setText(text("Apply rename", "اجرای تغییر نام"));
        refreshState();
    };
    auto chooseLanguage = [&](int index) {
        ng::persian() = language->itemData(index).toString() == "fa";
        app.removeTranslator(&translator);
        if (ng::persian()) app.installTranslator(&translator);
        app.setLayoutDirection(ng::persian() ? Qt::RightToLeft : Qt::LeftToRight);
        window.setLayoutDirection(app.layoutDirection());
        if (!smokeTest) prefs.setValue("language", ng::persian() ? "fa" : "en");
        translateUi();
    };
    QObject::connect(language, &QComboBox::currentIndexChanged, &window, chooseLanguage);
    QObject::connect(theme, &QComboBox::currentIndexChanged, &window, [&](int index) {
        const bool useDark = theme->itemData(index).toString() == "dark";
        if (!smokeTest) prefs.setValue("theme", useDark ? "dark" : "light");
        setAppearance(app, useDark);
    });

    const bool installedApp = QFileInfo::exists(QDir(app.applicationDirPath()).filePath("installer-language.ini"));
    const QString assetName = installedApp ? "NameGenie-Setup-x64.exe" : "NameGenie-windows-x64.zip";
    ng::UpdateClient updater(&window);
    ng::ReleaseAsset latest;
    enum class UpdateState { Unchecked, Checking, Failed, Current, Available, Downloading, Verified };
    UpdateState updateState = UpdateState::Unchecked;
    QString updateError;
    QDialog aboutDialog(&window);
    aboutDialog.setMinimumWidth(440);
    auto *aboutLayout = new QVBoxLayout(&aboutDialog);
    auto *aboutLogo = label();
    aboutLogo->setPixmap(QPixmap(":/brand/namegenie.png").scaled(72, 72, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    aboutLogo->setAlignment(Qt::AlignCenter);
    aboutLayout->addWidget(aboutLogo);
    auto *aboutTitle = label("heading");
    aboutTitle->setAlignment(Qt::AlignCenter);
    aboutLayout->addWidget(aboutTitle);
    auto *author = label();
    author->setWordWrap(true);
    aboutLayout->addWidget(author);
    auto *links = label();
    links->setTextFormat(Qt::RichText);
    links->setOpenExternalLinks(true);
    links->setTextInteractionFlags(Qt::TextBrowserInteraction);
    links->setWordWrap(true);
    aboutLayout->addWidget(links);
    auto *currentVersion = label(), *latestVersion = label(), *updateStatus = label("muted");
    updateStatus->setWordWrap(true);
    aboutLayout->addWidget(currentVersion);
    aboutLayout->addWidget(latestVersion);
    aboutLayout->addWidget(updateStatus);
    auto *updateProgress = new QProgressBar;
    updateProgress->setRange(0, 100);
    updateProgress->hide();
    aboutLayout->addWidget(updateProgress);
    auto *autoUpdate = new QCheckBox;
    autoUpdate->setChecked(prefs.value("autoCheckUpdates", true).toBool());
    aboutLayout->addWidget(autoUpdate);
    auto *updateButtons = new QHBoxLayout;
    auto *checkUpdate = button(), *downloadUpdate = button("primary"), *closeAbout = button();
    updateButtons->addWidget(checkUpdate);
    updateButtons->addWidget(downloadUpdate);
    updateButtons->addWidget(closeAbout);
    aboutLayout->addLayout(updateButtons);
    auto refreshAbout = [&]() {
        aboutDialog.setWindowTitle(text("About NameGenie", "درباره NameGenie"));
        aboutTitle->setText("NameGenie");
        author->setText(text("Designed and developed by M. Amin Askari\nMIT License · Persian roots. Digital future.",
            "طراحی و برنامه‌نویسی: م. امین عسکری\nمجوز MIT · ریشه‌های ایرانی، آینده دیجیتال."));
        links->setText(QStringLiteral("<a href=\"https://AminAskariX.ir\">%1</a> · <a href=\"https://github.com/AminAskariX\">GitHub</a> · <a href=\"https://github.com/AminAskariX/NameGenie/releases/latest\">%2</a>")
            .arg(text("Website", "وب‌سایت طراح"), text("Releases", "نسخه‌ها")));
        currentVersion->setText(text("Installed version: %1", "نسخه جاری: %1").arg(version));
        latestVersion->setText(text("Latest stable version: %1", "آخرین نسخه پایدار: %1").arg(latest.version.isEmpty() ? text("Not checked", "بررسی نشده") : latest.version));
        autoUpdate->setText(text("Check for updates at startup (GitHub; no file data sent)",
            "بررسی به‌روزرسانی هنگام اجرا (گیت‌هاب؛ بدون ارسال اطلاعات فایل‌ها)"));
        checkUpdate->setText(text("Check now", "بررسی اکنون"));
        downloadUpdate->setText(installedApp ? text("Download update", "دانلود به‌روزرسانی") : text("Download portable ZIP", "دانلود نسخه پرتابل"));
        closeAbout->setText(text("Close", "بستن"));
        checkUpdate->setEnabled(!updater.busy());
        downloadUpdate->setEnabled(!updater.busy() && latest.valid() && ng::newerVersion(latest.version, version));
        updateIndicator->setVisible(latest.valid() && ng::newerVersion(latest.version, version));
        switch (updateState) {
        case UpdateState::Unchecked: updateStatus->setText(text("Updates are optional and verified before use.", "به‌روزرسانی اختیاری و پیش از استفاده اعتبارسنجی می‌شود.")); break;
        case UpdateState::Checking: updateStatus->setText(text("Checking GitHub…", "در حال بررسی گیت‌هاب…")); break;
        case UpdateState::Failed: updateStatus->setText(updateError); break;
        case UpdateState::Current: updateStatus->setText(text("You are up to date.", "نسخه شما به‌روز است.")); break;
        case UpdateState::Available: updateStatus->setText(text("A newer stable version is available.", "نسخه پایدار جدید در دسترس است.")); break;
        case UpdateState::Downloading: updateStatus->setText(text("Downloading and verifying SHA-256…", "در حال دانلود و اعتبارسنجی SHA-256…")); break;
        case UpdateState::Verified: updateStatus->setText(text("Download verified and saved.", "دانلود اعتبارسنجی و ذخیره شد.")); break;
        }
    };
    auto runCheck = [&]() {
        if (updater.busy()) return;
        updateState = UpdateState::Checking;
        updater.check(assetName, [&](ng::ReleaseAsset result, QString error) {
            updateError = error;
            latest = result;
            updateState = !error.isEmpty() ? UpdateState::Failed : ng::newerVersion(latest.version,version) ? UpdateState::Available : UpdateState::Current;
            refreshAbout();
        });
        refreshAbout();
    };
    auto showAbout = [&]() { refreshAbout(); aboutDialog.open(); };
    QObject::connect(about, &QPushButton::clicked, &window, showAbout);
    QObject::connect(updateIndicator, &QPushButton::clicked, &window, showAbout);
    QObject::connect(closeAbout, &QPushButton::clicked, &aboutDialog, &QDialog::close);
    QObject::connect(checkUpdate, &QPushButton::clicked, &window, runCheck);
    QObject::connect(autoUpdate, &QCheckBox::toggled, &window, [&](bool on) { prefs.setValue("autoCheckUpdates", on); });
    QObject::connect(language, &QComboBox::currentIndexChanged, &window, [&](int) { refreshAbout(); });
    QObject::connect(downloadUpdate, &QPushButton::clicked, &window, [&]() {
        if (updater.busy() || !latest.valid() || !ng::newerVersion(latest.version,version)) return;
        updateState = UpdateState::Downloading;
        updateProgress->setValue(0);
        updateProgress->show();
        const auto asset = latest;
        updater.download(asset, [&](qint64 n, qint64 total) {
            if (total > 0) updateProgress->setValue(int(qMin<qint64>(100, n * 100 / total)));
        }, [&,asset](QString path, QString error) {
            updateProgress->hide();
            updateError = error;
            updateState = error.isEmpty() ? UpdateState::Verified : UpdateState::Failed;
            refreshAbout();
            if (!error.isEmpty()) return;
            if (installedApp) {
                const auto message = text("SHA-256 verified. The installer is unsigned. Close NameGenie and start the downloaded installer now?",
                    "SHA-256 تأیید شد. نصب‌کننده امضای دیجیتال ندارد. برنامه بسته و نصب‌کننده دانلودشده اجرا شود؟");
                if (QMessageBox::question(&aboutDialog, "NameGenie", message, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes) {
                    // Verify again after the confirmation; do not run a changed file.
                    QFile candidate(path);
                    QCryptographicHash hash(QCryptographicHash::Sha256);
                    const bool verified = candidate.open(QIODevice::ReadOnly) && hash.addData(&candidate) && hash.result() == asset.digest;
                    candidate.close();
                    if (verified && QProcess::startDetached(path, QStringList(), QFileInfo(path).absolutePath())) app.quit();
                    else QMessageBox::warning(&aboutDialog,"NameGenie",text("Could not start the verified installer.","اجرای نصب‌کننده اعتبارسنجی‌شده ممکن نشد."));
                }
            } else {
                QMessageBox::information(&aboutDialog, "NameGenie", text("The portable ZIP is verified. Extract it to a new folder after closing the application.",
                    "بسته پرتابل اعتبارسنجی شد. پس از بستن برنامه آن را در پوشه جدید استخراج کنید."));
                QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
            }
        });
        refreshAbout();
    });
    refreshAbout();
    if (!smokeTest && autoUpdate->isChecked()) QTimer::singleShot(1800, &window, runCheck);


    auto configure = [&]() {
        renamer->setSelectedFiles(selectedNames);
        renamer->setPrefix(prefix->text());
        renamer->setSuffix(suffix->text());
        renamer->setNumbering(order->currentData().toBool());
        renamer->setAdvanced(search->text(), replacement->text(), regex->isChecked(), filter->text(),
                             start->value(), padding->value(), normalize->isChecked(), numbered->isChecked());
    };
    for (auto *edit : {prefix,suffix,search,replacement,filter})
        QObject::connect(edit, &QLineEdit::textChanged, &window, invalidate);
    for (auto *check : {regex,normalize,numbered})
        QObject::connect(check, &QCheckBox::toggled, &window, invalidate);
    for (auto *spin : {start,padding})
        QObject::connect(spin, &QSpinBox::valueChanged, &window, invalidate);
    QObject::connect(order, &QComboBox::currentIndexChanged, &window, invalidate);
    QObject::connect(numbered, &QCheckBox::toggled, &window, [&](bool on) {
        start->setEnabled(on); padding->setEnabled(on);
    });
    QObject::connect(reset, &QPushButton::clicked, &window, [&]() {
        for (auto *edit : {prefix,suffix,search,replacement,filter}) edit->clear();
        regex->setChecked(false); normalize->setChecked(false); numbered->setChecked(false);
        start->setValue(1); padding->setValue(3); order->setCurrentIndex(0);
        invalidate();
    });

    auto presetIndex = [&](const QString &name) {
        for (int i=0; i<presets.size(); ++i)
            if (presets.at(i).toObject().value("name").toString().compare(name, Qt::CaseInsensitive) == 0) return i;
        return -1;
    };
    auto persistPresets = [&]() {
        prefs.setValue("presets", QJsonDocument(presets).toJson(QJsonDocument::Compact));
        prefs.sync();
        if (prefs.status() != QSettings::NoError)
            QMessageBox::warning(&window,"NameGenie",text("Could not save templates.","ذخیره قالب‌ها ممکن نشد."));
    };
    QObject::connect(presetCombo, &QComboBox::currentIndexChanged, &window, [&](int index) {
        presetLoad->setEnabled(index > 0);
        presetDelete->setEnabled(index > 0);
    });
    QObject::connect(presetSave, &QPushButton::clicked, &window, [&]() {
        bool ok = false;
        const QString name = QInputDialog::getText(&window,text("Save naming template","ذخیره قالب نام‌گذاری"),
            text("Template name","نام قالب"), QLineEdit::Normal, presetCombo->currentData().toString(), &ok).trimmed();
        if (!ok || name.isEmpty()) return;
        QJsonObject preset{{"name",name},{"prefix",prefix->text()},{"suffix",suffix->text()},{"search",search->text()},
            {"replacement",replacement->text()},{"filter",filter->text()},{"regex",regex->isChecked()},
            {"normalize",normalize->isChecked()},{"numbered",numbered->isChecked()},{"ascending",order->currentData().toBool()},
            {"start",start->value()},{"digits",padding->value()}};
        const int idx = presetIndex(name);
        if (!ng::validPreset(preset) || (idx < 0 && presets.size() >= 50)) {
            QMessageBox::warning(&window,"NameGenie",text("Invalid template or storage limit reached (50).","قالب نامعتبر است یا ظرفیت ۵۰ قالب تکمیل شده است."));
            return;
        }
        if (idx >= 0) {
            if (QMessageBox::question(&window,"NameGenie",text("Replace the existing template?","قالب موجود جایگزین شود؟"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
            presets.replace(idx,preset);
        } else presets.append(preset);
        prefs.setValue("lastPreset",name);
        persistPresets();
        refreshPresets();
        presetCombo->setCurrentIndex(presetCombo->findData(name));
    });
    QObject::connect(presetLoad, &QPushButton::clicked, &window, [&]() {
        const int idx = presetIndex(presetCombo->currentData().toString());
        if (idx < 0) return;
        const auto p = presets.at(idx).toObject();
        prefix->setText(p.value("prefix").toString()); suffix->setText(p.value("suffix").toString());
        search->setText(p.value("search").toString()); replacement->setText(p.value("replacement").toString()); filter->setText(p.value("filter").toString());
        regex->setChecked(p.value("regex").toBool()); normalize->setChecked(p.value("normalize").toBool());
        numbered->setChecked(p.value("numbered").toBool()); order->setCurrentIndex(p.value("ascending").toBool() ? 0 : 1);
        start->setValue(p.value("start").toInt()); padding->setValue(p.value("digits").toInt());
        prefs.setValue("lastPreset",p.value("name").toString());
        invalidate();
    });
    QObject::connect(presetDelete, &QPushButton::clicked, &window, [&]() {
        const int idx = presetIndex(presetCombo->currentData().toString());
        if (idx < 0 || QMessageBox::question(&window,"NameGenie",text("Delete this saved template?","این قالب ذخیره‌شده حذف شود؟"),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
        presets.removeAt(idx);
        prefs.remove("lastPreset");
        persistPresets(); refreshPresets();
    });

    auto selectFolder = [&](const QString &path) {
        if (path.isEmpty()) return;
        activeFolder = QDir(path).absolutePath();
        selectedNames.clear();
        renamer.reset(new FileRenamer(activeFolder));
        if (storageReady) renamer->setHistoryCommit([&](const QByteArray &snapshot, QString *error) {
            return store.save(activeFolder, snapshot, error);
        });
        if (storageReady) {
            QByteArray snapshot;
            QString error;
            if (!store.load(activeFolder, snapshot, &error) ||
                (!snapshot.isEmpty() && !renamer->restoreSnapshot(snapshot, &error)))
                QMessageBox::warning(&window, "NameGenie", text("Could not restore history: ", "بازیابی تاریخچه ناموفق بود: ") + error);
        }
        folderPath->setText(activeFolder);
        folderPath->setToolTip(activeFolder);
        preview.clear(); table->setRowCount(0); stale = false; completed = false;
        refreshState();
        const QFileInfo journal(QDir(activeFolder).filePath(".namegenie-recovery.json"));
        if (journal.exists() || journal.isSymLink())
            QMessageBox::warning(&window, "NameGenie", text("An interrupted operation was found. Inspect original and temporary files first. Do not delete the journal.",
                "گزارش عملیات ناقص پیدا شد. ابتدا فایل‌های اصلی و موقت را بررسی کنید؛ گزارش را حذف نکنید."));
    };
    QObject::connect(browse, &QPushButton::clicked, &window, [&]() {
        selectFolder(QFileDialog::getExistingDirectory(&window, text("Choose folder", "انتخاب پوشه"), activeFolder,
            QFileDialog::ShowDirsOnly | QFileDialog::DontUseNativeDialog));
    });
    auto selectFilePaths = [&](const QStringList &paths) {
        if (paths.isEmpty()) return;
        QString parent;
        QStringList names;
        bool valid = paths.size() <= 10000;
        for (const auto &path : paths) {
            const QFileInfo f(path);
            const QString dir = f.dir().canonicalPath();
            if (!f.isFile() || f.isSymLink() || dir.isEmpty() || (parent.size() && parent != dir)) {
                valid = false; break;
            }
            parent = dir;
            if (!names.contains(f.fileName())) names.append(f.fileName());
        }
        if (!valid || names.isEmpty()) {
            QMessageBox::warning(&window,"NameGenie",text("Choose regular files from one folder (maximum 10,000). No files were changed.",
                "فایل‌های عادی یک پوشه را انتخاب کنید (حداکثر ۱۰٬۰۰۰). هیچ فایلی تغییر نکرد."));
            return;
        }
        selectFolder(parent);
        selectedNames = names;
        renamer->setSelectedFiles(selectedNames);
        invalidate();
    };
    QObject::connect(chooseFiles, &QPushButton::clicked, &window, [&]() {
        selectFilePaths(QFileDialog::getOpenFileNames(&window,text("Select files to rename","انتخاب فایل‌های تغییر نام"),activeFolder,
            text("All files (*)","همه فایل‌ها (*)"),nullptr,QFileDialog::DontUseNativeDialog));
    });
    QObject::connect(allFiles,&QPushButton::clicked,&window,[&]() {
        selectedNames.clear(); invalidate();
    });
    QLocalServer ipc(&window);
    if (!smokeTest) {
        ipc.setSocketOptions(QLocalServer::UserAccessOption);
        QLocalServer::removeServer(serverName);
        if (ipc.listen(serverName)) {
            QObject::connect(&ipc,&QLocalServer::newConnection,&window,[&]() {
                while (auto *socket = ipc.nextPendingConnection()) {
                    auto read = [&,socket]() {
                        QByteArray data = socket->property("requestBuffer").toByteArray() + socket->readAll();
                        if (data.size() > 1024*1024) { socket->disconnectFromServer(); return; }
                        if (!data.endsWith('\n')) { socket->setProperty("requestBuffer",data); return; }
                        const auto doc = QJsonDocument::fromJson(data);
                        QStringList files;
                        if (doc.isArray()) for (const auto &item : doc.array()) {
                            if (!item.isString()) { files.clear(); break; }
                            files.append(item.toString());
                        }
                        if (files.isEmpty() || files.size()>10000 || QApplication::activeModalWidget()) {
                            socket->write("BUSY\n"); socket->flush(); socket->disconnectFromServer(); return;
                        }
                        socket->write("OK\n"); socket->flush(); socket->disconnectFromServer();
                        window.showNormal(); window.raise(); window.activateWindow();
                        selectFilePaths(files);
                    };
                    QObject::connect(socket,&QLocalSocket::readyRead,&window,read);
                    QObject::connect(socket,&QLocalSocket::disconnected,socket,&QObject::deleteLater);
                    QTimer::singleShot(5000,socket,[socket]() { socket->disconnectFromServer(); });
                    if (socket->bytesAvailable()) read();
                }
            });
        }
    }
    auto showPreview = [&]() {
        if (!renamer) return;
        configure();
        QString error;
        preview = renamer->previewPairs(&error);
        table->setRowCount(0);
        table->setUpdatesEnabled(false);
        table->setRowCount(preview.size());
        for (int i = 0; i < preview.size(); ++i) {
            const QStringList pair{preview.at(i).first, preview.at(i).second};
            for (int col = 0; col < 2; ++col) {
                auto *item = new QTableWidgetItem(pair.at(col));
                item->setToolTip(pair.at(col));
                item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
                table->setItem(i, col, item);
            }
        }
        table->setUpdatesEnabled(true);
        stale = false; completed = false;
        refreshState();
        if (!error.isEmpty()) QMessageBox::warning(&window, "NameGenie", error);
    };
    QObject::connect(previewButton, &QPushButton::clicked, &window, showPreview);
    table->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(table, &QTableWidget::customContextMenuRequested, &window, [&](const QPoint &point) {
        if (preview.isEmpty() || !renamer) return;
        QStringList names;
        for (const auto &idx : table->selectionModel()->selectedRows(0))
            if (idx.row() >= 0 && idx.row() < preview.size()) names.append(preview.at(idx.row()).first);
        if (names.isEmpty()) return;
        QMenu menu(&window);
        auto *only = menu.addAction(text("Preview selected files only","پیش‌نمایش فقط فایل‌های انتخاب‌شده"));
        if (menu.exec(table->viewport()->mapToGlobal(point)) == only) {
            selectedNames = names; invalidate(); showPreview();
        }
    });
    auto confirm = [&](const QString &message) {
        return QMessageBox::question(&window, "NameGenie", message, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
    };
    QObject::connect(apply, &QPushButton::clicked, &window, [&]() {
        if (!renamer || preview.isEmpty() || stale) return;
        configure();
        QString error;
        if (renamer->previewPairs(&error) != preview) {
            invalidate();
            QMessageBox::warning(&window, "NameGenie", error.isEmpty() ? text("Files or rules changed. Refresh the preview.", "فایل‌ها یا قوانین تغییر کرده‌اند؛ پیش‌نمایش را تازه کنید.") : error);
            return;
        }
        if (!confirm(text("Apply the %1 proposed changes?", "%1 تغییر پیشنهادی اجرا شود؟").arg(preview.size()))) return;
        if (renamer->previewPairs(&error) != preview) {
            invalidate();
            QMessageBox::warning(&window, "NameGenie", text("Files changed during confirmation. Refresh the preview.", "فایل‌ها هنگام تأیید تغییر کردند؛ پیش‌نمایش را تازه کنید."));
            return;
        }
        const bool ok = renamer->applyChanges(&error);
        if (!ok) QMessageBox::warning(&window, "NameGenie", error.isEmpty() ? text("Rename failed.", "تغییر نام ناموفق بود.") : error);
        preview.clear(); table->setRowCount(0); stale = false; completed = ok;
        refreshState();
    });

    auto replay = [&](bool reverse) {
        if (!renamer || !confirm(reverse ? text("Undo the last operation?", "آخرین عملیات بازگردانده شود؟") :
                                         text("Redo the last operation?", "آخرین عملیات مجدداً اجرا شود؟"))) return;
        QString error;
        const bool ok = reverse ? renamer->undo(&error) : renamer->redo(&error);
        if (!ok) QMessageBox::warning(&window, "NameGenie", error.isEmpty() ? text("No operation available.", "عملیاتی موجود نیست.") : error);
        preview.clear(); table->setRowCount(0); stale = false; completed = ok;
        refreshState();
    };
    QObject::connect(undo, &QPushButton::clicked, &window, [&]() { replay(true); });
    QObject::connect(redo, &QPushButton::clicked, &window, [&]() { replay(false); });
    auto *undoShortcut = new QAction(&window);
    undoShortcut->setShortcut(QKeySequence::Undo);
    window.addAction(undoShortcut);
    QObject::connect(undoShortcut, &QAction::triggered, &window, [&]() {
        if (!qobject_cast<QLineEdit *>(app.focusWidget()) && undo->isEnabled()) replay(true);
    });
    auto *redoShortcut = new QAction(&window);
    redoShortcut->setShortcut(QKeySequence::Redo);
    window.addAction(redoShortcut);
    QObject::connect(redoShortcut, &QAction::triggered, &window, [&]() {
        if (!qobject_cast<QLineEdit *>(app.focusWidget()) && redo->isEnabled()) replay(false);
    });

    QObject::connect(inspectRecovery, &QAction::triggered, &window, [&]() {
        if (!renamer) return;
        QString error;
        const auto report = renamer->inspectRecovery(&error);
        if (!error.isEmpty()) { QMessageBox::warning(&window, "NameGenie", error); return; }
        QMessageBox dialog(&window);
        dialog.setWindowTitle("NameGenie");
        dialog.setText(text("Read-only inspection. No files were modified.", "بررسی فقط خواندنی است؛ هیچ فایلی تغییر نکرد."));
        dialog.setDetailedText(report.join("\n"));
        dialog.exec();
    });
    QObject::connect(recover, &QAction::triggered, &window, [&]() {
        if (!renamer || !confirm(text("Only continue after inspecting the trusted journal. Valid files will be restored to original names. Continue?",
            "فقط پس از بررسی گزارش مورد اعتماد ادامه دهید. فایل‌های معتبر به نام اولیه بازمی‌گردند. ادامه؟"))) return;
        QString error;
        const bool ok = renamer->recoverStagedFiles(&error);
        if (!ok) QMessageBox::warning(&window, "NameGenie", error);
        else QMessageBox::information(&window, "NameGenie", text("Recovery and final verification completed.", "بازگردانی و اعتبارسنجی نهایی انجام شد."));
        preview.clear(); table->setRowCount(0); stale = false; completed = ok;
        refreshState();
    });
    QObject::connect(importHistory, &QAction::triggered, &window, [&]() {
        if (!renamer) return;
        const QString path = QFileDialog::getOpenFileName(&window, text("Import history", "ورود تاریخچه"), QString(), "JSON (*.json)", nullptr, QFileDialog::DontUseNativeDialog);
        if (path.isEmpty() || !confirm(text("Import only a trusted report. Existing history is replaced; no files are renamed now. Continue?",
            "فقط گزارش مورد اعتماد را وارد کنید. تاریخچه فعلی جایگزین می‌شود؛ هیچ فایلی اکنون تغییر نام نمی‌یابد. ادامه؟"))) return;
        QString error;
        if (!renamer->importHistory(path, &error)) { QMessageBox::warning(&window, "NameGenie", error); return; }
        if (storageReady && !store.save(activeFolder, renamer->historySnapshot(), &error))
            QMessageBox::warning(&window, "NameGenie", text("History loaded, but could not be saved: ", "تاریخچه بارگذاری شد اما ذخیره ناموفق بود: ") + error);
        preview.clear(); table->setRowCount(0); stale = false; completed = false; refreshState();
    });
    QObject::connect(exportHistory, &QAction::triggered, &window, [&]() {
        if (!renamer) return;
        const QString path = QFileDialog::getSaveFileName(&window, text("Export history", "خروجی تاریخچه"), "NameGenie-history.json", "JSON (*.json)", nullptr, QFileDialog::DontUseNativeDialog);
        if (path.isEmpty()) return;
        QString error;
        if (!renamer->exportHistory(path, &error)) QMessageBox::warning(&window, "NameGenie", error);
        else QMessageBox::information(&window, "NameGenie", text("Report saved. It contains paths and filenames; keep it private.", "گزارش ذخیره شد؛ شامل مسیر پوشه و نام فایل‌هاست. آن را محرمانه نگه دارید."));
    });
    translateUi();
    window.setMinimumSize(820, 560);
    window.resize(1080, 710);
    window.show();
    if (!smokeTest && !requestedFiles.isEmpty()) selectFilePaths(requestedFiles);
    if (smokeTest) {
        if (!QSslSocket::supportsSsl() || app.windowIcon().isNull()) return 11;
        QString error;
        QByteArray loaded;
        const QByteArray sample = QByteArrayLiteral("smoke-test");
        if (!store.save(dataDir, sample, &error) || !store.load(dataDir, loaded, &error) || loaded != sample) return 5;
        const auto fixture = QDir(dataDir).filePath("fixture");
        if (!QDir().mkpath(fixture)) return 7;
        QFile file(QDir(fixture).filePath("sample.txt"));
        if (!file.open(QIODevice::WriteOnly) || file.write("sample") != 6) return 7;
        file.close();
        QFile other(QDir(fixture).filePath("other.txt"));
        if (!other.open(QIODevice::WriteOnly) || other.write("other") != 5) return 7;
        other.close();
        selectFilePaths({file.fileName()});
        numbered->setChecked(false);
        prefix->setText("test_");
        previewButton->click();
        if (table->rowCount() != 1 || table->item(0,1)->text() != "test_sample.txt" || !apply->isEnabled()) return 8;
        const int otherLanguage = 1 - language->currentIndex();
        language->setCurrentIndex(otherLanguage);
        if (window.layoutDirection() != (otherLanguage == 1 ? Qt::RightToLeft : Qt::LeftToRight) ||
            table->horizontalHeaderItem(0)->text() != text("Original name", "نام اصلی") ||
            table->rowCount() != 1 || !apply->isEnabled()) return 9;
        theme->setCurrentIndex(1 - theme->currentIndex());
        prefix->setText("changed_");
        if (table->rowCount() != 0 || apply->isEnabled()) return 10;
        QTimer::singleShot(500, &app, &QApplication::quit);
    }
    return app.exec();
}
