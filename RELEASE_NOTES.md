# NameGenie v0.3.0 — Bilingual desktop release

## English

- Original jade/mint NameGenie visual identity and multi-resolution Windows icon.
- About dialog with M. Amin Askari, website, GitHub, current/latest stable version.
- Optional online update check and explicit SHA-256 verified installer/portable download; no silent updates.
- Save, recall, and delete local naming templates. File selection and Explorer Send to integration; safe preview before applying.

- Redesigned two-pane desktop workspace with a compact header, structured before/after preview table, responsive rule pane and explicit preview invalidation.
- Live English and Persian (LTR/RTL) language switching, light/dark themes and locally saved preferences.
- Localized application messages and keyboard shortcuts; localized Qt common dialog controls where covered. The underlying OS or Qt may still show some diagnostics in the system language.
- Bilingual installer and uninstaller (English/Farsi), welcome, information, MIT license, safe-use/privacy guidance and completion pages. The installer language initializes the application unless a preference already exists.
- Drive roots, common Windows system locations and the installation directory are protected against renaming. These checks do not replace backups or permissions.
- Automated Windows checks cover regression tests, portable and installed startups in both languages, language handoff, live direction and theme switching, preview invalidation, SQLite and uninstall.

The installer is unsigned; full manual visual validation, independent malware scanning and complete power-loss recovery validation remain outside this automated test suite. No additional legal restrictions beyond MIT are introduced. Persian installer translation: Peyman Mohammadi (MIT).

## فارسی

- هویت بصری یشمی/نعنایی و آیکون چنداندازه‌ای اختصاصی.
- صفحه درباره با اطلاعات طراح، وب‌سایت، گیت‌هاب، نسخه جاری و آخرین نسخه پایدار، بررسی اختیاری و دانلود آنلاین اعتبارسنجی‌شده.
- ذخیره و فراخوانی قالب‌های نام‌گذاری و تغییر نام فایل‌های منتخب از طریق Explorer و پیش‌نمایش.

- فضای کاری دوپنجره‌ای با جدول نام‌های اصلی و پیشنهادی، نوار کنترل فشرده و ابطال پیش‌نمایش در صورت تغییر قوانین.
- تغییر زنده فارسی و انگلیسی، راست‌چین/چپ‌چین، تم روشن و تیره و ذخیره تنظیمات محلی.
- ترجمه پیام‌های اختصاصی برنامه و کنترل‌های رایج پنجره‌های Qt؛ برخی پیام‌های سیستم یا Qt ممکن است با زبان سیستم نمایش داده شوند.
- نصب‌کننده و حذف‌کننده دوزبانه با اطلاعات، شرایط MIT، حریم خصوصی، راهنمای استفاده ایمن و صفحه پایان؛ انتقال زبان نصب به اجرای اولیه.
- محافظت ریشه درایو، پوشه‌های سیستمی رایج ویندوز و مسیر نصب در موتور تغییر نام.
- تست‌های خودکار رگرسیون، اجرا، نصب، زبان‌ها، تغییر جهت و تم، پیش‌نمایش، SQLite و حذف نصب.

نصب‌کننده امضای دیجیتال ندارد. بررسی بصری دستی کامل، اسکن مستقل بدافزار و بازیابی قطعی پس از قطع برق همچنان انجام نشده‌اند. حقوق مجوز MIT بدون محدودیت جدید حفظ می‌شود.

**PERSIAN ROOTS. DIGITAL FUTURE. — ریشه‌های ایرانی، آینده دیجیتال.**

Online update authenticity relies on the HTTPS GitHub release metadata and SHA-256 asset digest, not a publisher code-signing certificate. Windows Explorer manual interaction and real future release installation are not yet manually verified.
