# Reditus pause menu for UE 4.27

## Fix Party swaps in Unreal

If the pause menu is already installed, you can fix the missing Reserve member with one Blueprint node. This repair compiles in the Blueprint editor.

1. Open **BP_JRPGPlayerController → Event Graph** and find the **SwapActivePartyID** custom event.
2. Find **Set Array Elem** on the successful swap path and the **Branch** that follows it. Its condition comes from **Don't Set Explore**.
3. Drag in a getter for **Unlocked Party Character IDs**, an array of Names. Drag from its output and add **Add Unique**. Connect the event's **OutPlayerUnitID** to **New Item**.
4. Move the **False** execution wire to **Add Unique**, then connect **Add Unique** to the existing **Set Explore Character** call. Compile and save the Blueprint.
5. Swap an Active and Reserve member. The outgoing member should appear in Reserve with its equipment, level, and stats. Swap it back to verify that both members stay in the roster.

## Update the installed ATB reserve picker

Use this path if you already built the battle Change update and ran `Reditus.InstallPauseMenu` successfully.

1. Stop Play and keep Unreal Editor open. Extract the ZIP beside `Chapter1Reditus.uproject`, replacing the earlier installer and patch files.
2. Run this command in PowerShell from the game folder.

   ```powershell
   powershell.exe -NoProfile -ExecutionPolicy Bypass -File ".\Install_Reditus_Pause_Menu.ps1" -ApplyOnly
   ```

3. When PowerShell reports **Battle HUD reserve list ready**, press **Ctrl+Alt+F11** in Unreal to compile with Live Coding. Start a battle and open **Change** from a ready ally's alternate commands.

## Install the battle Change update for the first time

1. Extract the ZIP beside `Chapter1Reditus.uproject` and run the same PowerShell command from the game folder. The installer selects the source upgrade for your current checkout.
2. When PowerShell reports **Source updates ready**, close Unreal and open `Chapter1Reditus.sln` in Visual Studio 2022. Select **Development Editor | Win64**. Right-click **Chapter1Reditus** in Solution Explorer and choose **Build**.
3. Reopen Unreal after the build succeeds. With Play stopped, run `Reditus.InstallPauseMenu` in the Output Log. Choose **Save All** after it reports success.

## Use Live Coding for day-to-day edits

The first battle Change install adds three reflected functions in `ReditusPartyRosterView.h`. The full Visual Studio editor build registers those functions for the Blueprint installer. The reserve picker update edits the native HUD source and uses the installed swap graph.

For edits inside existing C++ function bodies, keep Unreal open and use Live Coding after saving in Visual Studio. Compile and save Blueprint-only edits in Unreal.

## Change allies during battle

Open a ready ally's alternate commands and choose **Change**. The ATB HUD shows the Reserve list in its command panel. Confirm a reserve to put them in the acting ally's slot with a fresh ATB gauge. The swap spends the outgoing ally's turn, saves their battle stats, and puts them in Reserve. Back returns to the same ally's commands.

The picker uses the Party menu's Reserve roster and shows an empty-state message when the roster is empty. Knocked-out reserves remain visible with a **KO** marker. The picker closes if the acting ally loses readiness. If the replacement fails to spawn, the HUD reports the failed switch and the acting ally keeps their turn.

## Pause menu and Party

Party uses a single translucent charcoal panel with a thin brass edge over the existing map. **Active** and **Reserve** share the panel, with one divider and a reserve counter. The gold borders on character cards use the original brush dimensions. Portraits and stats retain their positions, and selection brightens the edge.

Reserve follows unlocked members outside the active party and displays four columns aligned with Active. Vacant slots fill the row up to the current capacity. The scrollbar appears when more rows are available. Press Confirm on a reserve unit to move it into an open active slot. To swap, confirm an active unit and a reserve unit in either order. The outgoing unit keeps its data and moves to Reserve.

Equipment uses the same panel frames, toned-down row dividers and smaller headings. Keyboard, Xbox and PlayStation prompts use matching compact artwork that follows the screen's current input glyph.

## Reserve capacity and robot recruits

- **Starting Reserve Capacity** is an integer in **BP_JRPGPlayerController → Class Defaults**, under **Party Roster**. It starts at `4`. Existing saves without a capacity override use this value.
- Call **Set Reserve Capacity** on your `BP_JRPGPlayerController` from a Blueprint with the new total. For example, pass `6` to grant a six-slot reserve. To grant two extra slots, add `2` to **Get Reserve Capacity** and pass the result to **Set Reserve Capacity**. Save and load use `BP_JRPGSaveGame` through the existing game-instance flow. Reducing the limit leaves existing members available and applies the new limit to recruitment.
- Highlight an eligible recruited robot to see the **Destroy Robot** prompt. Click it or press **Z** on keyboard, **X** on Xbox, or **Square** on PlayStation. The confirmation starts on **No**. Confirming returns its equipment and removes it from the roster. A valid, unclaimed `CoreDropID` is granted through the usable-item inventory. The **Item Obtained** notification follows a successful inventory increase, and `HasGivenCore` records the claim. The claim is retained if the same robot is recruited again.
- When Active and Reserve are full, a story character waits for a slot. Open **Party** to choose a reserve robot to remove. The queued character joins after that removal or when an upgrade grants room. A full reserve of protected characters expands by one slot for the mandatory join.

## Weapon auto-equip

Press **Q** on keyboard for Auto Equip. Auto Equip ranks compatible weapons in inventory by attack, then equips a stronger option through the existing Wear Equipment call. An empty weapon slot can take the best eligible weapon even when its attack is zero.

## Debug Overdrive

Enable **Is Debug** in `BP_JRPGPlayerController` Class Defaults. The battle startup graph fills every living player unit's gauge once the battle action widget exists. Units with a zero maximum get a one-point gauge for that debug battle. Disable **Is Debug** for ordinary battles. Disconnect the earlier manual debug call if you wired it into `BP_UnitBase` Begin Play.

The installer adds **Apply Debug Party Overdrive** between the last **Update Battle Speed** call in `BP_BattleController.StartBattle` and the existing **Set Ready Units** continuation. It uses the active encounter's player units and the regular **Set OverDrive Points** event.

## Check in Play

- Open Party on an older save. Check the original portraits and bars, one outer frame and four empty Reserve slots when the reserve is empty. At four active members, swap an active unit and a reserve. Set capacity to six and save, leave the level, then load the slot to check capacity persistence.
- Enter battle with a reserve member. Open **Change**, cancel, and confirm that the same ready ally can act. Then swap while an enemy is attacking. Check that the selected ally goes to Reserve, the new combatant takes its slot and starts an ATB cycle, and the enemy action finishes normally.
- Highlight a recruit with an unclaimed core and check its Destroy Robot prompt. Open it with the shown shortcut, cancel once, and check that you can still move around Party. Open it again and confirm. Check that the robot leaves, its core quantity goes up by one, and the Item Obtained toast appears. Repeat with a recruit that gave a core at level-up and check that the quantity stays the same.
- Fill Active and Reserve with at least one recruited robot in Reserve. Trigger a story join, confirm a reserve robot's removal, and check that the waiting character fills the slot.
- Put a compatible stronger weapon, a weaker weapon and non-weapon gear in your inventory. Click Auto Equip and check the weapon slot and inventory counts. Repeat with an empty weapon slot.
- Start a battle with **Is Debug** checked. Airloft and Caesar should both reach Overdrive as the battle opens. Start another battle with the flag cleared to check normal gauge behavior.
- Open the pause menu and its submenus. The original map and the world behind it should be visible through the backdrop. The screen should keep its existing controls and navigation.

The patch and graph links were checked against the available exports. The Windows Unreal build, widget layout and Play behavior require verification in the live project.
