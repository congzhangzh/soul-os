# Rapport technique : un Hurd par un seul script, son horloge, ses fichiers

*Lot du 2 janvier 2027 : versions v20270102.1, .2 et .3. Le même lot [du côté de l'utilisateur](story.fr.md). Plus en profondeur, et les sources : [le livre](../../hurd-book/README.fr.md), chapitres 4 à 6.*

## En résumé

| Problème | Cause | Changement | Avant → après | Sûr ? |
|---|---|---|---|---|
| une pause de 1 ms en prend 20 | 100 tops d'horloge par seconde, et une attente est arrondie vers le haut | 1000 tops | 20 000 → 2 000 µs | mesuré, trois passages |
| les tubes, les sockets, `poll` et la demande de l'heure sont lents | chaque regard sur l'horloge lisait le HPET, que KVM émule : 6,4 µs à chaque fois | le compteur du processeur entre deux tops | heure 6,7 → 0,20 µs, tube 22 → 3,6, socket 44 → 8,3 | mesuré, trois passages |
| créer et supprimer un fichier prend 421 µs, et un arrêt brutal peut exiger une personne | chaque changement d'un dossier est écrit aussitôt ; personne ne peut savoir dans quel ordre les dernières écritures sont arrivées | un journal a été essayé et **retiré** (section 2) | inchangé : 421 µs | mesuré |
| pas de chemin facile vers un Hurd | — | trois voies par script | une connexion à partir de rien | les voies 1 et 3 sur les machines vierges de GitHub, la voie 2 deux fois sur la nôtre |
| `uv` ne connaît pas le système | trois bibliothèques et sa propre liste de plateformes | trois correctifs | il tourne | la version, un environnement, des paquets, dont un compilé |

Conditions : une machine virtuelle avec un processeur et KVM, au repos, médianes. Rien n'a été essayé sur un véritable ordinateur, et les arrêts brutaux mettaient fin à la machine virtuelle de l'extérieur ; aucune vraie coupure de courant.

## 1. L'horloge : deux changements

**Ce que nous croyions.** Un message entre deux programmes coûte 5 à 10 microsecondes sur le Hurd ; tout ce qui est fait de messages doit donc être lent. **Ce qui était vrai.** Un message en coûte 0,2. Le reste était l'horloge.

GNU Mach regarde l'heure chaque fois qu'il passe d'un fil d'exécution à un autre, pour compter ce que chacun a consommé. Il lisait pour cela le HPET. Sur un véritable ordinateur, c'est une lecture lente ; sous KVM, elle quitte la machine virtuelle, et c'est QEMU qui répond. Un regard : 6,4 µs. Un
octet à travers un tube demande plusieurs passages, donc plusieurs regards.

Le correctif lit le compteur du processeur (TSC), étalonné une fois sur le HPET au démarrage, et seulement pour le temps écoulé depuis le dernier top. Une erreur ne peut donc pas grandir pendant plus d'un millième de seconde. Le deuxième correctif fait passer les tops de 100 à 1000 par seconde. Son prix :
une machine au repos utilise de 0,9 à 1,0 % d'un processeur au lieu de 0,5.

Fichiers : `hurd/patches/gnumach-1-clock-1000.patch`, `gnumach-2-processor-counter.patch` ; les mesures sont dans `hurd/speed/`.

**Vérifié avec lui :** 76 cas sur 76 pour les appels d'événements, les 148 cas de Wayland trois fois avec le même résultat qu'avant, 50 sur 50 pour PipeWire. Le son en blocs de 512 et de 256 trames garde maintenant son rythme ; en blocs de 128, il l'a gardé dans un des deux passages.

## 2. Les fichiers : un remède que nous avons retiré

Le serveur de fichiers que Debian livre sait déjà tenir un journal ; les disques sont créés sans. Sur des machines de test, il faisait ce que nous espérions :

| Microsecondes | Sans | Avec |
|---|---|---|
| créer | 207 | 7,9 |
| supprimer | 204 | 7,3 |
| stat | 6,4 | 9,6 |
| lire 1 octet | 3,6 | 5,3 |

Une machine coupée en pleine écriture est revenue d'elle-même, avec les fichiers enregistrés entiers. Tous nos tests étaient verts. Puis la machine vierge de GitHub a créé un nouveau disque, et le nouveau système s'est figé à son premier démarrage, pendant 40 minutes, avant que le premier paquet ne soit déballé. Nous avons donc compté les premiers démarrages :

| | noyau de Debian | notre noyau à l'horloge plus rapide |
|---|---|---|
| sans journal | 0 figé sur 81 | 0 sur 173 |
| avec un journal | **10 sur 57** | **46 sur 65** |

(Sur notre propre ordinateur et chez GitHub, ensemble.) Le journal seul est donc en faute, dans le serveur de fichiers tel que Debian le livre ; l'horloge plus rapide rend seulement la chose bien plus fréquente. *Notre propre erreur en chemin :* notre ordinateur seul montrait 0 sur 19 avec le noyau de Debian, et pendant un quart d'heure, nous avons cru, et écrit dans les notes de la version .3, qu'il fallait les deux. Aucune version n'a contenu le journal. La cause est trouvée : deux parties du serveur de fichiers s'attendent l'une l'autre. Une réparation est en cours de test.

*Leçon :* « le test a réussi » est un nombre d'essais, pas un mot. Un démarrage sur deux échoue, et un test qui ne démarre qu'une fois est vert la moitié du temps.

Nous avons aussi écrit un correctif pour les disques sans journal (`hurd-ext2fs-1-directories.patch`, 16,5 µs). Sa première forme était aussi rapide, et après un arrêt brutal, 49 fichiers enregistrés sur 50 étaient abîmés. L'ordre des écritures fait toute la différence, et aucun test de vitesse ne la montre.

## 3. Trois voies pour démarrer, et ce qu'une machine vierge nous a appris

- **La voie 1** déballe les paquets de Debian sur Linux ; le premier démarrage du Hurd termine l'installation. Les paquets viennent d'un jour figé de l'archive de Debian.
- **La voie 2** lance l'installateur de Debian avec les réponses déjà données.
- **La voie 3** n'a pas de disque : le système arrive en mémoire, un dossier arrive de Linux par NFS. Il a fallu ajouter à notre noyau un correctif de Debian, pour le disque en mémoire.
- **La voie 4**, une entrée pour netboot.xyz, n'est pas terminée. Elle s'arrête sur *No root file system is defined*.

Deux défauts ne sont apparus que sur une machine vierge, où rien n'avait été préparé à la main. Notre client NFS se trouvait sur notre propre machine et dans aucun lieu public. Et le client de Debian parle UDP, alors que notre serveur n'écoutait qu'en TCP. Un troisième est apparu quand nous avons utilisé le nouveau disque pour un vrai travail : il lui manquait `debian-ports-archive-keyring`, et `apt-get update` refusait donc l'archive ;
notre test n'avait interrogé que `apt-get check`, qui regarde ce qui est installé. Le test lance maintenant `apt-get update` et échoue sur l'ancien disque.

## 4. uv

Environ 650 bibliothèques, et trois ne connaissaient pas le Hurd : `cap-primitives`, `aws-lc-sys`, et un allocateur que l'on laisse de côté. uv lui-même a besoin d'un système de plus dans sa liste. **Non résolu :** personne ne publie de Python pour le Hurd, uv utilise donc celui de Debian, et les tests propres à uv n'ont pas été lancés.

## 5. Ce qui reste ouvert

| Quoi | Ce que nous savons |
|---|---|
| le noyau pour plusieurs processeurs se fige sous la charge | vu deux fois, une fois avec une assertion dans `vm_page_seg_free_to_buddy`, une fois sans un mot ; à l'étude |
| un nouveau système avec un journal se fige | 10 premiers démarrages sur 57 avec le noyau de Debian, 46 sur 65 avec le nôtre ; cause trouvée, réparation en test |
| un système de fichiers racine se fige après `sync` | deux fois sur une machine plus ancienne ; la cause est trouvée, une réparation est en cours de test |
| `stat` et les petites lectures | 10 fois macOS : quatre messages pour une question |
| les correctifs pour les projets | préparés, aucun encore envoyé |
