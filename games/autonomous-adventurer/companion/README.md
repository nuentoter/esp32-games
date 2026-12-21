# Pocket Adventurer Android companion

Android 8.0+ (API 26), Bluetooth Classic SPP on the original ESP32.
No Internet, location permission, ads, accounts, or extra hardware needed.
The phone uses a paired encrypted RFCOMM connection and requests Android's
Nearby devices permission only on Android 12+.

## Install
Use the repository's **Autonomous Adventurer** Actions workflow. Run it from
main if no build was automatically triggered. Open a successful run and download
the **pocket-adventurer-android** artifact, unzip it, and install app-debug.apk
on your phone. Android may ask you to allow installation from that source.
This is a debug-signed development APK, not a Play Store release.

To build with Android Studio open this companion directory as a Gradle project,
or run `gradle assembleDebug` with JDK 17, Gradle 8.9, and Android SDK 35.
The APK appears in app/build/outputs/apk/debug/app-debug.apk.

## Connect
1. Flash v0.3 firmware using PlatformIO (do not erase flash).
2. On Android, open Bluetooth settings and pair **Pocket Adventurer**.
   Match the numeric code with the ESP32 screen; hold its button to accept
   or tap to reject. The request times out after 30 seconds.
3. Open the companion, tap Connect, grant Nearby devices permission if asked,
   then select the paired Pocket Adventurer. No scanning or location needed.
4. The Adventure tab shows live character, current location, equipment,
   personality, stats, map, and commands. Journal shows the 12 persisted events.
5. The Ruin tab opens the currently pending expedition. Navigate the maze,
   collect its three runes, reach the gate and claim rewards.

Once a ruin has been synchronized to the phone, it can be played without a
Bluetooth connection. The route is stored locally; reconnect to claim rewards.
The ESP32 is authoritative and validates the entire route. The world continues
while the expedition is pending. No second ruin is offered until the current
one is claimed. A repeated claim cannot grant duplicate rewards.

The app retains its latest snapshot and puzzle for offline viewing; this is
not a cloud sync, and it does not simulate the ESP32 while disconnected.
The app currently supports Android only; iOS does not support this ordinary
Classic SPP flow. Use in a trusted local environment.

## v0.6 companion update

Update ESP32 and Android together. The new World tab lists seasonal
conditions, recent settlements, recurring NPC relationships, companions,
supplies and the current town quest. The expedition tab selects the
correct game based on the pending type: Rune Vault, Rune Cipher,
Clockwork Lock, Guardian Duel, Moonpool Fishing, or Relic Forge.
Every game is offline-capable after sync; undo/restart is local.
The original v0.3 maze remains compatible when migrated.

CI debug signing keys can differ across builds. If Android refuses to
update due to a signing conflict, first finish and claim any locally
cached expedition if desired, then uninstall the old app and install
the new APK. This loses phone-only cached progress, but does not erase
the ESP32's character or pending expedition. Reconnect to synchronize.

## v0.7 companion

The new Life tab displays age, generation, title, changing traits (Hero tab),
ambitions, home coordinates, pet/bond, recent life events and retired
predecessors. Green map outline denotes the estate. A retirement
suggestion becomes available at age 50. Once retired, a successor begins
after five simulated days, or can be requested early. A pending expedition
must first be claimed; retirement never deletes it.

The former Quest/Expedition page continues to support all six games.
The World page displays quest chain stage and completed chains.
Update firmware and app together. CI debug keystore changes can cause
Android signature conflict; if necessary, claim any phone-only progress
before uninstalling the previous app, then reconnect after installing.
