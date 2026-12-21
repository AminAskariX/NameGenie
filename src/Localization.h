#pragma once
#include <QString>
#include <QTranslator>
#include <QHash>

namespace ng {
inline bool &persian() { static thread_local bool value = false; return value; }
inline QString text(const char *en, const char *fa) {
    return QString::fromUtf8(persian() ? fa : en);
}
// Qt's shared widget messages used by our non-native dialogs and standard buttons.
// Untranslated platform-specific diagnostics are intentionally left intact.
class WidgetTranslator final : public QTranslator {
public:
    using QTranslator::QTranslator;
    bool isEmpty() const override { return false; }
    QString translate(const char *, const char *source, const char *, int = -1) const override {
        if (!persian() || !source) return {};
        static const QHash<QString, QString> words{
            {"OK","تأیید"},{"&OK","&تأیید"},{"Cancel","انصراف"},{"&Cancel","&انصراف"},
            {"Yes","بله"},{"&Yes","&بله"},{"No","خیر"},{"&No","&خیر"},
            {"Save","ذخیره"},{"&Save","&ذخیره"},{"Open","باز کردن"},{"&Open","&باز کردن"},
            {"Choose","انتخاب"},{"&Choose","&انتخاب"},{"Select","انتخاب"},{"Close","بستن"},
            {"&Close","&بستن"},{"Show Details...","نمایش جزئیات..."},{"Hide Details...","پنهان کردن جزئیات..."},
            {"Look in:","مسیر:"},{"File name:","نام فایل:"},{"Files of type:","نوع فایل:"},
            {"Directory:","پوشه:"},{"Computer","رایانه"},{"Home","خانه"},{"Recent Places","مسیرهای اخیر"},
            {"Name","نام"},{"Size","اندازه"},{"Type","نوع"},{"Date Modified","آخرین تغییر"},
            {"All Files (*)","همه فایل‌ها (*)"},{"New Folder","پوشه جدید"},{"&New Folder","&پوشه جدید"},
            {"Create New Folder","ایجاد پوشه جدید"},{"Change to parent directory","رفتن به پوشه بالاتر"},
            {"List View","نمای فهرست"},{"Detail View","نمای جزئیات"},{"Back","قبلی"},{"Forward","بعدی"},
            {"Undo","بازگردانی"},{"Redo","اجرای مجدد"},{"Cut","برش"},{"Copy","کپی"},{"Paste","چسباندن"},
            {"Delete","حذف"},{"Select All","انتخاب همه"}
        };
        return words.value(QString::fromUtf8(source));
    }
};
}
