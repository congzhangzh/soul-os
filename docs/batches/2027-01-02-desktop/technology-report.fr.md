# Rapport technique : le bureau par un seul script

*Deuxième lot du 2 janvier 2027 : version v20270102.4. Le même lot [du côté de l'utilisateur](story.fr.md). Plus en profondeur, et les sources : [le livre](../../hurd-book/README.fr.md), chapitres 3 et 4.*

## En résumé

| Problème | Cause | Changement | Avant → après | Sûr ? |
|---|---|---|---|---|
| le bureau ne tournait que sur notre propre machine | huit parties construites à la main, en une journée, dans un ordre que personne n'avait noté | une liste des sources, un script de construction, une archive de 8 Mo | une journée → deux minutes sur un disque terminé | fait sur un disque neuf ; GitHub le refait |
| « il démarre » n'est pas « on le voit » | une connexion ne dit rien d'un écran | le test demande les deux moitiés du bureau et garde une image de l'écran | pas de test → un test avec une image | l'image a aussi été regardée |
| des fichiers sans droits clairs | pas de licence dans le dépôt, et une bibliothèque sans fichier de licence | Apache 2.0, les correctifs sous les licences de leurs projets ; le texte de licence de chaque partie dans l'archive | ouvert → indiqué | la construction s'arrête quand un texte manque |

## 1. D'une journée de travail à une liste

`hurd/desktop/sources.list.txt` a une ligne pour chaque partie que Debian n'a pas sous la forme dont nous avons besoin : le fichier, sa somme de contrôle, d'où il vient, notre correctif, sa licence. Wayland, libdrm, wlroots, foot, grim, GTK 4, gtk4-layer-shell, Soul Desktop. Quatre d'entre elles portent un correctif à nous. `build.sh` lit la liste dans un Hurd tout neuf, construit dans
l'ordre, et emballe ce qu'il a fait.

Ce dont les programmes ont besoin chez Debian n'est pas écrit à la main. Le script demande à chaque programme terminé quelles bibliothèques il charge, et à Debian à quel paquet elles appartiennent. Une liste écrite à la main est juste le jour où on l'écrit.

`hurd/start/desktop.sh` copie le disque de la voie 1, démarre la copie, déballe l'archive, installe les paquets du même jour figé que le système lui-même, et fait démarrer le bureau avec la machine. Le premier disque n'est pas touché.

## 2. À quel serveur appartient l'écran

Sur Linux, un compositeur demande la carte graphique au noyau. Ici, c'est le serveur de la console qui a l'écran, le clavier et la souris, et notre partie dans wlroots les lui emprunte. Seul root peut demander. C'est toute la raison pour laquelle ce bureau tourne en root, et la première chose à changer.

Tout est dessiné par le processeur, dans les 1280 sur 800 qu'offre la machine virtuelle.

## 3. Trois pièges

- **Un disque neuf n'a pas `xz`.** L'archive est compressée avec lui. Notre machine plus ancienne avait ce programme ; le défaut est donc resté caché jusqu'à ce que le script rencontre un disque qu'il avait fait lui-même. L'archive est maintenant déballée sur Linux.
- **La licence qui n'est pas un fichier.** libdrm n'en a pas ; ses termes se trouvent en tête de cinq fichiers sources. La première archive est partie sans eux et n'a jamais été publiée. Maintenant, la construction les rassemble, et elle s'arrête si une partie n'a pas de texte de licence.
- **Un client de test qui ne savait pas pointer.** Notre petit programme VNC cliquait, et rien ne se passait. La faute était la nôtre : sans un certain mot dans son message d'accueil, QEMU n'envoie pas les positions. La visionneuse d'une personne l'envoie. Le produit avait raison et le test avait tort : une réparation du produit aurait cassé une chose qui marchait.

## 4. Comment nous le savons

Sur un disque neuf : une connexion après 16 secondes, 295 paquets, aucun paquet installé à moitié, 1000 pauses de 1 ms en 2 à 3 secondes, les deux moitiés du bureau en marche, et une image de 65 Ko qui les montre. À la main, par VNC : un clic a ouvert le terminal, et les commandes tapées dedans se sont exécutées. Nous avons cherché dans l'archive des noms et des chemins de la machine qui l'a faite : aucun.

## 5. Corrigé depuis le premier lot

Nous avions écrit qu'un journal n'arrête les nouveaux systèmes qu'avec notre horloge plus rapide. C'était faux : il le fait aussi avec le noyau de Debian, seulement moins souvent (10 premiers démarrages sur 57, contre 46 sur 65). Les disques n'ont pas de journal, et personne n'en a donc souffert ; [le premier rapport](../2027-01-02/technology-report.fr.md) dit comment nous en étions venus à le croire.

## 6. Ce qui reste ouvert

| Quoi | Ce que nous savons |
|---|---|
| un utilisateur ordinaire au lieu de root | marche déjà par la connexion à distance ; sur l'écran même de la machine, la console doit prêter ses périphériques à un utilisateur |
| le son, le navigateur, la connexion depuis un autre ordinateur | chacun marche sur notre propre machine ; on est en train de les mettre dans l'archive |
| Preferences ne fait rien | le bureau appelle `xdg-open`, qui n'est pas sur le disque |
| un arrêt brutal | peut exiger une personne au démarrage suivant, jusqu'à ce que le journal soit réparé |
