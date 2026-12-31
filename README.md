# Net System Fixes

Набор системных исправлений и улучшений для сетевой игры в Civilization V. Работает через [Net Mod Loader](https://github.com/Civ5NetMods/Net-Mod-Loader).

A collection of system-level fixes and improvements for Civilization V multiplayer. Powered by [Net Mod Loader](https://github.com/Civ5NetMods/Net-Mod-Loader).

[Русский](#русский) · [English](#english) · [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3859486972) · [Лицензия / License](LICENSE)

## Русский

**Мод работает локально. Остальным игрокам устанавливать его не нужно.**

### Что исправляет мод

- Исправляет зависание игры на вашей стороне при рассинхронизации сетевой партии. (Только если вы - Хост)
- Если вы хост и один из игроков завис во время ресинка, мод автоматически пытается вернуть его в игру. Для этого в партии должно быть хотя бы три игрока. Восстановление удаётся не всегда.
- Если вы хост, мод пытается продолжить партию, когда игра зависает по истечении времени хода или при выходе игрока во время ресинка.
- Исправлена проблема когда список игроков багается и не видно, кто походил,а кто нет
- Исправлена проблема когда пытаешься задонатить в город-государство, но интерфейс не дает это сделать и все время сбрасывается
- **Сворачивание игры (только DX9).** Когда <strong>ВЫ</strong> сворачиваете полноэкранную игру, остальные игроки могут продолжать ходить. Если вы хост, к вашему лобби можно подключаться, писать в чат, выбирать нацию и отмечать готовность, пока игра свёрнута. В DX10/11 эта проблема не возникает, поэтому отдельное исправление не требуется.

Чтобы оба исправления интерфейса работали, обновите и Net Mod Loader.

### Установка

Требуются Windows, Steam-версия Civilization V с Brave New World.

Если у вас ещё нет Net Mod Loader, установите его по [инструкции](https://github.com/Civ5NetMods/Net-Mod-Loader/blob/main/docs/GUIDE.ru.md).

Если Net Mod Loader уже установлен, запустите Civilization V. В главном меню игры выберите «Сетевые модификации». Обновите список, нажмите «Установить» рядом с Net System Fixes и выберите «Активировать моды».

### Установка вручную

Если мода нет в списке, установите его из архива. Для этого тоже нужен Net Mod Loader.

1. Закройте игру и скачайте **NetSystemFixes.zip** из [последнего релиза](https://github.com/Civ5NetMods/Net-System-Fixes/releases/latest).
2. Распакуйте архив в `Документы\My Games\Sid Meier's Civilization 5\MODS`. Внутри должна появиться папка `Net System Fixes (v 1)`.
3. Снова запустите Civilization V и убедитесь, что мод включён в разделе **«Сетевые модификации»**.

## English

**The mod runs locally. Other players don’t need to install it.**

### What the mod fixes

- Fixes a freeze on the host’s PC when a multiplayer game goes out of sync.
- If you’re hosting and a player gets stuck during a resync, the mod automatically tries to get them back into the game. This requires at least three players and may not always work.
- If you’re hosting, the mod tries to resume play if the game stalls when the turn timer runs out or a player leaves during a resync.
- Fixed a bug where the player list glitched and you couldn’t tell who had finished their turn and who hadn’t.
- Fixed a bug where you couldn’t give gold to a city-state because the menu kept resetting.
- **Minimizing the game (DX9 only).** When <strong>YOU</strong> minimize the fullscreen game, other players can still take their turns. If you host a lobby, players can join, chat, choose a civilization and mark themselves ready while your game is minimized. DX10/11 does not have this issue, so no fix is needed there.

Update Net Mod Loader as well to get both interface fixes.

### Installation

You'll need Windows and the Steam version of Civilization V with the Brave New World expansion.

If you don’t have Net Mod Loader yet, follow the [installation guide](https://github.com/Civ5NetMods/Net-Mod-Loader/blob/main/docs/GUIDE.en.md).

If you already have Net Mod Loader installed, start Civilization V. Select **Multiplayer Mods** from the main menu. Refresh the list, click **Install** next to Net System Fixes, then click **Activate mods**.

### Manual installation

If the mod isn’t listed, install it from the ZIP file. You’ll still need Net Mod Loader.

1. Close the game and download **NetSystemFixes.zip** from the [latest release](https://github.com/Civ5NetMods/Net-System-Fixes/releases/latest).
2. Extract the archive into `Documents\My Games\Sid Meier's Civilization 5\MODS`. You should see a folder named `Net System Fixes (v 1)` inside.
3. Restart Civilization V and make sure the mod is enabled under **Multiplayer Mods**.
