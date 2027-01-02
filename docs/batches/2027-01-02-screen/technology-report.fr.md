# Rapport technique : un écran pour un utilisateur ordinaire

*Quatrième lot du 2 janvier 2027. Le même lot [du côté de l'utilisateur](story.fr.md). Plus en profondeur, et les sources : [le livre](../../hurd-book/03-how-it-works.fr.md), et [comment construire et utiliser le serveur](../../../hurd/screen/README.md).*

« Avant » veut dire la version 20270102.4 ou, là où c'est indiqué, nos propres tests en chemin vers celle-ci.

## En résumé

| Problème | Cause | Changement | Avant → après | Sûr ? |
|---|---|---|---|---|
| le bureau sur l'écran même de la machine était celui de l'administrateur | seul root peut projeter la mémoire de la carte et utiliser ses ports | un petit serveur possède la carte ; le bureau s'adresse à lui par libdrm | root → un compte ordinaire | le test automatique liste qui fait tourner quoi |
| quiconque passait par là voyait le bureau | il démarrait ouvert | il démarre verrouillé | ouvert → d'abord un mot de passe | mauvais et bon mot de passe essayés à la main |
| le clavier et la souris appartiennent à root | les fichiers de la console ne connaissent pas `chown` | un lanceur les ouvre et transmet les fichiers ouverts | — | saisie à la main, sur l'écran |
| dans nos tests, le bureau à distance manquait après certains démarrages, sur certains ordinateurs | les registres des nouveaux processeurs Intel (AMX) ne tiennent pas dans le message du noyau ; un gestionnaire de signal détruit alors des registres du programme qu'il interrompt, et bash perd la sortie d'une commande | le noyau laisse ces registres éteints | 100 lectures perdues sur 100 → aucune | compté sur neuf machines avec un tel processeur ; voir la section 5 |
| pas de son | le système de son n'était pas sur le disque | PipeWire et WirePlumber, avec un réglage pour le Hurd | aucun → par le bureau à distance | dix minutes sans coupure, sur une machine au travail |
| dans nos tests, `sudo` se plaignait dans chaque terminal | le réglage du bureau pour l'éditeur de liens dynamique se transmettait aux programmes qu'il lance | le réglage est retiré après le démarrage | une ligne d'erreur → aucune | `sudo` dans le terminal, par RDP |

## 1. La carte derrière un fichier

Sur Linux, la carte graphique appartient au noyau, et les programmes s'adressent à lui par DRM. Le noyau du Hurd n'a rien de tel. Mais le Hurd a un bon endroit pour cela : un *translateur* (*translator*), un programme ordinaire qui se tient derrière un fichier. Le nôtre se tient derrière `/dev/dri/card0`, et le propriétaire et le mode de ce fichier décident qui peut avoir l'écran. C'est tout le système de droits, et
il était déjà là.

Un bureau ne remarque pas la différence, parce qu'il ne parle pas lui-même au fichier. Il utilise libdrm, la même bibliothèque que sur Linux. libdrm envoie chaque requête sous la forme d'un seul appel distant, et le serveur répond.

Chaque programme qui ouvre la carte reçoit un morceau de mémoire ordinaire pour ses images. Le serveur les copie vers la carte. La mémoire de la carte n'est jamais donnée à personne ; aucun programme ne peut donc lire ce qu'un autre montre. La copie est bon marché là où peu de choses changent : 13 ms pour une image entière de 1280 sur 800, un dixième de milliseconde pour un rectangle de 200 sur 40.

## 2. Le clavier et la souris

La console du Hurd les offre sous la forme de deux fichiers qui appartiennent à root. Un petit lanceur les ouvre, devient l'utilisateur et lance le bureau, qui hérite des fichiers ouverts. Quand le bureau se termine, le lanceur rend d'abord la carte, et le clavier ensuite. Dans cet ordre, la console en mode texte revient.

La console du Hurd 0.9 compte chaque ouverture de son clavier, mais seulement la dernière fermeture. Avec deux lecteurs, le texte ne revient jamais. Il n'y a donc qu'un lecteur, et l'on dit au serveur de ne pas y toucher.

## 3. Le verrou

Il appartient à Soul Desktop, qui sait maintenant démarrer verrouillé de lui-même. Le mot de passe est vérifié par PAM, comme partout sur Debian. Le verrou est en place avant la première image ; il n'y a donc aucun instant où l'on puisse voir le bureau.

## 4. Ce que les tests regardent maintenant

Le test du bureau regarde quel utilisateur fait tourner quel programme, prend une image de l'écran et regarde le port du bureau à distance. Il s'était compté lui-même : la ligne qui cherchait un programme contenait le nom de ce programme. C'est réparé. À la main, sur un disque construit à partir de rien : le verrou, un mauvais mot de passe, le bon, le terminal, le bureau
à distance à côté, et la fin avec `halt`, après quoi la machine était éteinte en 9,7 secondes.

## 5. Une commande qui ne dit rien

Dans 13 démarrages sur 120 sur les machines de GitHub, des commandes ont perdu leur sortie, et dans 5 d'entre eux, le bureau à distance manquait. Sur les nôtres : jamais. Dans le script de démarrage, `$(id -g soul)` n'avait rien donné : aucun message, code de sortie 0.

- **L'enchaînement.** `thread_get_state` remet les registres d'un fil d'exécution dans un tableau d'au plus 1024 mots, soit 4 Kio. Avec AMX, l'état des grands registres prend 11 Kio, et l'appel échoue donc pour tous les fils d'exécution. La bibliothèque C le fait avant chaque gestionnaire de signal. Quand
  il échoue, elle prend les seuls registres x87, et après le gestionnaire, le programme interrompu continue avec des registres vectoriels changés. La fonction qui répète une requête interrompue (`_hurd_intr_rpc_mach_msg`) en garde 16 octets dans un tel registre. Le
  serveur du tube reçoit n'importe quoi et répond `MIG_BAD_ARGUMENTS` ; bash met fin à sa lecture à la moindre erreur, comme s'il n'y avait pas de sortie.
- **La réparation** est dans le noyau, au moment où il prépare le processeur : les deux bits d'AMX restent hors de XCR0. L'état fait alors moins de 3 Kio. Correctif : `hurd/patches/gnumach-4-amx.patch` ; test : `hurd/speed/signal-read.c`.

| | lectures avec un signal qui ont été perdues | registres changés par un gestionnaire |
|---|---|---|
| un noyau qui prétend avoir 11 Kio | 100 sur 100 | 20 sur 20 |
| le même noyau, réparé | 0 sur 100 | 0 sur 20 |

| 153 démarrages sur les machines de GitHub, avant la réparation | démarrages | avec une sortie perdue |
|---|---|---|
| Intel Xeon 6975P-C et 8573C, avec AMX | 54 | 13 |
| Intel Xeon 8370C, AMD EPYC 7763, 9V74 et 9V45, sans AMX | 99 | 0 |

Puis la preuve sur de vrais processeurs : 16 des machines de GitHub, chacune avec les deux noyaux, sept démarrages de chacun là où le processeur a AMX, un de chacun là où il ne l'a pas.

| Processeur | Noyau | Démarrages | avec une sortie perdue | Lectures avec un signal qui ont été perdues | Bureau incomplet |
|---|---|---|---|---|---|
| avec AMX : neuf machines (Intel Xeon 6973P-C, 6975P-C, 8573C) | avant | 63 | 25 | 6200 sur 6200 | 3 |
| les neuf mêmes | réparé | 63 | 0 | 0 sur 6300 | 0 |
| sans AMX : sept machines | avant | 7 | 0 | 0 | 0 |
| les sept mêmes | réparé | 7 | 0 | 0 | 0 |

Dans un autre des 63 démarrages d'avant la réparation, ssh n'a jamais répondu, alors que la console montrait son invite de connexion ; rien n'a pu y être compté. C'est l'indicateur du processeur qui décide, pas le nom : l'un des Xeon 8573C n'annonçait pas AMX et n'a rien perdu.

Ce n'est pas la faute de notre seul noyau : dans le premier comptage, 8 démarrages sur 27 avec le noyau de Debian ont perdu une sortie, et 5 sur 27 avec le nôtre. Notre première explication, et la réparation qui en découlait, étaient fausses ; le comptage l'a montré.

## 6. Ce qui reste ouvert

| Quoi | Ce que nous savons |
|---|---|
| une vraie carte graphique | une seule carte virtuelle est prise en charge, celle que présentent QEMU et Bochs |
| l'image qui se déchire | la mémoire de la carte contient une image ; il n'y en a pas de deuxième vers laquelle basculer |
| plusieurs personnes sur un même écran | demande un écran de connexion qui donne l'écran à un utilisateur après l'autre |
| un seul bureau pour l'écran et pour l'accès à distance | ce sont aujourd'hui deux sessions |
| un serveur que l'on tue | sa dernière image reste à l'écran |
| un démarrage sans réseau | 2 sur 120 sur les machines de GitHub, tous deux sur la même ; cause inconnue |
| environ trois secondes sombres au démarrage | pendant que la console cède l'écran |
