<div align="center">

# 🪄 NameGenie

**Smart batch file renaming · تغییر نام هوشمند گروهی فایل‌ها**

[![Windows build](https://github.com/AminAskariX/NameGenie/actions/workflows/windows-build.yml/badge.svg)](https://github.com/AminAskariX/NameGenie/actions/workflows/windows-build.yml)
[![License](https://img.shields.io/badge/license-MIT-blue)](LICENSE)
[![Qt](https://img.shields.io/badge/Qt-6.8-41CD52)](https://www.qt.io/)
[![C++](https://img.shields.io/badge/C%2B%2B-17-00599C)](https://isocpp.org/)

[English](#english) · [فارسی](#persian) · [Releases](https://github.com/AminAskariX/NameGenie/releases) · [Issues](https://github.com/AminAskariX/NameGenie/issues)

</div>

<a id="english"></a>

## English

NameGenie is a Persian-first desktop utility for organizing files with configurable batch renaming rules, built with C++17 and Qt Widgets. It works locally without an account or cloud service.

### Features

| Feature | Description |
| --- | --- |
| Prefix / suffix | Add text before or after the filename stem |
| Find and replace | Literal text or regular expressions |
| File filters | Semicolon-separated wildcard patterns, e.g. `*.jpg;*.png` |
| Numbering | Optional sequence, start number and zero padding |
| Ordering | Ascending or descending filename order |
| Persian normalization | Convert Arabic Yeh, Kaf and Arabic-Indic digits to Persian forms |
| Preview | Review proposed names before confirmation |
| Safety | Reject invalid names, duplicate targets and occupied unselected destinations |
| Undo / Redo | Multi-step session history with keyboard shortcuts and destination checks |
| Rollback | Two-stage rename with best-effort restoration on failure |
| Extension preservation | Retain the original final extension |

### Quick start

1. Select a folder.
2. Configure filters and naming rules.
3. Preview the changes.
4. Confirm and apply.

Examples (numbering disabled unless shown):

| Original | Rule | Result |
| --- | --- | --- |
| IMG_2026.jpg | Replace IMG with Photo | Photo_2026.jpg |
| report.pdf | Prefix Archive_ | Archive_report.pdf |
| photo.png | Start 1, padding 3 | photo001.png |
| كتاب١.txt | Persian normalization | کتاب۱.txt |

### Windows downloads and build

The portable ZIP and installer are configured in [Windows executable CI](https://github.com/AminAskariX/NameGenie/actions/workflows/windows-build.yml). Download artifacts after a successful run. These packages are under development; availability and successful compilation are not yet confirmed.

Install Qt 6.8.3, MinGW 13.1 x64 and optionally Inno Setup 6. Add qmake, mingw32-make and windeployqt to PATH.

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build-windows.ps1
& "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe" installer/NameGenie.iss
```

| Output | Purpose |
| --- | --- |
| `out/NameGenie-windows-x64.zip` | Portable package including Qt dependencies |
| `out/NameGenie-Setup-x64.exe` | Per-user installer with uninstall support |
| `*.sha256` | CI integrity checksums |

Extract the portable package before launching NameGenie.exe. It is not a standalone single-file executable. Alternatively, open NameGenie.pro in Qt Creator and select a compatible kit.

### Automated beta releases

After merging into main, successful regression tests, Windows packaging and SHA-256 verification are required before publication. The workflow creates a sequential `v0.2.0-beta.N` tag and GitHub-generated release notes, with the portable ZIP, installer and checksums attached. Pull requests never publish releases. Stable releases remain a separate decision.

### History export

Use the history toolbar to save a versioned JSON snapshot of undo/redo batches. Reports contain folder paths, filenames and SHA-256 fingerprints; keep them private if needed. Import and automatic history restoration are not yet supported.

### Safety and limitations

Back up important files. Rollback is best effort. Undo/redo is available within the current folder session; selecting another folder or closing the app clears history. SHA-256 content fingerprints reject modified files before undo/redo. Identical-content replacements and concurrent changes are not reliably detected. Hashing large files can slow operations. Persistent history and crash recovery are not implemented. The current engine processes regular files in one folder, excludes symbolic links, and does not recurse. The installer is not code-signed. Windows runtime validation is pending.

### Repository structure

| Path | Purpose |
| --- | --- |
| `src/` | Qt interface and rename engine |
| `NameGenie.pro` | qmake project |
| `scripts/build-windows.ps1` | Portable build and deployment |
| `installer/NameGenie.iss` | Inno Setup definition |
| `.github/workflows/` | Automated builds |

### Roadmap

- [x] Advanced renaming rules and preview
- [x] Persian filename normalization
- [x] Portable build and installer configuration
- [x] Regression test suite and automatic beta release configuration
- [ ] Verified Windows packages and successful CI execution
- [x] Session undo/redo and keyboard shortcuts
- [ ] Persistent operation history and crash recovery
- [ ] Bilingual UI, light/dark themes and interactive preview
- [ ] Presets, recursive processing, metadata and CLI

<a id="persian"></a>

## فارسی

<div dir="rtl" align="right">

NameGenie ابزار دسکتاپ فارسی‌محور برای سازمان‌دهی و تغییر نام گروهی فایل‌هاست. این برنامه با C++17 و Qt توسعه یافته و بدون حساب کاربری یا سرویس ابری، روی سیستم شما اجرا می‌شود.

### امکانات

| قابلیت | توضیحات |
| --- | --- |
| پیشوند و پسوند | افزودن متن به ابتدا یا انتهای نام فایل |
| جست‌وجو و جایگزینی | متن ساده یا عبارت منظم (Regex) |
| فیلتر فایل | الگوهای جداشده با نقطه‌ویرگول مانند `*.jpg;*.png` |
| شماره‌گذاری | اختیاری، با عدد شروع و تعداد ارقام قابل تنظیم |
| ترتیب پردازش | صعودی یا نزولی بر اساس نام فایل |
| اصلاح نویسه‌های فارسی | تبدیل ی، ک و اعداد عربی به معادل فارسی |
| پیش‌نمایش | بررسی نام پیشنهادی قبل از تأیید |
| ایمنی | تشخیص نام نامعتبر، مقصد تکراری و تداخل با فایل‌های انتخاب‌نشده |
| Undo / Redo | تاریخچه چندمرحله‌ای نشست با میان‌بر و بررسی مقصد |
| بازگردانی خطا | تغییر نام دومرحله‌ای و تلاش برای بازگردانی در صورت شکست |
| حفظ پسوند | حفظ آخرین پسوند اصلی فایل |

### شروع کار

۱. پوشه را انتخاب کنید.  
۲. فیلترها و قوانین نام‌گذاری را تنظیم کنید.  
۳. پیش‌نمایش را بررسی کنید.  
۴. عملیات را تأیید و اجرا کنید.

### نمونه‌های کاربردی

| نام اولیه | قانون | نتیجه |
| --- | --- | --- |
| IMG_2026.jpg | جایگزینی IMG با Photo | Photo_2026.jpg |
| report.pdf | پیشوند Archive_ | Archive_report.pdf |
| photo.png | شماره شروع ۱، سه رقم | photo001.png |
| كتاب١.txt | اصلاح نویسه‌های فارسی | کتاب۱.txt |

در مثال‌ها شماره‌گذاری به‌جز نمونه سوم غیرفعال است.

### نصب و کامپایل

نسخه پرتابل و نصب‌کننده ویندوز در [GitHub Actions](https://github.com/AminAskariX/NameGenie/actions/workflows/windows-build.yml) پیکربندی شده‌اند. پس از اجرای موفق، بسته‌ها از بخش Artifacts قابل دریافت خواهند بود. ساخت موفق و اجرای واقعی هنوز تأیید نشده است.

برای ساخت محلی، Qt 6.8.3، کیت MinGW 13.1 x64 و در صورت نیاز Inno Setup 6 را نصب کنید. دستورهای بخش انگلیسی را اجرا کنید یا پروژه را در Qt Creator باز کنید.

نسخه پرتابل را ابتدا استخراج کنید؛ فایل اجرایی به DLLهای همراه نیاز دارد. نصب‌کننده برای نصب در حساب کاربر و بدون نیاز به دسترسی مدیر طراحی شده است.

### انتشار خودکار نسخه بتا

پس از ادغام در main، انتشار تنها پس از موفقیت تست‌ها، ساخت بسته‌های ویندوز و بررسی SHA-256 انجام می‌شود. شماره بتا به‌صورت متوالی افزایش می‌یابد و توضیحات انتشار از تغییرات GitHub تولید می‌شوند. درخواست‌های مشارکت نسخه منتشر نمی‌کنند. انتشار پایدار نیازمند تصمیم جداگانه است.

### خروجی تاریخچه

از نوار ابزار تاریخچه می‌توانید گزارش JSON شامل مسیر پوشه، نام فایل‌ها و اثر انگشت SHA-256 ذخیره کنید. گزارش ممکن است اطلاعات خصوصی داشته باشد. ورود مجدد گزارش و بازیابی خودکار تاریخچه هنوز پشتیبانی نمی‌شود.

### امنیت و محدودیت‌ها

از فایل‌های مهم نسخه پشتیبان تهیه کنید. Undo/Redo در نشست فعلی پوشه در دسترس است؛ تغییر پوشه یا بستن برنامه تاریخچه را پاک می‌کند. اثر انگشت SHA-256 تغییر محتوای فایل را قبل از بازگردانی بررسی می‌کند؛ جایگزینی با محتوای یکسان یا تغییر هم‌زمان تضمین‌شده تشخیص داده نمی‌شود و بررسی فایل‌های حجیم ممکن است کند باشد و بازیابی پس از قطع برق هنوز پیاده‌سازی نشده است. پردازش فعلاً محدود به فایل‌های عادی یک پوشه است و پیوندهای نمادین را شامل نمی‌شود. نصب‌کننده امضای دیجیتال ندارد و تست اجرایی ویندوز هنوز انجام نشده است.

### نقشه راه

- [x] قوانین پیشرفته تغییر نام و پیش‌نمایش
- [x] اصلاح نویسه‌های فارسی
- [x] پیکربندی ساخت پرتابل و نصب‌کننده
- [x] مجموعه تست‌های رگرسیون و تنظیم انتشار خودکار بتا
- [ ] تأیید بسته‌های ویندوز و اجرای موفق CI
- [x] بازگردانی و اجرای مجدد در نشست فعلی
- [ ] تاریخچه دائمی و بازیابی پس از خرابی
- [ ] رابط دوزبانه، تم روشن و تیره و پیش‌نمایش تعاملی
- [ ] الگوهای آماده، زیرپوشه‌ها، متادیتا و خط فرمان

</div>

---

<div align="center">

## Author · توسعه‌دهنده

**M. Amin Askari | م. امین عسکری**

[GitHub](https://github.com/AminAskariX) · [AminAskariX.ir](https://AminAskariX.ir)

Released under the [MIT License](LICENSE).

**PERSIAN ROOTS. DIGITAL FUTURE.**

<div dir="rtl">ریشه‌های ایرانی، آینده دیجیتال.</div>

</div>
