# 4. Quatre voies pour démarrer un Hurd

État : à moitié. Les voies 1, 2 et 3 sont prouvées, de rien jusqu'à une connexion. La voie 4 a montré l'installateur, et n'a pas été suivie jusqu'au bout. Le bureau démarre aussi depuis un seul fichier, dans des machines virtuelles seulement.

Un portage que seuls ses auteurs savent démarrer reste chez ses auteurs. Chaque voie est donc un seul script, dans [`hurd/start`](../../hurd/start), et demande Linux avec Docker ou Podman. KVM la rend rapide.

| | Voie | Pour qui | Ce qui en sort |
|---|---|---|---|
| 1 | `1-debootstrap.sh` : un disque fait des paquets de Debian | qui veut savoir ce qu'il y a dedans, ou le changer | un petit disque, prêt pour ssh |
| 2 | `2-installer.sh` : l'installateur de Debian, sans questions | qui veut ce que Debian propose, tel que Debian le fait | le système officiel |
| 3 | `3-nfs.sh` : pas de disque, des fichiers venus d'un serveur | qui compile sur Linux et exécute sur le Hurd | une machine qui oublie, avec un dossier qui n'oublie pas |
| 4 | `netboot/custom.ipxe` : une entrée pour netboot.xyz | qui a un réseau et une machine, réelle ou virtuelle | l'installateur, choisi dans un menu |

## Voie 1 : des paquets à un disque

debootstrap [23] déballe des paquets sur Linux, puis laisse le nouveau système terminer sa propre installation. La seconde moitié a besoin du Hurd lui-même, puisque ses programmes ne tournent pas sur Linux. Le premier démarrage n'est donc pas une connexion ; c'est
le reste de l'installation, et la machine s'éteint d'elle-même quand elle a fini.

- **Durée :** 2 minutes 19 secondes, avec KVM et les paquets déjà téléchargés ; 165 paquets.
- **Chaque fois pareil :** les paquets viennent d'un jour figé de l'archive de Debian [24], pas d'« aujourd'hui ». Le contenu peut ainsi être reproduit. Le disque n'est pas identique bit pour bit, ce que veut dire « reproductible »
  au sens strict [25].
- **Le disque n'a pas encore de journal** (chapitre 6). Une machine tuée en plein travail peut s'arrêter au démarrage suivant sur une question à propos du disque. Arrêtez-la avec `halt`.
- **La preuve :** une connexion par ssh avec une clé créée pour ce disque, son propre nom, le réseau par DHCP, une page obtenue par HTTP, `apt-get check`, `apt-get update`, un arrêt propre.
- **Ce que la première version avait de faux :** le nouveau système ne pouvait pas rafraîchir sa liste de paquets. Les paquets viennent de l'archive des portages de Debian, qui signe avec une clé à elle, et cette clé n'était pas sur le disque. Notre test ne l'a pas
  vu, parce que `apt-get check` ne regarde que ce qui est installé. Cela s'est vu quand le disque a servi à un vrai travail, quelques minutes après la publication. Maintenant, le test lance aussi `apt-get update`, et il échoue sur l'ancien disque, comme il se doit.

Ce qui faisait obstacle : un conteneur sans root n'a pas le droit de créer des fichiers de périphériques ; il fallait mettre le chargeur de démarrage sur un disque qu'aucune machine n'avait encore démarré ; et seuls les propres paquets du Hurd
connaissent l'ordre dans lequel démarrent ses premiers serveurs.

## Voie 2 : l'installateur de Debian, sans questions

L'installateur de Debian lit ses réponses dans un fichier (*preseeding* [26]). Ce fichier est placé dans l'image officielle ; rien d'autre n'y est changé. Le mot de passe de l'administrateur est tiré au hasard à chaque fois, et une clé ouvre ssh.

- **Durée :** sept minutes et demie la première fois, dix la deuxième, parce qu'il charge par le réseau ; puis une connexion après 23 secondes.
- **La preuve :** deux installations complètes depuis le début : 335 paquets, aucun cassé, le réseau. Toutes deux sur notre propre machine, pas sur une machine vierge. Elle garde le noyau de Debian ; 1000 pauses d'une milliseconde prennent donc 22 secondes.
- **Le piège : la mémoire.** Avec 2 Go, une installation s'est figée pendant qu'elle lisait la liste des paquets de Debian. L'écran de l'installateur ne montrait rien ; seule la console du noyau disait *unable to recycle any page* : il ne trouvait aucune
  mémoire à libérer. Avec 4 Go, le CD ne peut pas être monté ; probablement parce que QEMU place alors une partie de la mémoire là où le pilote du lecteur de CD ne peut pas l'atteindre. Avec 3 Go, les deux marchent, et le script en prend donc 3. Deux essais antérieurs s'étaient
  arrêtés avant cela, au paquet du noyau ; il n'est pas démontré qu'ils avaient la même cause.

## Voie 3 : aucun disque

La machine charge un petit système en mémoire par le réseau, puis monte par NFS un dossier de l'hôte Linux. On peut éditer et compiler sur Linux et exécuter sur le Hurd la seconde d'après. Quand la machine se casse, un redémarrage la répare.

**La preuve :** lire, écrire, renommer, supprimer, et un programme lancé depuis ce dossier. C'est cette voie qui a trouvé le défaut du client NFS (section 3.8), parce qu'elle utilisait un autre serveur que tout le monde.

**Ce que la machine vierge a montré.** Chez GitHub, la connexion marchait, et un fichier écrit dans le dossier n'arrivait pas. Deux choses n'étaient vraies que sur notre propre machine. Le client NFS de Debian parle UDP, et le serveur du script n'écoute qu'en TCP ;
le client attendait donc pour toujours, et le fichier allait dans le dossier vide qui se trouve dessous. Et notre propre client, avec lequel nous avions prouvé cette voie, avait été construit à la main et ne se trouvait dans aucun lieu public. Maintenant, le script va le chercher, et vérifie sa somme de contrôle.

**Le disque en mémoire est un correctif de Debian.** La source d'origine du noyau ne l'a pas. Notre noyau à l'horloge plus rapide (chapitre 6), construit depuis cette source, ne pouvait donc pas démarrer ainsi au début, et la voie 3 tournait avec celui de Debian : 1000
pauses d'une milliseconde prenaient 20 secondes. Avec le correctif de Debian ajouté aux nôtres, elles en prennent 2, et la connexion arrive après 23 secondes. *Leçon :* le noyau d'une distribution est plus que ce que dit son numéro de version ; avant de le remplacer, lisez ses correctifs.

Autre point ouvert : le système entier ne peut pas encore vivre sur NFS. Les bibliothèques partagées ont besoin de `mmap`, que le client n'a pas.

## Et le bureau

Une connexion en mode texte est pour ceux qui aiment cela. `desktop.sh` prend une copie du disque de la voie 1 et y ajoute [Soul Desktop](https://github.com/congzhangzh/soul-desktop) : la machine montre alors un écran, un dock et un terminal, et on la regarde avec une visionneuse VNC.

![Un terminal sur le Hurd, dans Soul Desktop](../../hurd/desktop/desktop.png)

- **Ce qui vient d'où :** 129 paquets de Debian, et une archive de 12 Mo avec les parties que Debian n'a pas sous la forme dont nous avons besoin : Wayland, la bibliothèque qui dessine les fenêtres (wlroots), le serveur de la carte graphique, GTK, un terminal, un petit navigateur, le serveur de bureau à distance, et le bureau. (La première archive faisait 8 Mo, sans navigateur ni bureau à distance ; le nombre de paquets et les durées donnés ici viennent de celle-là.) Chacune est listée
  avec sa version, sa somme de contrôle, notre correctif et sa licence, et un script les construit toutes dans un Hurd tout neuf.
- **Durée :** l'archive se construit en un quart d'heure sur un processeur. Ajouter le bureau à un disque prend 2 minutes quand les paquets sont déjà là ; la connexion répond ensuite après 16 secondes, et le bureau est là quelques secondes plus tard.
- **La preuve :** le test démarre le disque, voit tourner les deux moitiés du bureau, et prend une image de l'écran. À la main, par VNC et par le bureau à distance : un mauvais mot de passe est refusé, le bon ouvre le bureau, un clic ouvre le terminal, et ce que l'on tape arrive.
- **Deux choses que seule une machine neuve a montrées.** Le disque n'a pas `xz`, et l'archive ne pouvait donc pas y être ouverte ; sur la machine qui l'avait construite, `xz` était bien sûr installé. Et un script qui demande à chaque programme ses bibliothèques s'arrêtait
  en silence au premier fichier qui n'est pas un programme.
- **Les limites :** l'écran et le bureau à distance sont deux sessions ; une fenêtre de l'une n'apparaît pas dans l'autre. Le son ne passe que par le bureau à distance. L'entrée *Preferences* du menu ne fait rien, car il n'y a aucun programme pour ouvrir un fichier.

## Le bureau sans disque

`live.sh` emballe le disque terminé du bureau dans un seul fichier, `soul-live.iso`, pour un DVD et pour une clé USB, pour BIOS et pour UEFI. Le système entier tourne en mémoire. Il ne touche à aucun disque, et il ne garde rien.

**Comment.** GRUB charge tous les fichiers à travers le micrologiciel de l'ordinateur ; le Hurd n'a donc pas besoin d'un pilote pour la clé. Le noyau garde le système compressé comme un disque en mémoire. Le serveur du système de fichiers l'ouvre sous le nom `gunzip:device:rd0` : un *store* (une source d'octets) posé sur un autre, et celui du dessus décompresse ce que donne celui du dessous. Les deux pièces étaient déjà dans le Hurd, et aucune ligne de C n'a été écrite.

**La preuve :** l'image finale a démarré trois fois sur trois, comme DVD et comme clé USB, avec BIOS et UEFI, et après le bon mot de passe, le bureau s'est ouvert. Il est là environ une demi-minute après le menu. Il lui faut 4 Go de mémoire.

**Deux choses que seul UEFI a montrées.** Le noyau n'apprend l'emplacement des tables ACPI que par la deuxième édition du protocole de GRUB [34] ; avec la première, la machine redémarrait sans cesse, sans un mot. Et la console, qui n'a pas de mode texte dans ce cas, dessine elle-même les lettres et a besoin d'une police que le petit disque avait laissée de côté. L'histoire des deux est dans le [rapport du cinquième lot](../batches/2027-01-02-live/technology-report.fr.md).

**Les limites :** seulement des machines virtuelles, et avec KVM : sans lui, l'unique démarrage que nous avons essayé s'est terminé par une invite de connexion et un écran noir. Sur un véritable ordinateur, aucun bureau n'apparaîtrait, parce que le serveur de l'écran (section 3.3) ne connaît que la carte que présentent QEMU et Bochs. Aucun n'a été essayé.

## Voie 4 : une entrée de menu

netboot.xyz [27] est un menu de démarrage qui charge des systèmes par le réseau, et il accepte des entrées personnelles. Il faut donner au noyau du Hurd plusieurs fichiers avec des arguments, sous une forme que le chargeur placé sous le menu (iPXE [28])
n'offre pas pour le Hurd 64 bits, tel que nous l'avons essayé. L'entrée charge donc en entier la petite image d'installation de Debian, au moyen de MEMDISK [29], qui fait un disque avec de la mémoire.

**Le piège : deux dates.** La petite image charge le reste de l'installateur depuis l'archive du jour. La dernière image publiée par Debian, de mars 2026, ne s'y accorde plus : l'outil qui crée le système de fichiers réclamait une bibliothèque C plus récente que celle de
l'image. L'entrée prend donc l'image que Debian construit chaque jour.

**Jusqu'où c'est allé.** Avec l'image quotidienne du 1er janvier 2027 et nos réponses de la voie 2, l'installateur démarre, trouve le réseau et charge ses composants. Puis l'outil de partitionnement dit *No root file system is defined* et recommence ; le disque reste
vide. On ne sait pas pourquoi : la voie 2 utilise les mêmes réponses avec l'image de mars, et là, le disque est partitionné. L'entrée *Automated install* de la même image n'a pas pris ce que l'on tapait ; celle qui est sélectionnée à l'ouverture du menu l'a fait.

**Ouvert :** une installation complète par cette voie, et une entrée dans le menu public, pour que personne n'ait besoin du nôtre.
