#!/usr/bin/env python3
"""Fill and verify the Qt translation files.

The .ts files are produced by lupdate (cmake --build <dir> --target update_translations).
  translations.py fill   - write the ru/uk/en texts from the table below
  translations.py check  - fail if any message is missing a translation
"""
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent / "translations"

# source: (ru, uk)
TABLE = {
    "%1B": ("%1 млрд", "%1 млрд"),
    "%1M": ("%1 млн", "%1 млн"),
    "%1K": ("%1 тыс.", "%1 тис."),
    "Views: %1": ("Просмотры: %1", "Перегляди: %1"),
    "Could not save data on this device": ("Не удалось сохранить данные на устройстве", "Не вдалося зберегти дані на пристрої"),
    "Add a YouTube Data API key in Settings to search.": ("Для поиска добавьте ключ YouTube Data API в настройках.", "Для пошуку додайте ключ YouTube Data API в налаштуваннях."),
    "No internet connection. Check your network and try again.": ("Нет подключения к интернету. Проверьте сеть и повторите.", "Немає з’єднання з інтернетом. Перевірте мережу та повторіть."),
    "YouTube did not respond in time.": ("YouTube не ответил вовремя.", "YouTube не відповів вчасно."),
    "Could not establish a secure connection.": ("Не удалось установить защищённое соединение.", "Не вдалося встановити захищене з’єднання."),
    "The API key is invalid. Check it in Settings.": ("Неверный API-ключ. Проверьте его в настройках.", "Недійсний API-ключ. Перевірте його в налаштуваннях."),
    "The daily YouTube API quota is used up. Try again later.": ("Дневная квота YouTube API исчерпана. Попробуйте позже.", "Денну квоту YouTube API вичерпано. Спробуйте пізніше."),
    "Access denied. Check the API key restrictions.": ("Доступ запрещён. Проверьте ограничения API-ключа.", "Доступ заборонено. Перевірте обмеження API-ключа."),
    "YouTube rejected the request.": ("YouTube отклонил запрос.", "YouTube відхилив запит."),
    "YouTube is temporarily unavailable.": ("YouTube временно недоступен.", "YouTube тимчасово недоступний."),
    "Received an unexpected response.": ("Получен неожиданный ответ.", "Отримано неочікувану відповідь."),
    "No channel with this name was found.": ("Канал с таким названием не найден.", "Канал із такою назвою не знайдено."),
    "LIVE": ("ЭФИР", "НАЖИВО"),
    "YouTube app": ("Приложение YouTube", "Застосунок YouTube"),
    "Choose an app…": ("Выбрать приложение…", "Вибрати застосунок…"),
    "Browser": ("Браузер", "Браузер"),
    "Open video with": ("Открыть видео в", "Відкрити відео в"),
    "This player is not installed.": ("Этот плеер не установлен.", "Цей плеєр не встановлено."),
    "Could not open the video.": ("Не удалось открыть видео.", "Не вдалося відкрити відео."),
    "Channel name": ("Название канала", "Назва каналу"),
    "Title, author or keywords": ("Название, автор или ключевые слова", "Назва, автор або ключові слова"),
    "Search": ("Поиск", "Пошук"),
    "Videos": ("Видео", "Відео"),
    "Channel": ("Канал", "Канал"),
    "Relevance": ("По релевантности", "За релевантністю"),
    "Newest": ("Сначала новые", "Спочатку нові"),
    "Most viewed": ("По просмотрам", "За переглядами"),
    "Open Settings": ("Открыть настройки", "Відкрити налаштування"),
    "Try again": ("Повторить", "Повторити"),
    "Recent searches": ("Недавние запросы", "Нещодавні запити"),
    "Clear": ("Очистить", "Очистити"),
    "Nothing found": ("Ничего не найдено", "Нічого не знайдено"),
    "Load more": ("Загрузить ещё", "Завантажити ще"),
    "Watch here": ("Смотреть здесь", "Дивитися тут"),
    "Remove from favorites": ("Убрать из избранного", "Прибрати з обраного"),
    "Add to favorites": ("Добавить в избранное", "Додати в обране"),
    "Open in external player": ("Открыть во внешнем плеере", "Відкрити в зовнішньому плеєрі"),
    "%1 (not installed)": ("%1 (не установлен)", "%1 (не встановлено)"),
    "Third-party players receive the normal YouTube link. Whether they can play it depends on the player.": (
        "Сторонние плееры получают обычную ссылку YouTube. Сможет ли плеер её воспроизвести, зависит от него.",
        "Сторонні плеєри отримують звичайне посилання YouTube. Чи зможе плеєр його відтворити, залежить від нього."),
    "Clear history": ("Очистить историю", "Очистити історію"),
    "Clear watch history?": ("Очистить историю просмотров?", "Очистити історію переглядів?"),
    "Theme": ("Тема", "Тема"),
    "System": ("Системная", "Системна"),
    "Auto": ("Авто", "Авто"),
    "Light": ("Светлая", "Світла"),
    "Dark": ("Тёмная", "Темна"),
    "Language": ("Язык", "Мова"),
    "YouTube Data API key": ("Ключ YouTube Data API", "Ключ YouTube Data API"),
    "Built-in key is used": ("Используется встроенный ключ", "Використовується вбудований ключ"),
    "Paste your key": ("Вставьте ваш ключ", "Вставте ваш ключ"),
    "Save key": ("Сохранить ключ", "Зберегти ключ"),
    "Saved": ("Сохранено", "Збережено"),
    "Create a key in Google Cloud Console with YouTube Data API v3 enabled. It is stored only on this device.": (
        "Создайте ключ в Google Cloud Console с включённым YouTube Data API v3. Он хранится только на этом устройстве.",
        "Створіть ключ у Google Cloud Console з увімкненим YouTube Data API v3. Він зберігається лише на цьому пристрої."),
    "History": ("История", "Історія"),
    "Favorites": ("Избранное", "Обране"),
    "Settings": ("Настройки", "Налаштування"),
    "Back": ("Назад", "Назад"),
    "Videos you watch will appear here.": ("Здесь появятся просмотренные видео.", "Тут з’являться переглянуті відео."),
    "Favorite videos will appear here.": ("Здесь появятся избранные видео.", "Тут з’являться обрані відео."),
}


def main(mode: str) -> int:
    problems = []
    for column, lang in ((None, "en"), (0, "ru"), (1, "uk")):
        path = ROOT / f"draiver_{lang}.ts"
        tree = ET.parse(path)
        for message in tree.getroot().iter("message"):
            source = message.findtext("source")
            node = message.find("translation")
            if node.get("type") in ("vanished", "obsolete"):
                continue
            if mode == "fill":
                text = source if column is None else TABLE.get(source, (None, None))[column]
                if text is not None:
                    node.text = text
                    node.attrib.pop("type", None)
            if not node.text or node.get("type") == "unfinished":
                problems.append(f"{lang}: {source}")
        if mode == "fill":
            tree.write(path, encoding="utf-8", xml_declaration=True)
    for p in problems:
        print("untranslated", p)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1] if len(sys.argv) > 1 else "check"))
