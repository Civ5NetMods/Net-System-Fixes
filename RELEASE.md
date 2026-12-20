# Net System Fixes v0.2.0

## Русский

Первый выпуск для [Net Mod Loader](https://github.com/Civ5NetMods/Net-Mod-Loader/releases/latest) 0.9.8 и новее. Требуется Steam-версия Civilization V с Brave New World 1.0.3.279 на Windows.

- **DX9 и DX10/11.** Соседние обновления индикатора таймера хода объединяются. Это снижает риск зависания хоста при ресинхронизации. Само расхождение состояния игры может повториться.
- **Только DX9.** Активная сетевая партия может продолжаться при сворачивании полноэкранного окна.

Работа в фоне проверена в сетевой игре. Исправление очереди таймера прошло стендовые тесты. Проверка во время реальной ресинхронизации ещё предстоит.

Для ручной установки скачайте **NetSystemFixes.zip** и распакуйте в папку MODS. Сохраните имя папки **Net System Fixes (v 1)**. Запустите Civilization V и откройте «Сетевые модификации» в главном меню игры.

## English

First release for [Net Mod Loader](https://github.com/Civ5NetMods/Net-Mod-Loader/releases/latest) 0.9.8 or later. Requires Civilization V with Brave New World 1.0.3.279 on Steam for Windows.

- **DX9 and DX10/11.** Consecutive turn timer display updates are combined to reduce the risk of a host freeze during resync. Desyncs can still occur.
- **DX9 only.** An active multiplayer match can continue while the fullscreen window is minimized.

Background play was tested in multiplayer. The timer queue fix passed automated tests and still needs verification during a live resync.

For manual installation, extract **NetSystemFixes.zip** into MODS. Keep the **Net System Fixes (v 1)** folder name. Start Civilization V and open Multiplayer Mods from the main menu.
