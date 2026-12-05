HITMAN 3 MOD MENU (ZHMModSDK plugin)
Source code only. Not yet compiled or tested in game.

BUILD (free, in your browser, using GitHub)
1. Sign in to GitHub and fork https://github.com/OrfeasZ/ZHMModSDK
2. In your fork, open the Actions tab and enable workflows.
3. Unzip this download. In your fork, open the Mods folder, choose
   Add file > Upload files, drag in the whole ModMenu folder, and commit.
4. Edit the root CMakeLists.txt. In the list starting "set(MODS", add a line:
       ModMenu
   Commit.
5. Wait for the "Build" run in Actions to finish (it can take a long time).
6. Download the artifact "ZHMModSDK-Release" from that run.
If the build fails, copy the first error lines and send them to me.

INSTALL
1. Extract the artifact into  <HITMAN 3 folder>\Retail
   ModMenu.dll should be in  Retail\mods
2. Start the game and tick ModMenu. Leave Player, Noclip and World unticked,
   because they hook the same things.
3. In a mission, press ~ (^ on QWERTZ), then click MOD MENU.

FEATURES
God mode, invisible, noclip (Ctrl+N, WASD, Shift = faster), infinite ammo,
no reload, no recoil, super accuracy, rapid fire, one hit kill, game speed,
save/load position, bring all items or NPCs to you.

Use it for single-player fun, not for leaderboards, contracts or events.
Based on code from ZHMModSDK's Player, Noclip and World mods (see LICENSE).
