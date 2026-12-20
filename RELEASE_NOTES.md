# NameGenie v0.3.1 — Folder workflows and live preview

## English

- Fixed folder selection: use the native Windows directory dialog and quick places for Desktop, Downloads, Documents, Pictures, Music, Videos and Home. The separate file picker has working type filters.
- Show matching files and folders immediately, including unchanged names; live preview refreshes after rule edits and disables Apply while stale or invalid.
- Independent file and folder rule tabs: prefixes, suffixes, find/replace, wildcard filters, Persian normalization and sequence numbering. Filter Files + folders, Files only, or Folders only.
- Rename direct child folders without renaming their contents or the selected parent. Preserve dotted folder names, verify filesystem object identities, use the existing journal, and support mixed-batch undo/redo.
- Improve mirrored margins, form layouts, tab controls, dropdown arrows, menu and button states in English/Persian and light/dark.
- Extend automated tests for inventory, folder selection, collisions, mixed operations, history, interrupted recovery and child-journal protection; package checks verify the immediate preview and scope transitions.

Folder rename is nonrecursive; reparse points, hidden entries, protected special folders and directories containing a direct unfinished journal are excluded or rejected. Case-only and overlapping renames are unsupported. Folder identities are not content hashes. Manual visual verification of the native dialog and upgrade on Windows 11 remains recommended. The installer remains unsigned.

## فارسی

- اصلاح انتخاب پوشه با پنجره بومی ویندوز و مسیرهای سریع دسکتاپ، دانلودها، اسناد و پوشه‌های رایج؛ فیلترهای کاربردی در پنجره انتخاب فایل.
- نمایش فوری محتوای مستقیم پوشه، حتی بدون تغییر نام، و به‌روزرسانی خودکار پیش‌نمایش بعد از تنظیم قوانین.
- فیلتر نمایش فایل‌ها، پوشه‌ها یا هر دو؛ زبانه و قواعد مستقل فایل و پوشه برای پیشوند، پسوند، جست‌وجو، فیلتر، اصلاح نویسه و شماره‌گذاری.
- تغییر نام پوشه‌های داخلی مستقیم بدون تغییر محتوای آن‌ها یا پوشه انتخاب‌شده، حفظ نقطه در نام پوشه و پشتیبانی از Undo/Redo و گزارش بازیابی.
- بهبود حاشیه‌های دوطرفه، فرم‌ها، دکمه‌ها، لیست‌های بازشونده و زبانه‌ها در فارسی و انگلیسی.
- گسترش تست‌های خودکار برای نمایش محتوا، عملیات ترکیبی، تداخل نام، تاریخچه، بازیابی و محافظت گزارش ناقص.

پردازش بازگشتی انجام نمی‌شود؛ موارد پنهان، پیوندی و پوشه‌های خاص محافظت می‌شوند. تغییر صرفاً بزرگی و کوچکی حروف و نام‌های هم‌پوشان مجاز نیست. شناسه پوشه جایگزین هش محتوای آن نیست. بررسی دستی ظاهر و نصب/به‌روزرسانی روی ویندوز ۱۱ همچنان توصیه می‌شود. نصب‌کننده بدون امضای دیجیتال است.

**PERSIAN ROOTS. DIGITAL FUTURE. — ریشه‌های ایرانی، آینده دیجیتال.**
