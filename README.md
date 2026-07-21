# SingleInstance
Inter-process communication (IPC) using pid lock file and named pipes for providing communication between instances of program, that not support IPC by default. Linux (POSIX) and WinAPI versions included. 

## Basic information
Let's say you want to add custom entry for your program in context menu of your Operatings System's graphical environment, for call some program with selected files, i.e. documents/image files for viewer/editor, but you realise that instead of calling 1 process of program with multiply files (tabs), your program calls multiply processes, 1 for each argument. This is because, in common, OS leaves such IPC things processing to called program (in other words, "doesn't care"). This is not fun, and very resource-wasteful!

## Main goal
Providing alternative to "Send to" functionality in Windows File Explorer's context menu for external program call with multiply selected arguments (files) in case, when calling program doesn't support IPC by-default.

## How it works
First process creates pid file and lock it ("reader"), passes program's path and first argument to string's container, created read named pipe. Second and other processes of program ("writers") connected to locked pid file (after waiting for their query), connects to pipe, writes another arguments to it, exited. "Reader" accumulates all received data via pipe and call external program with all this arguments.

## Usage
**Arguments**: 1) external program path (shared between pipe's reader and writers processes), 2) single argument to external program (unique per each process) to write in IPC pipe (4ex., path to document/picture).  
  
<ins>**Please note**</ins>: 'external program path' argument have unique (different from other args) backslash ('\\') string parsing logic, supporting **explicit space escaping in paths**. This means that you may provide some (non uniques per processes) flags to external program path string; for this you must include them together with program path in one single string, such as:

### Linux (POSIX)
> "/some path/to/single instance IPC.exe" "/some\\ path/to/external\\ program   argument\\ 1\\ to\\ external\\ program   argument\\ 2\\ to\\ external\\ program"   "IPC argument for write to pipe"

### Windows
> "\\some path\\to\\single instance IPC.exe" "\\\\some\\ path\\\\to\\\\external\\ program.exe   argument\\ 1\\ to\\ external\\ program   argument\\ 2\\ to\\ external\\ program"   "IPC argument for write to pipe"

## Examples

### Linux (POSIX)
1) **\*Reader\*** > "/home/user/some dir/single_instance" "/home/user/some\\\\ dir/gimp-2.10 --new-instance" "/home/user/Pictures/Thumb-Icon-RGB-BRC-Site-300.svg"  
   **\*Writer\*** > "/home/user/some dir/single_instance" "/home/user/some\\\\ dir/gimp-2.10 --new-instance" "/home/user/Pictures/pngimg.com - plus_PNG103.png"  
2) **\*Reader\*** > "/home/user/some dir/single_instance" "/bin/libreoffice --nologo" "/home/user/Documents/mib doc01.odt"  
   **\*Writer\*** > "/home/user/some dir/single_instance" "/bin/libreoffice --nologo" "/home/user/Documents/law 2300 323fz.odt"

### Windows
1) **\*Reader\*** > "C:\\some fold\\single_instance.exe" "C:\\\\Program\\ Files\\\\GIMP\\ 2\\\\bin\\\\gimp-2.10.exe --new-instance" "C:\\Users\\Public\\Pictures\\Sample Pictures\\Desert.jpg"  
   **\*Writer\*** > "C:\\some fold\\single_instance.exe" "C:\\\\Program\\ Files\\\\GIMP\\ 2\\\\bin\\\\gimp-2.10.exe --new-instance" "C:\\Users\\Public\\Pictures\\Sample Pictures\\Koala.jpg"
2) **\*Reader\*** > "C:\\some fold\\single_instance.exe" "C:\\\\Program\\ Files\\\\Mozilla\\ Firefox\\\\firefox.exe -console" "C:\\Users\\Public\\Pictures\\Sample Pictures\\Jellyfish.jpg"  
   **\*Writer\*** > "C:\\some fold\\single_instance.exe" "C:\\\\Program\\ Files\\\\Mozilla\\ Firefox\\\\firefox.exe -console" "C:\\Users\\Public\\Pictures\\Sample Pictures\\Lighthouse.jpg"  

## Tips

### Windows (Explorer.exe)

If you want to add context menu entry when you click right mouse button on file/s, you need to open 'regedit.exe' from 'Start' panel or 'Run' ('Win+R') menu.  
Next, create custom key-entry in  
> HKEY_CLASSES_ROOT\*\shell\  

with custom name (4ex., 'SingleInstance'), add sub-entry with name **'command'** (system reserved name!) to them, and pass your command with 'single_instance' program in that sub-entry.  
  
<img src="instr/win_regedit1.png">

For example, in case when you want to provide files to 'Mozilla Firefox' with optional flag '-console' (debug option in Firefox browser), you need such command:  
```"C:\some fold\single_instance.exe" "C:\\Program\ Files\\Mozilla\ Firefox\\firefox.exe -console" "%1"```

<img src="instr/win_regedit2.png">
    
### Linux KDE environment (+ Dolphin File Manager)
    
If you want  to add context menu entry in 'KDE' Linux graphical environment, you need to create file in one of the next paths (depending on the version of KDE):
> /usr/share/kservices5/ServiceMenus/  
> /usr/share/kde4/services/ServiceMenus/

<img src="instr/kde_dolphin_1.png">

    
With approximately the following content (in this example we pass arguments to the 'libreoffice' with '--view' optional flag):
    
```
[Desktop Entry]  
Actions=SingleInstanceAction;  
Type=Service  
ServiceTypes=KonqPopupMenu/Plugin  
MimeType=application/octet-stream;inode/directory;image/*;  

[Desktop Action SingleInstanceAction]  
Exec="/home/user/some dir/single_instance" "/bin/libreoffice --view"     %f  
Name=SingleInstance:)  
Name[x-test]=xxSingleInstance:)xx  
Icon=k3b  
```
<img src="instr/kde_dolphin_2.png">

## Additional info
Tested on: Windows XP, Windows 7, Windows 10, Debian 11, Ubuntu 24.04, Fedora 41. 

Checked for memory leaks via 'Valgrind' and 'LeakSanitizer'. 

Necessary non-standard libs and headers for build you can find in mine 'C_stuffs' repo.
