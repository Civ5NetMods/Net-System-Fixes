# Net System Fixes

Набор системных исправлений и улучшений для сетевой игры в Civilization V. Работает через [Net Mod Loader](https://github.com/Civ5NetMods/Net-Mod-Loader).

A collection of system-level fixes and improvements for Civilization V multiplayer. Powered by [Net Mod Loader](https://github.com/Civ5NetMods/Net-Mod-Loader).

[Русский](#русский) · [English](#english) · [Build and test](docs/BUILD.md) · [License](LICENSE)

## Русский

### Что входит в версию 0.2.0

| Возможность | DX9 | DX10/11 |
| --- | :---: | :---: |
| Защита хоста от зависания из-за очереди таймера при ресинхронизации | Да | Да |
| Работа сетевой партии при сворачивании полноэкранной игры | Да | — |

**Ресинхронизация.** Установить мод достаточно хосту. Когда в очереди подряд идут обновления индикатора таймера хода, мод оставляет последнее значение, включая сброс до нуля. Это снижает риск переполнения очереди. Таймер остаётся включённым, правила окончания хода сохраняются. Сами рассинхронизации могут повторяться.

**Сворачивание.** Если вы играете в полноэкранном режиме DX9, мод позволяет активной сетевой партии продолжаться при сворачивании окна. Установите мод на компьютер, на котором сворачиваете игру. В меню, во время загрузки и при смене игрового состояния фоновое обновление пропускается.

**Статус проверки.** Фоновый режим проверен вручную в сетевой игре. Обработка очереди таймера прошла стендовые тесты. Проверка мода во время реальной ресинхронизации ещё предстоит.

### Установка

Нужны Windows, Steam-версия Civilization V с Brave New World 1.0.3.279 и [Net Mod Loader](https://github.com/Civ5NetMods/Net-Mod-Loader/releases/latest) версии 0.9.8 или новее. Используйте оригинальную библиотеку GameCore. Мод не заменяет файлы игры. Совместимость с Tablet и сторонними заменами GameCore не проверена.

1. Установите Net Mod Loader по [инструкции загрузчика](https://github.com/Civ5NetMods/Net-Mod-Loader/blob/main/docs/GUIDE.ru.md).
2. Запустите Civilization V. В главном меню игры откройте **«Сетевые модификации»** и обновите список.
3. Если Net System Fixes есть в каталоге, нажмите **«Установить»**, затем **«Активировать моды»**. Убедитесь, что мод включён.

**Установка вручную.** Закройте игру. Скачайте `NetSystemFixes.zip` из [Releases](https://github.com/Civ5NetMods/Net-System-Fixes/releases) и распакуйте в папку `Документы\My Games\Sid Meier's Civilization 5\MODS`. Файл `C5ML.module` должен находиться непосредственно в папке `Net System Fixes (v 1)`. Снова запустите игру и проверьте мод в «Сетевых модификациях». Достаточно одной установленной копии.

Отключить или удалить мод можно в том же разделе. Если фоновый режим не работает, проверьте, что запустили DX9. Счётчик `background steps` записывается в `Logs\NetSystemFixes.log` в папке настроек игры.

## English

### Version 0.2.0

| Feature | DX9 | DX10/11 |
| --- | :---: | :---: |
| Host freeze protection for the turn timer queue during resync | Yes | Yes |
| Background updates while minimized in fullscreen | Yes | — |

**Resync.** Only the host needs the mod for this fix. It keeps the latest of consecutive turn timer display updates, including resets to zero, to reduce the risk of a queue overflow. The timer and turn rules stay in effect. Desyncs can still occur.

**Minimizing the game.** Install the mod on the PC where you minimize Civilization V. In DX9 fullscreen mode, an active multiplayer match can keep running while the window is minimized. Background updates pause in menus, during loading and during game state transitions.

**Testing status.** Background play was tested manually in multiplayer. Timer queue handling passed automated tests. The mod still needs verification during a live multiplayer resync.

### Installation

Requires Windows, Civilization V with Brave New World 1.0.3.279 on Steam, and [Net Mod Loader](https://github.com/Civ5NetMods/Net-Mod-Loader/releases/latest) 0.9.8 or later. Use the original GameCore DLL. The mod leaves game files intact. Tablet mode and third-party GameCore replacements have not been tested.

1. Follow the [Net Mod Loader installation guide](https://github.com/Civ5NetMods/Net-Mod-Loader/blob/main/docs/GUIDE.en.md).
2. Start Civilization V. In the main menu, open **Multiplayer Mods** and refresh the list.
3. If Net System Fixes appears in the catalog, click **Install**, then **Activate mods**. Make sure the mod is enabled.

**Manual installation.** Close the game. Download `NetSystemFixes.zip` from [Releases](https://github.com/Civ5NetMods/Net-System-Fixes/releases) and extract it into `Documents\My Games\Sid Meier's Civilization 5\MODS`. The `Net System Fixes (v 1)` folder should contain `C5ML.module` directly. Restart Civilization V and check **Multiplayer Mods**. Keep just one installed copy.

You can disable or remove the mod from the same menu. For background play, check that you started DX9. The `background steps` counter is recorded in `Logs\NetSystemFixes.log` in the game's settings folder.
