# MapleEzorsia

This DLL modifies the memory of v83 MapleStory clients to change the experience of the game.

[Screenshots](/readme-screenshots/README.md)

### Libraries
- [Detours](https://github.com/microsoft/Detours) - Intercepts windows api and in-game function calls
- [discord-rpc](https://github.com/discord/discord-rpc) - For discord rich presence interaction

### Features
- Modify game window and canvas resolution
- Center the game window on start-up
- Position of some in-game components are modified to scale with any resolution
- Enable the minimize button
- Skip the start-up animations
- Hide login screen book border automatically on higher resolutions
- Increase chat log history from 64 to 127
- Fix fear effect (LimitedView fieldType) for any resolution
- Compare hovered equips with the equipped item in the inventory and trade windows, like the NPC shop does
- Open web pages in the system default browser instead of Internet Explorer
- Pressing Enter no longer closes the NPC shop (for those who like to hold Enter and spam sell items)
- Typing over selected text no longer copies it to the clipboard (a failed login used to leak the password this way)
- Character select no longer crashes on systems where `GetAdaptersInfo` fails to resolve

### How To Use
In your v83 MapleStory directory,  
1. Rename file `nmconew.dll` to `nmconew2.dll`  
2. Insert [this DLL file](https://github.com/izarooni/MapleEzorsia/releases/latest) in that directory  
3. Run your client!  

### Large Address Aware
A 32-bit client can only use 2GB of memory, which higher resolutions and long sessions can run out of.
Setting the large address aware flag lets it use up to 4GB on 64-bit Windows.
Back up your client first, then run one of these in your MapleStory directory.

PowerShell (no extra tools needed):
```powershell
$f = (Resolve-Path "MapleStory.exe").Path; Copy-Item $f "$f.bak"; $b = [IO.File]::ReadAllBytes($f); $o = [BitConverter]::ToInt32($b, 0x3C) + 0x16; $b[$o] = $b[$o] -bor 0x20; [IO.File]::WriteAllBytes($f, $b)
```
This saves a backup as `MapleStory.exe.bak` and sets bit `0x20` (`IMAGE_FILE_LARGE_ADDRESS_AWARE`) in the PE header characteristics. Replace `MapleStory.exe` with your client's file name.

Visual Studio Developer Command Prompt:
```
editbin /LARGEADDRESSAWARE MapleStory.exe
```
Check the result with `dumpbin /headers MapleStory.exe`, which lists *Application can handle large (>2GB) addresses*.

### Config
The default `config.ini` file isn't included because it's optional.  
The default resolution is 1024x768 if no config is present.  

Make a file called `config.ini` in your game folder and the program will try to use it.  
All settings are optional and can be ommitted (in case you don't want players knowing/using it).  
```
[general]
width=1280
height=720
discord_presence=false
debug=false
```

- `discord_presence`=`true/false` Enables or disables discord presence (default `false`)
- `debug`=`true/false` Enables or disables the output console

## Developing

**This code can only be compiled on \[Release\] \[x86\] configuration**

### Discord Presence
1. Create a [Discord Application](https://discord.com/developers/applications)
2. `Discord.cpp`: Copy your `General Information > Application ID` value to this variable  
```cpp
LPCSTR Discord::m_sApplicationID = "";
```
3. `Discord.cpp`: Edit the following variables to your liking. Upload images to `Rich Presence > Art Assets`. Use the name of those images for your imageKey and imageText values.
```cpp
rp.largeImageKey = "";
rp.largeImageText = "";
rp.smallImageKey = "";
rp.smallImageText = "";
rp.details = "";
rp.state = "";
```