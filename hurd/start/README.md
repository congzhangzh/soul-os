# Four ways to start a Hurd

Each is a script that anybody can repeat: a Linux computer, Podman or Docker, no root. Everything else (debootstrap, QEMU, GRUB, iPXE, an NFS server) is in a tool container that the scripts build by themselves (`Containerfile`).

| | Way | Command | Good for |
|---|---|---|---|
| 1 | A disk from Debian's packages | `./1-debootstrap.sh` | development: the same moment of Debian's archive gives the same packages, and you choose them |
| 2 | Debian's own installer, hands-free | `./2-installer.sh` | the system as Debian makes it |
| 3 | No disk: the system comes over the network into memory, your work is on NFS | `./3-nfs.sh` | many machines, fresh at each start |
| 4 | From the menu of [netboot.xyz](https://netboot.xyz) | `netboot/custom.ipxe` | a real computer, without a stick or CD |

After 1 or 2, start the machine and log in, with the key that the scripts made (there are no passwords):

```
./run.sh debootstrap          # or: ./run.sh installer
ssh -i out/key -p 2226 root@127.0.0.1
```

**State (2 January 2027):** 1 and 3 are proved from nothing to a login. 2 stops when the installer comes to the kernel package; 4 was seen up to the installer's menu. [More](../../docs/hurd-book/04-start.md)

`./test.sh debootstrap ./run.sh debootstrap` starts a machine, logs in, looks whether packages and network are in order, and ends it; GitHub does that with ways 1 and 3 on a clean computer at each change.

Everything the scripts make lies in `out/`. With KVM (`/dev/kvm`) each way takes minutes, without it hours. Podman without root needs the package `crun` to use KVM; else the scripts take Docker if it is there.
