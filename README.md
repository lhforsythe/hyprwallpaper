## HYPRwallpaper. 
##### A GUI for hyprpaper and linuxwallpaper-engine written in C++ and GTK
---

<img width="955" height="1027" alt="image" src="https://github.com/user-attachments/assets/316f6482-17dd-4e92-9796-cb97aa3c5cdf" />
<img width="960" height="1046" alt="image" src="https://github.com/user-attachments/assets/595dbde1-f8e4-4750-834a-b9da8c97515a" />

### Required Dependencies:
To build, you'll need ``gtkmm-4.0`` and ``build-tools`` (cmake).
To actually use the app, you'll also need to ensure both ``hyprpaper`` and ``linuxwallpaper-engine`` are installed. You technically could only install one, depending on how you want to use the app, but hyprpaper is required for loading local wallpapers, and linuxwallpaper-engine is required for loading wallpaper engine (actually, it'll error out if you don't have both, but I'll fix this).

### Installation:
To-do.
### Building from source:
1. git clone this repository
2. cd into it
3. ``cmake .``
4. ``cmake --build .``
5. ``./hyprwallpaper``

### First launch:
After launching, a directory called "Wallpapers" will be placed within $HOME/Photos (if there isn't already one). Place all wallpapers within this directory. Any sub-directories created within this folder will show up as wallpaper categories within the app (it treats sub-directories as differing wallpaper categories).

### reason for dev:
'cause I don't like AI very much and there has been a huge influx of AI-generated linuxwallpaper-engine/hyprpaper GUIs that are both glitchy and inefficient (not saying that mine isn't). This one was developed as a passion project, where AI was only used in learning a few things with the GTKmm library. all code is mine, lol.
