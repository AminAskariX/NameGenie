# NameGenie v0.3.2 — Preview stability and large folders

## English

- Move inventory and preview planning off the GUI thread, with cancellation, debounce, a single active worker, and generation checks so outdated results cannot replace the latest selection.
- Replace per-cell table widgets and per-row icon lookups with a lightweight virtual table model and fixed type column.
- Stream directory entries once per preview, compile wildcards once, and reuse the same inventory for collision checks and naming proposals.
- For over 10,000 matches, show a partial inventory with an explicit warning; do not permit partial execution. Cap overall scans at 250,000 entries.
- Revalidate the complete displayed entry list and exact proposed names immediately before committing a rename. Keep file selection across successful renamed entries.
- Extend Windows package smoke tests with a 1,600-entry mixed folder, actual debounced typing, invalid regex, scope changes and rapid folder switching; add a real over-limit fixture to engine tests.

The rename/undo operation itself remains synchronous and may take time while hashing large files. The installer is unsigned. Manual Windows 10/11 verification and exact reproduction of the customer's original crash require their environment or diagnostic logs.

## فارسی

- انتقال اسکن و پیش‌نمایش به پردازش پس‌زمینه، لغو درخواست قبلی، تأخیر کوتاه پس از تایپ و نمایش فقط جدیدترین نتیجه.
- جایگزینی جدول سلولی سنگین با مدل سبک؛ حذف ساخت آیتم و آیکون مجزا برای هر ردیف.
- اسکن پیوسته یک‌مرحله‌ای، کامپایل یک‌باره فیلترهای wildcard و استفاده از فهرست واحد برای بررسی تداخل و نام پیشنهادی.
- نمایش فهرست ناقص با هشدار برای بیش از ۱۰٬۰۰۰ مورد مطابق و غیرفعال‌بودن اجرا؛ سقف اسکن ۲۵۰٬۰۰۰ مورد.
- اعتبارسنجی مجدد فهرست و نام‌های پیشنهادی پیش از اجرا؛ حفظ محدوده انتخابی پس از تغییر نام موفق.
- گسترش آزمون‌های ویندوز با ۱۶۰۰ آیتم ترکیبی، تایپ پی‌درپی، Regex نامعتبر، تغییر نوع و تعویض سریع پوشه و آزمون عبور از سقف ایمن عملیات.

اجرای واقعی تغییر نام و هش فایل‌های بزرگ ممکن است زمان‌بر باشد. نصب‌کننده فاقد امضای دیجیتال است. بازتولید دقیق کرش گزارش‌شده در محیط کاربر و بررسی دستی ویندوز ۱۰/۱۱ به‌صورت مستقل باقی می‌ماند.

**PERSIAN ROOTS. DIGITAL FUTURE. — ریشه‌های ایرانی، آینده دیجیتال.**
