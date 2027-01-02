# Rapport technique : le système entier en mémoire

*Cinquième lot du 2 janvier 2027. Le même lot [du côté de l'utilisateur](story.fr.md). Plus en profondeur, et les sources : [le livre](../../hurd-book/README.fr.md).*

## En résumé

| Problème | Cause | Changement | Avant → après | Sûr ? |
|---|---|---|---|---|
| pour essayer le bureau, il fallait créer un disque | il n'y avait pas d'image à démarrer | un seul fichier pour DVD et clé USB, qui charge le système en mémoire | deux scripts et quelques minutes → un fichier | l'image finale a démarré 3 fois sur 3 |
| avec UEFI, la machine redémarrait sans fin | le noyau ne trouvait pas les tables ACPI | avec UEFI, le menu de démarrage utilise la deuxième édition du protocole de GRUB | 0 démarrage sur 4 → 3 sur 3 | la cause a été lue dans la mémoire du noyau arrêté |
| avec UEFI, une connexion, mais pas de bureau | la console se terminait, parce que sa police n'était pas installée | un paquet de Debian de plus | pas d'écran → le bureau | vu, et le test en prend une image |

Tout cela dans des machines virtuelles. Aucun véritable ordinateur n'a été essayé.

## 1. Qui lit la clé ?

Un système qui démarre depuis une clé USB a besoin d'un pilote pour cette clé, avant même d'avoir quoi que ce soit d'autre. Pour le Hurd, ce chemin serait long. Le Hurd ne la lit donc pas. GRUB charge tous les fichiers pendant que le micrologiciel de l'ordinateur donne encore accès aux disques : le noyau (255 Ko), deux petits programmes pour les premiers pas (le système de fichiers et le chargeur de programmes), et un seul gros fichier, `root.gz`, avec
tout le reste.

Le noyau garde ce fichier comme un disque en mémoire, `rd0`. Puis le serveur du système de fichiers, `ext2fs`, ouvre `gunzip:device:rd0`. C'est un *store*, le mot du Hurd pour un endroit d'où viennent des octets, et les stores peuvent s'empiler : celui-ci décompresse ce que donne celui du dessous. Personne n'a eu à écrire une ligne de C pour cela. Les pièces étaient là.

Le prix est la mémoire. Le fichier compressé (300 Mo) et le système décompressé s'y trouvent tous les deux. Juste après le démarrage, avec les deux bureaux en marche, environ 2 Go sont utilisés :

| La machine a | Libre après le démarrage |
|---|---|
| 4 Go | 2,0 Go |
| 3 Go | 1,0 Go |
| 2,5 Go | 0,5 Go |

Le système de fichiers n'a pas de journal. Un journal protège un disque contre un arrêt soudain, et ici, un arrêt soudain ne laisse rien à protéger.

## 2. UEFI : une machine qui ne fait que redémarrer

Avec BIOS, l'image a démarré du premier coup. Avec UEFI, le menu apparaissait, les fichiers étaient chargés, l'écran devenait noir, et le menu apparaissait de nouveau. Aucun message.

Nous avons donc dit à la machine émulée de s'arrêter là où elle aurait redémarré, et lu les messages du noyau dans sa mémoire. Le dernier : *APIC initialization failed (no ACPI RSDP found)*.

Le RSDP est l'adresse d'une table, et cette table mène à tout ce qu'un PC moderne dit de lui-même. Avec BIOS, il se trouve dans le premier mégaoctet, et un noyau peut l'y chercher. Avec UEFI, il peut se trouver n'importe où. Le micrologiciel dit au chargeur de démarrage où il est, et le chargeur doit transmettre l'information. La première édition du protocole de GRUB, *multiboot*, n'a pas de champ pour cela. La deuxième,
*multiboot2*, en a un [34]. GNU Mach le lit là, et seulement là. Il était prêt ; c'est notre menu qui avait demandé à l'ancienne manière.

Le changement tient en une ligne du menu : avec UEFI, `multiboot2` au lieu de `multiboot`.

## 3. Une connexion sans écran

Maintenant, le système démarrait, et ssh répondait. L'écran restait noir. Dans le journal du bureau : pas de `/dev/cons/kbd`. C'est le clavier, et c'est la console du Hurd qui l'offre. La console s'était terminée.

Avec BIOS, la carte graphique a un mode texte, et les lettres viennent de la carte. UEFI n'a pas de mode texte ; la console doit donc dessiner elle-même chaque lettre, et pour cela, il lui faut une police. Sur le disque, il y avait un lien vers l'une d'elles : `/usr/share/hurd/vga-system.bdf`, et il pointait vers un paquet qui n'était pas là. Le paquet `hurd` de Debian ne fait que le recommander, et notre disque laisse de côté les paquets recommandés pour rester petit.
La console a dit *Function not implemented*, et s'est terminée.

`desktop.sh` installe maintenant ce paquet (`bf-utf-source`, 1 Mo à télécharger, 10 Mo sur le disque).

**Ce que nous avons appris :** on fait un petit système en laissant des choses de côté, et chaque chose laissée de côté revient à affirmer que personne n'en a besoin. Ici, c'était vrai pour toutes les machines que nous avions essayées, et faux pour la première d'une autre sorte.

## 4. Des chiffres

Du choix dans le menu jusqu'à ce que le système réponde, avec KVM, sur un ordinateur qui faisait aussi d'autres travaux :

| Démarré comme | Secondes |
|---|---|
| DVD, BIOS | 25, 27, 28, 29 |
| clé USB, BIOS | 14 |
| clé USB, UEFI | 17, 14 |

Le fichier fait 344 Mo. Le créer à partir d'un disque terminé prend 44 secondes, et tout faire à partir de rien, 7 minutes, quand les paquets sont déjà là.

**Combien d'essais.** L'image finale : trois démarrages par le test, comme DVD, comme clé USB avec UEFI, et comme clé USB par la première entrée du menu, où ni ssh ni le bureau à distance n'ont le droit de répondre. Les trois réussis, chacun avec une image du bureau verrouillé. Puis une fois à la main : un mauvais mot de passe est refusé, le bon ouvre le bureau. Deux images antérieures, faites de la même façon : sept démarrages, tous réussis.

**Quand c'est plein.** Nous avons écrit un fichier jusqu'à ce que plus rien ne tienne. Les programmes disaient *No space left on device*, le bureau et la connexion continuaient, et une fois le fichier supprimé, tout allait bien.

## 5. Ce qui reste ouvert

| Quoi | Ce que nous savons |
|---|---|
| un véritable ordinateur | le serveur de l'écran ne connaît que la carte que présentent QEMU et Bochs. Il pourrait prendre l'image simple qu'offre le micrologiciel ; c'est le plan (chapitre 7 du livre) |
| VirtualBox, VMware et d'autres | pas essayé |
| sans KVM | essayé une fois, sur un ordinateur occupé : le système est arrivé après environ trois minutes, et l'écran est resté noir. La console du Hurd attend son propre démarrage pendant un temps fixe, elle a renoncé (*Connection timed out*), et sans la console il n'y a ni clavier ni bureau |
| depuis le réseau, par iPXE ou netboot.xyz | pas essayé avec cette image ; c'est la suite |
| un installateur | il n'y en a pas |
| naviguer longtemps sur le web | pas essayé jusqu'à ce que la place soit pleine |
