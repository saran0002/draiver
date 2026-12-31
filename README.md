# Draiver

Кроссплатформенный YouTube-клиент для Android и iOS: C++17, Qt 6.9 (Qt Quick / QML), CMake.

Возможности: поиск через YouTube Data API v3 (по названию и ключевым словам или по каналу, сортировка,
пагинация), миниатюры и метаданные, история запросов и просмотров, избранное, встроенный официальный
YouTube IFrame Player, открытие в YouTube / VLC / mpv / системном диалоге / браузере, тёмная и светлая
темы, русский, украинский и английский языки.

Приложение не извлекает видеопотоки и не обходит DRM: внешним плеерам передаётся только обычная ссылка
`https://www.youtube.com/watch?v=…`. **Сможет ли VLC или mpv воспроизвести такую ссылку, зависит от самого
плеера и его версии**; надёжные варианты: встроенный плеер и приложение YouTube.

## Архитектура

```
src/core/       модель Video, разбор длительностей, проверка ID
src/youtube/    построение запросов, разбор ответов, асинхронный клиент с пагинацией
src/storage/    история, избранное (атомарный JSON) и настройки (QSettings)
src/player/     PlayerService и интерфейс PlatformBridge
src/platform/   android/ (JNI + Intent), ios/ (Objective-C++), desktop/ (для разработки и CI)
src/ui/         AppController, модель списка, QML
platform/       манифест и ресурсы Android; Info.plist, иконки, LaunchScreen iOS
tests/          Qt Test
scripts/        сборка и проверки; их же вызывает CI
```

Бизнес-логика собирается в статическую библиотеку `draiver_core` без зависимостей от UI и ОС.
Платформенный код ограничен реализациями `PlatformBridge`. Kotlin- и Swift-приложений нет.

Технологии: Qt Quick, Qt Network, Qt WebView (только мобильные сборки), OpenSSL для Android
([KDAB/android_openssl](https://github.com/KDAB/android_openssl), закреплён по commit), GitHub Actions.
Qt Multimedia не используется: прямые потоки YouTube приложение не проигрывает.

## Настройка YouTube API

1. [Google Cloud Console](https://console.cloud.google.com/) → создать проект → включить **YouTube Data API v3**.
2. Credentials → Create credentials → **API key**; в ограничениях оставить только YouTube Data API v3.
3. Ввести ключ в приложении: **Настройки → Ключ YouTube Data API**. Он хранится на устройстве.

Ограничения ключа по Android-приложению или iOS Bundle ID **не поддерживаются** (приложение не шлёт
соответствующие заголовки). Квота ограничена: поиск заметно дороже остальных запросов.

Можно встроить ключ при сборке: переменная окружения `DRAIVER_YOUTUBE_API_KEY` или секрет `YOUTUBE_API_KEY`.
**Такой ключ извлекается из APK/IPA.** Не делайте этого для публичных релизов без осознанного решения.

## Сборка на компьютере и тесты

```bash
scripts/install_qt.sh desktop          # или установите Qt 6.9 любым способом
cmake -S . -B build/host -G Ninja -DCMAKE_PREFIX_PATH=$HOME/Qt/6.9.3/gcc_64 -DDRAIVER_BUILD_TESTS=ON
cmake --build build/host
ctest --test-dir build/host --output-on-failure
```

После изменения строк интерфейса:

```bash
cmake --build build/host --target update_translations
# добавьте переводы в scripts/translations.py
python3 scripts/translations.py fill && python3 scripts/translations.py check
```

## Сборка Android локально

Нужны: Linux (или macOS с заменой `gcc_64` на `macos` через `QT_HOST_PATH`), JDK 17, CMake ≥ 3.22, Ninja,
Android SDK (`platforms;android-35`, `build-tools;35.0.0`), NDK `27.2.12479018`.

```bash
scripts/install_qt.sh android
export QT_ROOT=$HOME/Qt/6.9.3
export ANDROID_SDK_ROOT=$HOME/Android/Sdk
export ANDROID_NDK_ROOT=$ANDROID_SDK_ROOT/ndk/27.2.12479018
scripts/build_android.sh
# -> dist/Draiver-Android-Universal.apk
adb install -r dist/Draiver-Android-Universal.apk
```

Один APK содержит `arm64-v8a`, `armeabi-v7a`, `x86_64` (около 50 МБ). Минимум Android 9 (API 28), target 35.
`scripts/verify_apk.sh` проверяет ABI, OpenSSL, выравнивание и подпись.

## Сборка iOS локально

Нужны macOS и актуальный Xcode. Минимальная iOS 16; iPhone и iPad, arm64.

```bash
scripts/install_qt.sh ios
export QT_ROOT=$HOME/Qt/6.9.3
scripts/build_ios.sh debug     # проверка компиляции без подписи
# Release: задайте пять переменных IOS_* (см. ниже)
scripts/build_ios.sh release   # -> dist/Draiver-iOS.ipa
```

Для запуска на своём устройстве из Xcode: выполните `debug`, откройте
`build/ios-debug/Draiver.xcodeproj`, выберите свою Team.

## Apple Code Signing

Нужно участие в Apple Developer Program.

1. **Certificates**: создайте *Apple Distribution* (или *Apple Development*), установите в Keychain Access,
   экспортируйте вместе с закрытым ключом в `cert.p12` с паролем.
2. **Identifiers**: зарегистрируйте App ID, например `com.yourname.draiver`.
3. **Devices** (для Ad Hoc / Development): добавьте UDID устройств.
4. **Profiles**: создайте профиль для этого App ID и сертификата, скачайте `.mobileprovision`.

Способ экспорта определяется по профилю автоматически: Development, Ad Hoc, Enterprise или App Store.
IPA из App Store-профиля нельзя установить напрямую: он предназначен для загрузки в App Store Connect.

## GitHub Secrets

Settings → Secrets and variables → Actions → New repository secret.

| Секрет | Обязателен | Значение |
|---|---|---|
| `IOS_CERTIFICATE_BASE64` | для IPA | `base64 -i cert.p12 \| pbcopy` |
| `IOS_CERTIFICATE_PASSWORD` | для IPA | пароль от `.p12` |
| `IOS_PROVISIONING_PROFILE_BASE64` | для IPA | `base64 -i profile.mobileprovision \| pbcopy` |
| `IOS_TEAM_ID` | для IPA | 10 символов из Membership details |
| `IOS_BUNDLE_ID` | для IPA | App ID из профиля |
| `ANDROID_KEYSTORE_BASE64` | для релизов | `base64 -w0 release.jks` |
| `ANDROID_KEYSTORE_PASSWORD` | вместе с ним | пароль хранилища |
| `ANDROID_KEY_ALIAS` | вместе с ним | alias ключа |
| `ANDROID_KEY_PASSWORD` | если отличается | пароль ключа |
| `YOUTUBE_API_KEY` | нет | встраиваемый ключ (см. предупреждение выше) |

Создать Android-ключ (сохраните его: без него нельзя выпускать обновления):

```bash
keytool -genkeypair -v -keystore release.jks -alias draiver -keyalg RSA -keysize 4096 -validity 10000
```

Без Android-секретов APK подписывается временным debug-ключом: он устанавливается, но следующую сборку
нельзя поставить поверх (сначала удалите приложение).

## GitHub Actions

| Workflow | Что делает |
|---|---|
| `ci.yml` | проверки исходников и конфигурации, unit-тесты, сборка на хосте, QML smoke-test; на тегах — релиз |
| `android.yml` | универсальный APK, затем установка и запуск на эмуляторе |
| `ios.yml` | неподписанная Debug-сборка; при наличии секретов — подписанный IPA |

Запуск: push в `main`, pull request, вручную (`workflow_dispatch`), тег `vX.Y.Z` (через `ci.yml`).
Если секретов iOS нет, появляется предупреждение и IPA **не создаётся**; неподписанный архив за IPA не выдаётся.
При ручном запуске `ios.yml` можно включить `require_signing`, чтобы это было ошибкой.

## Где взять APK и IPA

**Actions** → нужный запуск → **Artifacts** (GitHub отдаёт их в zip):
`Draiver-Android-Universal`, `Draiver-iOS`, а также логи, отчёт тестов и `build-info.txt`
(версии Qt, SDK, NDK, commit SHA). APK/IPA хранятся 30 дней, логи 14.

## Создание Release

```bash
git tag v1.0.0
git push origin v1.0.0
```

`ci.yml` прогонит проверки, соберёт APK и IPA (при наличии секретов) и создаст GitHub Release с файлами,
`SHA256SUMS.txt`, номером версии и информацией о сборке. Номер сборки равен числу коммитов.

## Лицензии

Код: MIT (см. `LICENSE`). Qt используется под LGPLv3, OpenSSL под Apache 2.0; при распространении
соблюдайте их условия (для статически собираемого iOS-приложения LGPL требует особого внимания).
Использование YouTube API регулируется
[YouTube API Services Terms](https://developers.google.com/youtube/terms/api-services-terms-of-service).
