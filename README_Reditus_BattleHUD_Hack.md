# Hack negotiation update for UE4.27

This revision recognizes the `Bp_Hack` skill started by the supplied `HackPressed` Blueprint path. The HUD, camera and dialogue controls follow the live skill. The skill sets its local `J RPGPlayer Controller` when `Event Use Skill` runs and clears the attacker's `IsHacking` when negotiation finishes.

The recruitment battle result now enters encounter cleanup once the original recruitment/save flow has returned the player to exploration. Cached battle actors are removed even when the encounter arrays have already been cleared. The speaking robot portrait sits inside the lower-left area of the bottom dialogue panel.

1. Stop Play and keep Unreal Editor open. Extract every file in this ZIP beside `Chapter1Reditus.uproject`, replacing the previous Hack installer and patch files.
2. Open PowerShell in the game folder and run the source installer.

   ```powershell
   powershell.exe -NoProfile -ExecutionPolicy Bypass -File ".\Install_Reditus_BattleHUD_Hack.ps1" -ApplyOnly
   ```

3. Press **Ctrl+Alt+F11** in Unreal and wait for Live Coding to report success. Start a fresh Play session.
4. In Unreal's Output Log, check for `Hack negotiation v3 loaded.` when battle starts.
5. Use Airloft's **Hack** on an eligible robot. The Output Log should show `Hack negotiation v3 active` followed by `Hack negotiation v3 dialogue`. These lines identify the executing skill, selected robot, static camera and portrait.

## Expected behavior

- The party cards, commands, battle speed display and stamina markers hide during Hack.
- The existing static battle camera keeps its battle angle and zooms on Airloft and the selected robot. Other enemies hide during negotiation.
- The recruit's **Big Image** from `DT_PartyMembers` appears at the lower-left of the speaker dialogue box. A supplied **Battle Image** provides the fallback.
- **W/S**, **arrow keys**, and **D-pad/left stick** move the choice highlight. **E**, **Enter**, **Space**, and **A/Cross** confirm.
- Combat resumes with the normal camera and the previous HUD and enemy visibility. The Hack minigame retains its input and view.
- Successful recruitment returns to exploration and removes the spawned battle actors. The Output Log records `Hack negotiation v3 recruitment cleanup` at that point.

The installer supports the earlier Hack packages and negotiation updates. It checks the source before applying the selected patch.

Source compatibility, the supplied Blueprint activation path, choice input routing, and encounter cleanup have local regression checks. Recruitment cleanup is covered alongside victory, flee, defeat, ongoing combat, and callbacks that start another encounter. The Windows UE4.27 build and Play In Editor behavior need verification in the project.
