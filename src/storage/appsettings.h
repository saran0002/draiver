#pragma once

#include <QObject>
#include <QSettings>

namespace draiver {

class AppSettings : public QObject {
    Q_OBJECT
public:
    /// An empty iniPath uses the native per-app settings store.
    explicit AppSettings(const QString &iniPath = {}, const QString &builtInKey = {},
                         QObject *parent = nullptr);

    QString userApiKey() const;
    /// The user's key, or the key injected at build time.
    QString effectiveApiKey() const;
    bool hasBuiltInKey() const { return !m_builtInKey.isEmpty(); }
    void setApiKey(const QString &key);

    QString theme() const; // system | light | dark
    void setTheme(const QString &theme);

    QString language() const; // system | en | ru | uk
    void setLanguage(const QString &language);
    /// Resolves "system" against a locale name such as "uk_UA".
    static QString resolveLanguage(const QString &setting, const QString &systemLocale);

signals:
    void apiKeyChanged();
    void themeChanged();
    void languageChanged();

private:
    QSettings *m_settings;
    QString m_builtInKey;
};

} // namespace draiver
