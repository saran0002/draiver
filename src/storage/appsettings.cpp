#include "storage/appsettings.h"

namespace draiver {

AppSettings::AppSettings(const QString &iniPath, const QString &builtInKey, QObject *parent)
    : QObject(parent),
      m_settings(iniPath.isEmpty() ? new QSettings(this)
                                   : new QSettings(iniPath, QSettings::IniFormat, this)),
      m_builtInKey(builtInKey.trimmed())
{
}

QString AppSettings::userApiKey() const
{
    return m_settings->value("apiKey").toString();
}

QString AppSettings::effectiveApiKey() const
{
    const QString user = userApiKey();
    return user.isEmpty() ? m_builtInKey : user;
}

void AppSettings::setApiKey(const QString &key)
{
    const QString k = key.trimmed();
    if (k == userApiKey())
        return;
    m_settings->setValue("apiKey", k);
    emit apiKeyChanged();
}

QString AppSettings::theme() const
{
    return m_settings->value("theme", "system").toString();
}

void AppSettings::setTheme(const QString &theme)
{
    if (theme == this->theme() || !QStringList{"system", "light", "dark"}.contains(theme))
        return;
    m_settings->setValue("theme", theme);
    emit themeChanged();
}

QString AppSettings::language() const
{
    return m_settings->value("language", "system").toString();
}

void AppSettings::setLanguage(const QString &language)
{
    if (language == this->language()
        || !QStringList{"system", "en", "ru", "uk"}.contains(language))
        return;
    m_settings->setValue("language", language);
    emit languageChanged();
}

QString AppSettings::resolveLanguage(const QString &setting, const QString &systemLocale)
{
    if (setting != u"system")
        return setting;
    const QString code = systemLocale.left(2).toLower();
    return (code == u"ru" || code == u"uk") ? code : QStringLiteral("en");
}

} // namespace draiver
