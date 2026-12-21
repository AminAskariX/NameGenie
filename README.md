<div align="center">

<img src="resources/renamex.png" width="80" alt="RenameX logo" />

# RenameX

**Smart batch file & folder renaming · تغییر نام هوشمند گروهی فایل‌ها و پوشه‌ها**

[![Windows build](https://github.com/AminAskariX/RenameX/actions/workflows/windows-build.yml/badge.svg)](https://github.com/AminAskariX/RenameX/actions/workflows/windows-build.yml)
[![License](https://img.shields.io/badge/license-MIT-blue)](LICENSE)
[![Qt](https://img.shields.io/badge/Qt-6.8-41CD52)](https://www.qt.io/)
[![C++](https://img.shields.io/badge/C%2B%2B-17-00599C)](https://isocpp.org/)

[English](#english) · [فارسی](#persian) · [Releases](https://github.com/AminAskariX/RenameX/releases) · [Issues](https://github.com/AminAskariX/RenameX/issues)

### Download for Windows x64 · دانلود نسخه ویندوز

[![Latest stable release](https://img.shields.io/github/v/release/AminAskariX/RenameX?label=stable&color=238636)](https://github.com/AminAskariX/RenameX/releases/latest)

[**Download Installer (.exe) · دانلود نصب‌کننده**](https://github.com/AminAskariX/RenameX/releases/latest/download/RenameX-Setup-x64.exe)

[**Download Portable (.zip) · دانلود نسخه پرتابل**](https://github.com/AminAskariX/RenameX/releases/latest/download/RenameX-windows-x64.zip)

[All release files and SHA-256 checksums · فایل‌های انتشار و هش‌ها](https://github.com/AminAskariX/RenameX/releases/latest)

No compiler or Qt installation required · بدون نیاز به کامپایلر یا نصب Qt

**Note:** The installer is unsigned. · نصب‌کننده امضای دیجیتال ندارد.


</div>

<a id="english"></a>

## English

RenameX is a Persian-first desktop utility for organizing files with configurable batch renaming rules, built with C++17 and Qt Widgets. It works locally without an account or cloud service; an optional update checker contacts GitHub.

### Upgrading from NameGenie
RenameX is the new identity of the same project, beginning with v0.4.0. Close the old app and manually download the new installer from Releases once; the old updater cannot reliably follow the repository rename. The installer retains its original installation ID and preserves the existing settings, templates and SQLite history. Legacy local directory and recovery-journal identifiers are intentionally retained so interrupted operations can still be recovered. Portable users should extract the new ZIP to a separate directory.

### Features

| Feature | Description |
| --- | --- |
| Prefix / suffix | Add text before or after the filename stem |
| Find and replace | Literal text or regular expressions |
| File filters | Semicolon-separated wildcard patterns, e.g. `*.jpg;*.png` |
| Numbering | Optional sequence, start number and zero padding |
| Ordering | Ascending or descending filename order |
| Persian normalization | Convert Arabic Yeh, Kaf and Arabic-Indic digits to Persian forms |
| Live contents & preview | Show direct children immediately; refresh proposed names as rules change |
| File / folder scope | All items, files only, folders only; independent rule tabs and sequences |
| Explorer folder picker | Native Windows folder selection and Quick places (Desktop, Downloads, Documents, etc.) |
| Safety | Reject invalid names, duplicate targets and occupied unselected destinations |
| Undo / Redo | Multi-step persistent per-folder history with keyboard shortcuts and destination checks |
| Rollback and recovery | Two-stage rename, SHA-256 fingerprints, and a pre-operation recovery journal |
| History | Local SQLite history and JSON import/export |
| Extension preservation | Retain the original final extension |
| Saved templates | Save, recall, and delete up to 50 local naming rule templates |
| Selected files | File picker and Explorer right-click → Send to → RenameX; only selected files are processed |
| Online updates | Optional startup check, latest stable version in About, SHA-256 verified download |
| Bilingual workspace | English / فارسی with live LTR/RTL switching and saved preference |
| Appearance and preview | Light / dark themes, split-pane rules, verified original/proposed name table |
| Installer | English and Persian wizard, license, privacy and safe-use information, initial language handoff |

### Quick start

Select files or a whole folder, recall a naming template or set rules, and preview before applying. In Explorer, select files from one folder and use **Send to → RenameX** (on Windows 11, first open Show more options). The installer optionally creates the per-user shortcut; no shell extension or registry-wide modification is needed. The About screen links to the developer website and GitHub, checks GitHub for the latest stable version, and downloads only an official asset with its published SHA-256 digest. Installed users can choose to start the verified installer; portable users extract the verified ZIP manually. No update is installed silently.

Choose English or فارسی and a light or dark appearance in the header. Preferences are saved locally. Setup includes a bilingual information page and MIT license acceptance; its language becomes the initial app language unless a saved preference exists.

1. Choose a folder with the native dialog or Quick places; direct contents appear immediately.
2. Select Files + folders, Files only, or Folders only. Use separate rule tabs to set prefixes, suffixes, replacements, wildcard filters and independent numbering.
3. Review the live proposed names (unchanged names are also listed).
4. Confirm and apply. The selected parent and contents inside renamed child folders are not renamed recursively.

Examples (numbering disabled unless shown):

| Original | Rule | Result |
| --- | --- | --- |
| IMG_2026.jpg | Replace IMG with Photo | Photo_2026.jpg |
| report.pdf | Prefix Archive_ | Archive_report.pdf |
| photo.png | Start 1, padding 3 | photo001.png |
| كتاب١.txt | Persian normalization | کتاب۱.txt |

### Windows downloads and build

Download the Windows x64 installer or portable ZIP from [GitHub Releases](https://github.com/AminAskariX/RenameX/releases). If a new release is still being built, check [Windows executable CI](https://github.com/AminAskariX/RenameX/actions/workflows/windows-build.yml) for its status. The release workflow requires regression tests, portable and installed application launch checks, uninstall, and SHA-256 verification before publication.

Install Qt 6.8.3, MinGW 13.1 x64 and optionally Inno Setup 6. Add qmake, mingw32-make and windeployqt to PATH.

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build-windows.ps1
& "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe" installer/RenameX.iss
```

| Output | Purpose |
| --- | --- |
| `out/RenameX-windows-x64.zip` | Portable package including Qt dependencies |
| `out/RenameX-Setup-x64.exe` | Per-user installer with uninstall support |
| `*.sha256` | CI integrity checksums |

Extract the portable package before launching RenameX.exe. It is not a standalone single-file executable. Alternatively, open RenameX.pro in Qt Creator and select a compatible kit.

### Stable release process

`release-version.txt` defines the release version. A successful build on `main` can publish that version once, with the installer, portable ZIP and both checksums attached. Pull requests and development branches never publish. A published version is never overwritten; bump `release-version.txt` and update `RELEASE_NOTES.md` for the next release.

### History export

Use the history toolbar to save a versioned JSON snapshot of undo/redo batches. Reports contain folder paths, filenames and SHA-256 fingerprints; keep them private if needed. Trusted reports can be imported for the same folder. SQLite restores per-folder history automatically when reopening a folder.

### Preview performance and large folders

Preview work runs in a background task, using a single streaming scan and a virtualized table. The latest changes win when typing or switching folders; Apply remains disabled until a complete, current, valid preview is ready. For more than 10,000 matching entries, the table shows a clearly marked partial inventory, with no proposed changes or Apply action. Choose a narrower name filter or selected subset. Total scan limit: 250,000 directory entries; choose a smaller folder if hit. Actual rename and content fingerprint checks can still take time on large batches. No file contents are read during preview.

### Safety and limitations

Back up important files. Rollback is best effort. Undo/redo history is persisted locally in SQLite. SHA-256 content fingerprints reject modified files before undo/redo. Identical-content replacements and concurrent changes are not reliably detected. Hashing large files can slow operations. Interrupted batches retain `.namegenie-recovery.json` for read-only inspection and conservative rollback. Do not delete the journal before reviewing files. Case-only changes, overlapping rename chains and batches over 10,000 entries are rejected. Power-loss durability is not guaranteed. System, installation and drive-root folders are rejected; still review previews and never process other applications’ or important system-related files. The engine processes direct regular files and child directories only, excluding hidden items, symlinks and junctions. Folder identity is checked by filesystem object ID on the same volume; contents inside the directory are not hashed or changed. Common user special folders, installation/system folders and folders with a pending immediate recovery manifest are protected. Undo/redo history for a renamed child's own path is not automatically migrated. Case-only and overlapping names remain unsupported. The installer is not code-signed. Automated startup and installer smoke tests are required for stable publication; they do not substitute for full manual UI testing.

### Repository structure

| Path | Purpose |
| --- | --- |
| `src/` | Qt interface and rename engine |
| `RenameX.pro` | qmake project |
| `scripts/build-windows.ps1` | Portable build and deployment |
| `installer/RenameX.iss` | Inno Setup definition |
| `.github/workflows/` | Automated builds |

### Roadmap

- [x] Advanced renaming rules and preview
- [x] Persian filename normalization
- [x] Portable build and installer configuration
- [x] Regression test suite and automatic beta release configuration
- [x] Successful Windows CI build and package generation
- [x] Persistent undo/redo and keyboard shortcuts
- [x] Conservative interrupted-operation recovery and JSON history
- [x] Bilingual UI, light/dark themes and interactive preview
- [x] Local templates and selected-files workflow
- [x] About and verified online update downloads
- [x] Direct folder renaming, independent rules, scope filters and live preview
- [ ] Recursive processing, metadata and CLI

<a id="persian"></a>

## فارسی

<div dir="rtl" align="right">

RenameX ابزار دسکتاپ فارسی‌محور برای سازمان‌دهی و تغییر نام گروهی فایل‌هاست. این برنامه با C++17 و Qt توسعه یافته و بدون حساب کاربری یا سرویس ابری، روی سیستم شما اجرا می‌شود.

### مهاجرت از NameGenie
از نسخه 0.4.0، نام همین پروژه به RenameX تغییر یافته است. برنامه قبلی را ببندید و یک‌بار نصب‌کننده جدید را از بخش Releases به‌صورت دستی دریافت و نصب کنید؛ به‌روزرسان قدیمی ممکن است مسیر جدید مخزن را دنبال نکند. شناسه نصب، مسیر داده محلی، تنظیمات، قالب‌ها و تاریخچه SQLite حفظ می‌شوند. شناسه‌های داخلی گزارش بازیابی قدیمی عمداً نگه داشته شده‌اند تا عملیات ناتمام قابل بازیابی باقی بمانند. کاربران نسخه پرتابل، بسته جدید را در پوشه جداگانه استخراج کنند.

### امکانات

| قابلیت | توضیحات |
| --- | --- |
| پیشوند و پسوند | افزودن متن به ابتدا یا انتهای نام فایل |
| جست‌وجو و جایگزینی | متن ساده یا عبارت منظم (Regex) |
| فیلتر فایل | الگوهای جداشده با نقطه‌ویرگول مانند `*.jpg;*.png` |
| شماره‌گذاری | اختیاری، با عدد شروع و تعداد ارقام قابل تنظیم |
| ترتیب پردازش | صعودی یا نزولی بر اساس نام فایل |
| اصلاح نویسه‌های فارسی | تبدیل ی، ک و اعداد عربی به معادل فارسی |
| محتویات و پیش‌نمایش زنده | نمایش فوری آیتم‌های پوشه حتی بدون قانون تغییر نام |
| تغییر نام پوشه‌ها | فیلتر فایل/پوشه/هر دو؛ قوانین و شماره‌گذاری مستقل |
| انتخاب مسیر | پنجره بومی ویندوز و مسیرهای سریع دسکتاپ، دانلودها و اسناد |
| ایمنی | تشخیص نام نامعتبر، مقصد تکراری و تداخل با فایل‌های انتخاب‌نشده |
| Undo / Redo | تاریخچه دائمی چندمرحله‌ای هر پوشه با میان‌بر و بررسی مقصد |
| بازگردانی خطا | تغییر نام دومرحله‌ای، اثر انگشت SHA-256 و گزارش بازیابی پیش از عملیات |
| تاریخچه | ذخیره محلی SQLite و ورود و خروج JSON |
| حفظ پسوند | حفظ آخرین پسوند اصلی فایل |
| قالب‌ها | ذخیره، فراخوانی و حذف حداکثر ۵۰ قالب نام‌گذاری محلی |
| فایل‌های منتخب | انتخاب فایل یا کلیک راست Explorer → Send to → RenameX؛ فقط فایل‌های انتخاب‌شده |
| به‌روزرسانی آنلاین | بررسی اختیاری هنگام اجرا، آخرین نسخه پایدار در About و دانلود با اعتبارسنجی SHA-256 |
| رابط دوزبانه | فارسی و انگلیسی با تغییر زنده RTL/LTR و ذخیره انتخاب |
| ظاهر و پیش‌نمایش | تم روشن/تیره، فضای کاری دوپنجره‌ای و جدول نام اصلی و پیشنهادی |
| نصب‌کننده | مراحل فارسی و انگلیسی، متن مجوز، اطلاعات حریم خصوصی و ایمنی، انتقال زبان اولیه |

### شروع کار

فایل‌های دلخواه یا یک پوشه را انتخاب کنید، قالب را فراخوانی یا قوانین را تنظیم کرده و پیش‌نمایش را بررسی کنید. در Explorer فایل‌های یک پوشه را انتخاب و از کلیک راست، **Send to → RenameX** را بزنید (در ویندوز ۱۱ ابتدا Show more options). نصب‌کننده میانبر اختیاری حساب کاربر را ایجاد می‌کند؛ افزونه سیستمی نصب نمی‌شود. در صفحه درباره، لینک سایت طراح و گیت‌هاب، نسخه جاری و نسخه پایدار جدید و دانلود با اعتبارسنجی SHA-256 در دسترس است. نصب به‌روزرسانی تنها با تأیید کاربر انجام می‌شود؛ کاربران پرتابل بسته را دستی استخراج می‌کنند.

از بالای برنامه زبان فارسی یا انگلیسی و تم روشن یا تیره را انتخاب کنید. تنظیمات محلی ذخیره می‌شوند. نصب‌کننده دوزبانه شامل اطلاعات و پذیرش مجوز MIT است و زبان انتخابی نصب را در اجرای اولیه به برنامه منتقل می‌کند؛ انتخاب قبلی کاربر حفظ می‌شود.

۱. از پنجره بومی ویندوز یا مسیرهای سریع، پوشه را انتخاب کنید؛ محتویات مستقیم بلافاصله نمایش داده می‌شوند.  
۲. حالت فایل‌ها و پوشه‌ها، فقط فایل‌ها یا فقط پوشه‌ها را انتخاب کنید و قوانین مستقل هر زبانه را تنظیم کنید.  
۳. نام‌های اصلی و پیشنهادی در پیش‌نمایش زنده بررسی شوند.  
۴. عملیات را تأیید و اجرا کنید. خود پوشه انتخاب‌شده و محتویات داخل پوشه‌های تغییرنام‌یافته به‌صورت بازگشتی تغییر نمی‌کنند.

### نمونه‌های کاربردی

| نام اولیه | قانون | نتیجه |
| --- | --- | --- |
| IMG_2026.jpg | جایگزینی IMG با Photo | Photo_2026.jpg |
| report.pdf | پیشوند Archive_ | Archive_report.pdf |
| photo.png | شماره شروع ۱، سه رقم | photo001.png |
| كتاب١.txt | اصلاح نویسه‌های فارسی | کتاب۱.txt |

در مثال‌ها شماره‌گذاری به‌جز نمونه سوم غیرفعال است.

### نصب و کامپایل

نصب‌کننده و نسخه پرتابل ویندوز x64 را از [GitHub Releases](https://github.com/AminAskariX/RenameX/releases) دریافت کنید. وضعیت ساخت نسخه جدید در [GitHub Actions](https://github.com/AminAskariX/RenameX/actions/workflows/windows-build.yml) قابل مشاهده است. انتشار پایدار به موفقیت تست‌های رگرسیون، اجرای نسخه پرتابل و نصب‌شده، حذف نصب و اعتبارسنجی SHA-256 وابسته است.

برای ساخت محلی، Qt 6.8.3، کیت MinGW 13.1 x64 و در صورت نیاز Inno Setup 6 را نصب کنید. دستورهای بخش انگلیسی را اجرا کنید یا پروژه را در Qt Creator باز کنید.

نسخه پرتابل را ابتدا استخراج کنید؛ فایل اجرایی به DLLهای همراه نیاز دارد. نصب‌کننده برای نصب در حساب کاربر و بدون نیاز به دسترسی مدیر طراحی شده است.

### فرایند انتشار پایدار

شماره نسخه در `release-version.txt` ثبت می‌شود. پس از موفقیت کنترل‌ها روی شاخه اصلی، نسخه فقط یک‌بار همراه با نصب‌کننده، بسته پرتابل و دو فایل بررسی اصالت منتشر می‌شود. شاخه توسعه و درخواست ادغام نسخه منتشر نمی‌کنند. برای نسخه بعدی شماره نسخه و `RELEASE_NOTES.md` باید به‌روزرسانی شوند؛ نسخه منتشرشده بازنویسی نمی‌شود.

### خروجی تاریخچه

از نوار ابزار تاریخچه می‌توانید گزارش JSON شامل مسیر پوشه، نام فایل‌ها و اثر انگشت SHA-256 ذخیره کنید. گزارش ممکن است اطلاعات خصوصی داشته باشد. ورود گزارش معتبر برای همان پوشه و بازیابی خودکار تاریخچه محلی SQLite هنگام بازکردن پوشه پشتیبانی می‌شود.

### عملکرد پیش‌نمایش و پوشه‌های بزرگ

پیش‌نمایش در پس‌زمینه با اسکن پیوسته و جدول سبک اجرا می‌شود. با تغییر سریع قوانین یا پوشه، فقط آخرین نتیجه معتبر نمایش داده می‌شود و اجرا تا تکمیل پیش‌نمایش معتبر غیرفعال است. اگر بیش از ۱۰٬۰۰۰ مورد مطابق باشد، فهرست به‌صورت آشکار ناقص نمایش داده می‌شود و اجرا غیرفعال می‌ماند. فیلتر نام را محدود کنید یا بخشی را انتخاب کنید. سقف اسکن کلی ۲۵۰٬۰۰۰ مورد است؛ در صورت عبور، پوشه کوچک‌تری انتخاب کنید. اجرای واقعی و هش محتوای فایل‌های بزرگ ممکن است زمان‌بر باشد؛ پیش‌نمایش محتوای فایل‌ها را نمی‌خواند.

### امنیت و محدودیت‌ها

از فایل‌های مهم نسخه پشتیبان تهیه کنید. تاریخچه Undo/Redo هر پوشه در SQLite به‌صورت محلی ذخیره می‌شود. اثر انگشت SHA-256 تغییر محتوای فایل را قبل از بازگردانی بررسی می‌کند؛ جایگزینی با محتوای یکسان یا تغییر هم‌زمان تضمین‌شده تشخیص داده نمی‌شود و بررسی فایل‌های حجیم ممکن است کند باشد. در عملیات ناقص، گزارش `.namegenie-recovery.json` برای بررسی و بازگردانی محافظه‌کارانه باقی می‌ماند؛ آن را پیش از بررسی حذف نکنید. تغییر فقط بزرگی و کوچکی حروف، زنجیره نام‌های هم‌پوشان و عملیات بیش از ۱۰٬۰۰۰ مورد پذیرفته نمی‌شود. بازیابی قطعی پس از قطع برق تضمین نمی‌شود. موتور از پردازش پوشه‌های سیستمی، محل نصب و ریشه درایو جلوگیری می‌کند؛ با این حال فایل‌های متعلق به سایر برنامه‌ها را تغییر نام ندهید. پردازش محدود به فایل‌های عادی و پوشه‌های داخلی مستقیم است؛ موارد پنهان، پیوندهای نمادین و Junction مستثنا هستند. شناسه شیء سیستم فایل برای اعتبارسنجی پوشه استفاده می‌شود و محتوای آن تغییر یا هش نمی‌شود. پوشه‌های ویژه کاربر و پوشه دارای گزارش بازیابی مستقیم محافظت می‌شوند. تاریخچه مستقل مسیر داخلی پوشه پس از تغییر نام آن خودکار منتقل نمی‌شود. نصب‌کننده امضای دیجیتال ندارد و تست آغاز به کار و نصب خودکار پیش‌نیاز انتشار است؛ این تست‌ها جایگزین بررسی دستی کامل رابط نیستند.

### نقشه راه

- [x] قوانین پیشرفته تغییر نام و پیش‌نمایش
- [x] اصلاح نویسه‌های فارسی
- [x] پیکربندی ساخت پرتابل و نصب‌کننده
- [x] مجموعه تست‌های رگرسیون و تنظیم انتشار خودکار بتا
- [x] ساخت موفق بسته‌های ویندوز در CI
- [x] تاریخچه دائمی بازگردانی و اجرای مجدد
- [x] بازیابی محافظه‌کارانه عملیات ناقص و تاریخچه JSON
- [x] رابط دوزبانه، تم روشن و تیره و پیش‌نمایش تعاملی
- [x] قالب‌های محلی و تغییر نام فایل‌های انتخابی
- [x] درباره و دانلود آنلاین اعتبارسنجی‌شده
- [x] تغییر نام پوشه‌های داخلی مستقیم، قواعد مستقل و پیش‌نمایش زنده
- [ ] پردازش بازگشتی، متادیتا و خط فرمان

</div>

---

<div align="center">

## Author · توسعه‌دهنده

**M. Amin Askari | م. امین عسکری**

[GitHub](https://github.com/AminAskariX) · [AminAskariX.ir](https://AminAskariX.ir)

Released under the [MIT License](LICENSE). The installer’s Persian translation uses Peyman Mohammadi’s [Inno Setup translations](https://github.com/peymanr34/inno-setup-translations) (MIT), with attribution in the packaged license files.

**PERSIAN ROOTS. DIGITAL FUTURE.**

<div dir="rtl">ریشه‌های ایرانی، آینده دیجیتال.</div>

</div>
