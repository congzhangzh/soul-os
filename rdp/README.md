# Soul OS over RDP

Soul Desktop in a container with the session manager of our [RDP kit](https://github.com/congzhangzh/rdp-release-kit):
a login starts the desktop, and it waits for you when you leave. Linux, x86_64, podman.

```
podman build -t soul-os-rdp:dev rdp
rdp/run.sh 127.0.0.1                  # or this computer's address in your private network
podman exec soul-os-rdp systemctl status freerdp-shadow-sesman
podman rm -f soul-os-rdp              # stop; your files stay in the volume soul-os-rdp-home
```

- The password is the only lock; `run.sh` makes one. Give it an address of a private network, never one that the internet or a café’s Wi-Fi reaches.
- On board: Chromium, Google Chrome, Ghostty and foot, a file manager and an editor, htop, btop, curl, wget, uv.
- `soul` may use `sudo` without a password. What you install that way is gone with the container (`podman rm`); only the home folder stays.
- It does not start again by itself after a reboot.
- It draws in software, without the graphics card.
- Use a current RDP client: an old test build of ours (October 2026) asks for AV2 and then shows a black picture.
