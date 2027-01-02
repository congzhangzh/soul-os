# 7. Et ensuite

État : complet, et changeant. L'ordre est le plan ; il n'y a pas de dates.

## Le but : bon pour tous les jours

Un système est bon quand quelqu'un l'utilise un mardi ordinaire sans y penser. C'est maintenant le but, et il passe avant toute nouvelle fonction. Trois systèmes nous montrent vers quoi tendre, et aucun n'est à copier :

- de **macOS**, l'impression : il répond aussitôt, il est calme, et les choses sont là où on les cherche. Là, nous voulons faire mieux, pas aussi bien ;
- de **FreeBSD**, la simplicité qui donne de la puissance : un système entier dont les parties vont ensemble, peu de commandes, un livre qui dit la vérité sur lui ;
- de **Linux**, la liberté d'essayer : n'importe quel programme, n'importe quelle idée, et un chemin de retour quand elle était mauvaise.

Ce qui nous est propre, c'est le sol en dessous : un système fait de serveurs, dont on peut regarder, remplacer ou enlever une partie pendant que le reste continue.

« Bon pour tous les jours » est donc une liste, et chaque ligne a un test. Une ligne compte quand le test a réussi sur une machine créée par nos propres scripts, pas quand cela a marché une fois.

| # | Une journée demande | C'est fait quand | Aujourd'hui |
|---|---|---|---|
| 1 | une machine qui ne se fige jamais | 24 heures de travail ordinaire sur trois machines, aucun blocage | **non :** deux défauts. Le système de fichiers d'une machine plus ancienne s'est figé après `sync` : cause trouvée, réparation en test. Les nouveaux systèmes avec un journal peuvent se figer à leur premier démarrage : le journal est retiré, la cause trouvée, une réparation en test |
| 2 | rien de perdu quand elle s'arrête sans prévenir | coupée en pleine écriture, elle revient d'elle-même et les fichiers enregistrés sont entiers | pas encore : il faut le journal, et il attend la ligne 1 |
| 3 | du démarrage au bureau sans une question | moins de 20 secondes jusqu'à un bureau qui répond | une connexion après 16 secondes ; le bureau vient tout seul, son temps n'est pas mesuré |
| 4 | mon propre compte | un utilisateur ordinaire avec un mot de passe ; rien du bureau ne tourne en root | oui : par la connexion à distance, et sur l'écran même de la machine, derrière un mot de passe |
| 5 | le web | un navigateur dans le dock, une heure à y lire et à y écrire | il est dans le dock d'un nouveau disque et affiche des pages ordinaires ; personne n'a passé une heure avec lui |
| 6 | le son | une vidéo avec le son, synchronisés | par la connexion à distance, dix minutes sans coupure ; pas essayé avec une vidéo |
| 7 | les fichiers : trouver, ouvrir, copier, et depuis mon autre ordinateur | chacune de ces actions sans terminal | pas encore regardé |
| 8 | un réglage que je peux changer | chaque entrée des réglages fait quelque chose | certaines ne font rien |
| 9 | un nouveau programme, et un chemin de retour | une commande installe, une commande ramène à hier | l'installation marche ; le retour est une copie du disque, à la main |
| 10 | une réponse immédiate | 9 lettres sur 10 à l'écran en moins de 0,1 seconde, même pendant que quelque chose se compile | 0,11 dans le navigateur, sans rien d'autre en marche |
| 11 | de l'aide | un inconnu passe la première heure avec ce livre seul | personne n'a essayé |

Les lignes 1 et 2 sont le noyau et les fichiers. Les lignes 3 à 6 sont un seul travail : les parties terminées arrivent sur le disque que fabrique un script. Les lignes 7 à 11 viennent après.

Un deuxième navigateur est aussi un choix : Firefox et Chromium tournent tous deux sous forme de fenêtres venues d'une machine Linux voisine du Hurd, jusqu'à ce que l'un d'eux tourne sur le Hurd lui-même.

## Bientôt

1. **La vitesse** (chapitre 6) : l'horloge et la création de fichiers sont faites sur des machines de test ; se renseigner sur des fichiers et lire de petits morceaux viennent ensuite. Puis un journal sur chaque nouveau disque, quand il sera sûr.
2. **Les quatre voies sur une machine vierge :** la troisième et la quatrième terminées, et toutes lancées par un robot après chaque changement, pour que « marche chez nous » devienne « marche ».
3. **Le son sur une ligne lente :** le serveur réparé conserve un bon réglage ; il doit encore en trouver un quand rien ne bouge à l'écran.
4. **Avec et sans machine virtuelle.** Aujourd'hui, seul QEMU est essayé, le disque démarre à l'ancienne (BIOS), et rien n'a jamais été démarré sur un véritable ordinateur. Ce devrait être aussi facile aux deux endroits. La forme est **une seule image pour une clé USB et un DVD :** elle démarre le bureau sans
   rien installer, et elle peut l'installer. D'abord dans une machine virtuelle, où tout le système tient en mémoire (la voie 3 du chapitre 4 en fait déjà la moitié). La même image devrait démarrer depuis le menu de netboot.xyz et depuis votre propre réseau. Puis le programme qui l'installe. Puis un véritable ordinateur, ancien (BIOS) ou récent (UEFI), avec l'image simple qu'offre le
   micrologiciel : le serveur derrière `/dev/dri/card0` (section 3.3) pourrait la montrer sans un pilote pour chaque carte. Puis la carte réseau, et le disque tout prêt dans les formats que prennent VirtualBox et VMware. Le reste est le numéro 12.
5. **Les autres outils qu'un développeur tape le premier soir,** maintenant que uv tourne, et un uv tout prêt à télécharger.

## Puis

6. **Renvoyer le travail chez lui.** Chaque correctif appartient à quelqu'un : Wayland, wlroots, GTK, PipeWire, WirePlumber, waypipe, FreeRDP, tinc, uv, deux bibliothèques Rust, le Hurd. Les petites réparations d'abord, parce que personne n'a à en discuter : -1 n'est pas une longueur, le processus 1 peut être son propre parent,
   la longueur d'un identifiant de fichier s'arrondit vers le haut. Chaque projet a ses propres règles, et une personne enverra et défendra chaque correctif.
7. **Les appels de Linux dans la bibliothèque C,** si ses développeurs les y veulent.
8. **Plusieurs processeurs,** sans perdre le disque.
9. **Une limite pour la mémoire,** pour qu'un seul programme ne puisse pas emporter le système avec lui.
10. **Le chemin réseau du Hurd,** pour qu'une rafale de paquets ne se perde pas.
11. **Le portail de bureau et le partage d'écran :** PipeWire transporte déjà les images.

## Loin

12. **Tout le vrai matériel.** Un affichage rapide, le son, le Wi-Fi. Les pilotes de NetBSD exécutés comme des programmes (rump) sont la voie la plus prometteuse, parce qu'ils s'accordent à l'idée du Hurd.
13. **Chromium sur le Hurd lui-même.** Sa base reposerait sur la bibliothèque du chapitre 5 ; son bac à sable serait à reconstruire, et le Hurd a peut-être de meilleures pièces pour cela : un programme qui ne reçoit aucun port vers un serveur ne peut pas l'atteindre.
14. **Un système qui démarre dans le bureau** et n'a plus besoin de Linux nulle part.

## Comment aider

- **Utilisez-le** et dites ce qui vous gêne. Le chapitre 2 est né d'une soirée avec une personne.
- **Prenez une ligne** du tableau du chapitre 6, ou un point ouvert du chapitre 4.
- **Portez un programme** sur le Hurd avec la liste de contrôle du chapitre 5, et envoyez la réparation aux auteurs de ce programme.
- **Corrigez ce livre.** Un chiffre faux est un défaut comme un autre.
