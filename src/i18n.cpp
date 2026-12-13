// i18n.cpp - the dictionary. English is the source text and the key; Russian and
// Simplified Chinese are carried beside it. A row that is missing falls back to
// English, so a half-finished translation never shows an empty label.
#include "i18n.hpp"

#include <cstring>

namespace
{
struct Row
{
    const char* en;
    const char* ru;
    const char* zh;
};

// The first three languages of the reference manager, in its order: English, Russian,
// Chinese. Every line the window can print lives here.
const Row kRows[] = {
    {"HUD", "HUD", "HUD"},
    {"Terrain", "Ландшафт", "地形"},
    {"Menu", "Меню", "菜单"},
    {"Cursor", "Курсор", "光标"},
    {"Font", "Шрифты", "字体"},
    {"Optimization", "Оптимизация", "优化"},
    {"Trees", "Деревья", "树木"},
    {"River", "Река", "河流"},
    {"Effects", "Эффекты", "特效"},
    {"Mega-kill", "Мультикилл", "多杀"},
    {"Couriers", "Курьеры", "信使"},
    {"Wards", "Варды", "守卫"},
    {"Emblems", "Эмблемы", "徽章"},
    {"Versus screens", "Экраны Versus", "对战画面"},
    {"Pedestals", "Пьедесталы", "底座"},
    {"Ranks", "Ранги", "段位"},
    {"Shaders", "Шейдеры", "着色器"},
    {"Announcers", "Анонсеры", "解说"},
    {"Music", "Музыка", "音乐"},
    {"Creeps", "Крипы", "小兵"},
    {"Towers", "Башни", "防御塔"},
    {"Roshan", "Рошан", "肉山"},
    {"Other", "Другое", "其他"},
    {"All mods", "Все моды", "所有模组"},
    {"Installed", "Установлено", "已安装"},
    {"Favourites", "Избранное", "收藏"},
    {"LIBRARY", "БИБЛИОТЕКА", "库"},
    {"CATEGORIES", "КАТЕГОРИИ", "分类"},
    {"GAME FOLDER", "ПАПКА ИГРЫ", "游戏目录"},
    {"not found", "не найдена", "未找到"},
    {"Open game folder", "Открыть папку игры", "打开游戏目录"},
    {"Open mods folder", "Открыть папку модов", "打开模组目录"},
    {"next slot", "следующий слот", "下一个槽位"},
    {"Search mods (Ctrl+F)", "Поиск модов (Ctrl+F)", "搜索模组 (Ctrl+F)"},
    {"Name A-Z", "По имени A-Z", "名称 A-Z"},
    {"Newest first", "Сначала новые", "最新优先"},
    {"Largest first", "Сначала большие", "最大优先"},
    {"Grid", "Сетка", "网格"},
    {"List", "Список", "列表"},
    {"Add files", "Добавить файлы", "添加文件"},
    {"Paste preview", "Вставить превью", "粘贴预览"},
    {"shown", "показано", "显示"},
    {"Install", "Установить", "安装"},
    {"Remove", "Удалить", "移除"},
    {"Not installed", "Не установлен", "未安装"},
    {"Installed as", "Установлен как", "安装为"},
    {"Open preview", "Открыть превью", "打开预览"},
    {"Close", "Закрыть", "关闭"},
    {"PLAY", "ИГРАТЬ", "开始游戏"},
    {"Launches through Steam:", "Запуск через Steam:", "通过 Steam 启动："},
    {"of", "из", "/"},
    {"installed", "установлено", "已安装"},
    {"Dota 2 is running", "Dota 2 запущена", "Dota 2 正在运行"},
    {"Dota 2 is closed", "Dota 2 закрыта", "Dota 2 未运行"},
    {"Dota 2 not found", "Dota 2 не найдена", "未找到 Dota 2"},
    {"Ready", "Готова", "就绪"},
    {"In game", "В игре", "游戏进行中"},
    {"No game folder", "Нет папки игры", "无游戏目录"},
    {"Store", "Магазин", "商店"},
    {"Settings", "Настройки", "设置"},
    {"Store: browse and download mods", "Магазин: каталог и загрузка модов", "商店：浏览并下载模组"},
        {"mods", "модов", "个模组"},
    {"Library", "Библиотека", "库"},
    {"Nothing here yet", "Здесь пока пусто", "这里还是空的"},
    {"Install a mod and it lands here", "Установите мод, и он появится здесь", "安装一个模组，它就会出现在这里"},
    {"Press the heart on a card to keep it", "Нажмите на сердечко на карточке, чтобы сохранить", "点击卡片上的爱心即可收藏"},
    {"Drop .vpk files onto this window, or add them with the plus", "Перетащите .vpk файлы в окно или добавьте их кнопкой плюс", "把 .vpk 文件拖进窗口，或用加号按钮添加"},
    {"Launched through Steam", "Запуск через Steam", "通过 Steam 启动"},
    {"Not installed yet", "Ещё не установлен", "尚未安装"},
    {"Remove from the game", "Удалить из игры", "从游戏移除"},
    {"Install into the game", "Установить в игру", "安装到游戏"},
    {"In favourites", "В избранном", "已在收藏"},
    {"Search the catalog", "Поиск по каталогу", "搜索目录"},
    {"All", "Все", "全部"},
    {"Saved to launcher.ini", "Сохраняется в launcher.ini", "保存到 launcher.ini"},
    {"Animations: on", "Анимации: вкл", "动画：开"},
    {"Animations: off", "Анимации: выкл", "动画：关"},
    {"Grid view", "Сетка", "网格"},
    {"List view", "Список", "列表"},
    {"Steam launch options", "Параметры запуска Steam", "Steam 启动参数"},
    {"Example", "Пример", "示例"},
    {"Browse", "Обзор", "浏览"},
    {"Mods rescanned", "Моды пересканированы", "模组已重新扫描"},
    {"Open folder", "Открыть папку", "打开文件夹"},
    {"Settings reset", "Настройки сброшены", "设置已重置"},
{"Settings and language", "Настройки и язык", "设置与语言"},
    {"Bring the window to the front (Ctrl+Shift+S)", "Вернуть окно на передний план (Ctrl+Shift+S)", "将窗口置于前台 (Ctrl+Shift+S)"},
    {"Nothing matches these filters", "Ничего не найдено", "没有匹配的模组"},
    {"Clear the search, or pick another category.", "Очистите поиск или выберите другую категорию.", "清除搜索或选择其他分类。"},
    {"No mods yet", "Модов пока нет", "还没有模组"},
    {"Drop .vpk files into the mods folder, or open the Store.", "Положите .vpk в папку mods или откройте магазин.", "将 .vpk 放入 mods 文件夹，或打开商店。"},
    {"Add to favourites", "Добавить в избранное", "加入收藏"},
    {"Remove from favourites", "Убрать из избранного", "取消收藏"},
    {"by", "от", "作者"},
    {"File", "Файл", "文件"},
    {"Size", "Размер", "大小"},
    {"Added", "Добавлен", "添加时间"},
    {"Slot", "Слот", "槽位"},
    {"Category", "Категория", "分类"},
    {"Browse the catalog", "Каталог модов", "模组目录"},
    {"Search the catalog...", "Поиск по каталогу...", "搜索目录..."},
    {"Download", "Скачать", "下载"},
    {"Downloading", "Скачивание", "下载中"},
    {"Failed", "Ошибка", "失败"},
    {"Retry", "Повторить", "重试"},
    {"Back", "Назад", "返回"},
    {"Language", "Язык", "语言"},
    {"Appearance", "Внешний вид", "外观"},
    {"Accent colour", "Цвет акцента", "强调色"},
    {"Animations", "Анимации", "动画"},
    {"On", "Вкл", "开"},
    {"Off", "Выкл", "关"},
    {"Default view", "Вид по умолчанию", "默认视图"},
    {"Launch options", "Параметры запуска", "启动参数"},
    {"Folders", "Папки", "文件夹"},
    {"Maintenance", "Обслуживание", "维护"},
    {"Rescan mods", "Пересканировать", "重新扫描"},
    {"Remove all installed mods", "Удалить все установленные", "移除所有已安装"},
    {"About", "О программе", "关于"},
    {"Done", "Готово", "完成"},
    {"Settings saved", "Настройки сохранены", "设置已保存"},
    {"Reset settings", "Сбросить настройки", "重置设置"},
    {"Cosmetic client-side mods only. Nothing touches the game process.", "Только косметические клиентские моды. Игра и процесс не затрагиваются.", "仅限客户端外观模组，不修改游戏进程。"},
    {"No preview", "Нет превью", "无预览"},
    {"in the catalog", "в каталоге", "个模组"},
    {"Dota 2 is starting through Steam", "Dota 2 запускается через Steam", "Dota 2 正在通过 Steam 启动"},
    {"Steam did not accept the launch request", "Steam не принял запрос на запуск", "Steam 未接受启动请求"},
    {"Dota 2 folder not found - start Steam once, then rescan.", "Папка Dota 2 не найдена — запустите Steam и повторите скан.", "未找到 Dota 2 目录 — 请启动 Steam 后重新扫描。"},
    {"No free pak slot left in the game folder.", "В папке игры не осталось свободных слотов pak.", "游戏目录中没有可用的 pak 槽位。"},
    {"install failed", "ошибка установки", "安装失败"},
    {"removed from the game folder", "удалён из папки игры", "已从游戏目录移除"},
    {"Nothing was installed.", "Ничего не установлено.", "没有安装任何内容。"},
    {"Every installed mod was removed.", "Все установленные моды удалены.", "所有已安装模组已移除。"},
    {"The mods folder was rescanned", "Папка mods пересканирована", "模组目录已重新扫描"},
    {"is not installed", "не установлен", "未安装"},
    {"added to favourites", "добавлен в избранное", "已加入收藏"},
    {"removed from favourites", "убран из избранного", "已取消收藏"},
    {"The clipboard has no picture. Win+Shift+S, then paste.", "В буфере нет картинки. Нажмите Win+Shift+S и вставьте.", "剪贴板中没有图片。按 Win+Shift+S 截图后粘贴。"},
    {"Preview.png saved into mods - rename it to the .vpk name if needed.", "preview.png сохранён в mods — при необходимости переименуйте под .vpk.", "preview.png 已保存到 mods，需要时请改成 .vpk 同名。"},
    {"Could not start the download", "Не удалось начать загрузку", "无法开始下载"},
    {"Download failed", "Ошибка загрузки", "下载失败"},
    {"was added to the library", "добавлен в библиотеку", "已加入库"},
    {"is already in the library", "уже есть в библиотеке", "已在库中"},
    {"The catalog is empty.", "Каталог пуст.", "目录为空。"},
    {"Downloading...", "Загрузка...", "下载中..."},
    {"Waiting for the archive...", "Ожидание архива...", "正在等待压缩包..."},
    {"Mods are loose .vpk files that Dota loads on start.", "Моды — это .vpk файлы, которые Dota подхватывает при запуске.", "模组是 Dota 启动时加载的 .vpk 文件。"},
    {"Version", "Версия", "版本"},
    {"UPDATE AVAILABLE", "ДОСТУПНО ОБНОВЛЕНИЕ", "有可用更新"},
    {"Version %s is ready", "Версия %s готова", "版本 %s 已就绪"},
    {"The new build will replace this one automatically after restart.", "Новая сборка заменит эту автоматически после перезапуска.", "新版本将在重启后自动替换当前版本。"},
    {"Update now", "Обновить сейчас", "立即更新"},
    {"Later", "Позже", "稍后"},
    {"Update available: v%s", "Доступно обновление: v%s", "有可用更新：v%s"},
    {"Update failed: %s", "Ошибка обновления: %s", "更新失败：%s"},
    {"Could not replace the launcher - try running from a folder you can write to.", "Не удалось заменить лаунчер — запустите его из папки с правами записи.", "无法替换启动器 — 请从可写入的目录运行。"},
    {"Open", "Открыть", "打开"},
    {"Search", "Поиск", "搜索"},
    {"MODS FOLDER", "ПАПКА МОДОВ", "模组目录"},
    {"Mods are installed to", "Моды устанавливаются в", "模组安装到"},
    {"Voice language set to", "Язык озвучки переключён на", "语音语言已切换为"},
    {"so the game mounts the mods folder.", "чтобы игра подключила папку модов.", "以便游戏挂载模组目录。"},
    {"Remove -language from Steam launch options - it replaces the audio language.", "Уберите -language из параметров запуска Steam — он заменяет язык озвучки.", "请从 Steam 启动选项移除 -language — 它会覆盖语音语言。"},
    {"Could not update boot.vcfg - check write access to the game folder.", "Не удалось изменить boot.vcfg — проверьте права на запись в папку игры.", "无法写入 boot.vcfg — 请检查游戏目录的写入权限。"},
    {"Installed mods moved into the game's language folder.", "Установленные моды перенесены в языковую папку игры.", "已安装的模组已移动到游戏的语言目录。"},
};

Lang gLanguage = Lang::En;
} // namespace

Lang Language()
{
    return gLanguage;
}

void SetLanguage(Lang language)
{
    gLanguage = language;
}

Lang LanguageFromCode(const std::string& code)
{
    if (code == "ru")
        return Lang::Ru;
    if (code == "zh")
        return Lang::Zh;
    return Lang::En;
}

const char* LanguageCode(Lang language)
{
    switch (language)
    {
    case Lang::Ru:
        return "ru";
    case Lang::Zh:
        return "zh";
    default:
        return "en";
    }
}

const char* LanguageName(Lang language)
{
    switch (language)
    {
    case Lang::Ru:
        return "Русский";
    case Lang::Zh:
        return "中文";
    default:
        return "English";
    }
}

const char* Tr(const char* english)
{
    if (english == nullptr || *english == '\0')
        return "";
    if (gLanguage == Lang::En)
        return english;
    for (const Row& row : kRows)
    {
        if (std::strcmp(row.en, english) == 0)
            return gLanguage == Lang::Ru ? row.ru : row.zh;
    }
    return english;
}
