# xdg-desktop-portal-glacier

A backend of [xdg-desktop-portal](https://flatpak.github.io/xdg-desktop-portal/) for the Glacier UX of Nemo Mobile.
The dialogs are QML windows with Nemo.Controls, so they look like the Glacier apps. It needs Qt 6 and mlite6 only.

Interfaces:

- `org.freedesktop.impl.portal.AppChooser`: which app opens a file or a link
- `org.freedesktop.impl.portal.FileChooser`: open files or a folder, save a file, save files into a folder
- `org.freedesktop.impl.portal.Settings`: `org.freedesktop.appearance` `color-scheme` and `accent-color` from the
  Glacier theme (dconf `/nemo/apps/libglacier/themePath`)

The session chooses it in `glacier-portals.conf` (glacier-home) with `default=glacier`.

## Build and test

```
cmake -S . -B build -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

The tests run the D-Bus side on a private session bus (`dbus-run-session`); they need no screen.
