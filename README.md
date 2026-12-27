# Net System Fixes

Набор системных исправлений и улучшений для сетевой игры в Civilization V. Работает через [Net Mod Loader](https://github.com/Civ5NetMods/Net-Mod-Loader).

A collection of system-level fixes and improvements for Civilization V multiplayer. Powered by [Net Mod Loader](https://github.com/Civ5NetMods/Net-Mod-Loader).

[Русский](#русский) · [English](#english) · [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3859486972)

## Русский

**Мод работает локально. Остальным игрокам устанавливать его не нужно.**

### Что исправляет мод

- Исправляет зависание игры у хоста при рассинхронизации сетевой партии.
- **Экспериментальный повтор ресинка у хоста.** Включается параметром `ResyncRecovery=1` в разделе `[NetSystemFixes]` файла `Документы\My Games\Sid Meier's Civilization 5\NetSystemFixes.ini`. По умолчанию выключен. Если после готовности всех участников переход остановился на одном из двух известных этапов, через пять секунд мод может запросить повторную загрузку того же снимка. Не больше одного повтора за ход. Действия после создания снимка могут потеряться.
- **Сворачивание игры (только DX9).** Когда <ins><strong>ВЫ</strong></ins> сворачиваете полноэкранную игру, остальные игроки могут продолжать ходить. Если вы хост, к вашему лобби можно подключаться, писать в чат, выбирать нацию и отмечать готовность, пока игра свёрнута. В DX10/11 эта проблема не возникает, поэтому отдельное исправление не требуется.

### Установка

Требуются Windows, Steam-версия Civilization V с Brave New World, оригинальная библиотека GameCore и Net Mod Loader 0.9.8 или новее.

1. Если у вас ещё нет Net Mod Loader, установите его по [инструкции](https://github.com/Civ5NetMods/Net-Mod-Loader/blob/main/docs/GUIDE.ru.md).
2. Запустите Civilization V. В главном меню игры выберите **«Сетевые модификации»** и обновите список.
3. В строке **Net System Fixes** нажмите **«Установить»**, затем **«Активировать моды»**.

### Установка вручную

Если мода нет в списке, установите его из архива. Для этого тоже нужен Net Mod Loader.

1. Закройте игру и скачайте **NetSystemFixes.zip** из [последнего релиза](https://github.com/Civ5NetMods/Net-System-Fixes/releases/latest).
2. Распакуйте архив в `Документы\My Games\Sid Meier's Civilization 5\MODS`. Внутри должна появиться папка `Net System Fixes (v 1)`.
3. Снова запустите Civilization V и убедитесь, что мод включён в разделе **«Сетевые модификации»**.

## English

**The mod runs locally. Other players don’t need to install it.**

### What the mod fixes

- Fixes a freeze on the host’s PC when a multiplayer game goes out of sync.
- **Experimental host resync retry.** Set `ResyncRecovery=1` under `[NetSystemFixes]` in `Documents\My Games\Sid Meier's Civilization 5\NetSystemFixes.ini` to opt in. If the transition stalls at either of two known stages for five seconds after everyone is ready, the host may request one reload of the same snapshot per turn. Actions taken after the snapshot may be lost.
- **Minimizing the game (DX9 only).** When <ins><strong>YOU</strong></ins> minimize the fullscreen game, other players can still take their turns. If you host a lobby, players can join, chat, choose a civilization and mark themselves ready while your game is minimized. DX10/11 does not have this issue, so no fix is needed there.

### Installation

Requires Windows, Civilization V with Brave New World on Steam, the original GameCore DLL and Net Mod Loader 0.9.8 or later.

1. If you don’t have Net Mod Loader yet, follow the [installation guide](https://github.com/Civ5NetMods/Net-Mod-Loader/blob/main/docs/GUIDE.en.md).
2. Start Civilization V. Select **Multiplayer Mods** from the main menu and refresh the list.
3. Click **Install** next to **Net System Fixes**, then **Activate mods**.

### Manual installation

If the mod isn’t listed, install it from the ZIP file. You’ll still need Net Mod Loader.

1. Close the game and download **NetSystemFixes.zip** from the [latest release](https://github.com/Civ5NetMods/Net-System-Fixes/releases/latest).
2. Extract the archive into `Documents\My Games\Sid Meier's Civilization 5\MODS`. You should see a folder named `Net System Fixes (v 1)` inside.
3. Restart Civilization V and make sure the mod is enabled under **Multiplayer Mods**.
