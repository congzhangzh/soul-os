# 3. Comment cela fonctionne

État : complet pour ce qui existe. Chaque section a les mêmes cinq parties : ce qui **manquait**, ce qui a été **fait**, le **piège** qui a coûté du temps, la **preuve**, et la **limite** où cela s'arrête.

```
 Soul Desktop  (dock, barre, fenêtres : Python, GTK 4, C)     soul-web (WebKitGTK)    la fenêtre de Chromium
        |                                                          |                  (tourne sur Linux, vient par waypipe)
 GTK 4.20 pour Wayland, gtk4-layer-shell --------------------------+
        |
 wlroots 0.20 ---- backend/hurd : l'écran, le clavier et la souris de la machine
        |     \--- headless : sans écran ; le serveur RDP le montre à une personne au loin, avec le son de PipeWire
        |
 Wayland 1.26
        |
 eventfds : epoll, timerfd, signalfd, eventfd     tinc (VPN) et le client NFS parlent à pfinet, le TCP/IP du Hurd
        |                                                          |
 la bibliothèque C de GNU, les serveurs du Hurd, GNU Mach ---------+
```

Ce qu'il a fallu, partie par partie :

| Partie | Lignes dans notre correctif ou notre source | Quel genre de travail |
|---|---|---|
| epoll, timerfd, signalfd, eventfd | 467, nouvelles | une bibliothèque |
| Wayland | 77 | de petites réparations |
| le serveur de la carte graphique, et le lanceur | 1278, nouvelles | un programme derrière `/dev/dri/card0`, et un autre qui transmet le clavier et la souris |
| libdrm | 357 | le chemin d'un programme à ce serveur |
| wlroots | 758, pour l'essentiel un seul nouveau fichier | un pilote pour l'écran, le clavier et la souris |
| GTK | 12 | un en-tête manquant |
| Soul Desktop | 71 | un socket, deux endroits propres à Linux, une façon de démarrer |
| serveur RDP (FreeRDP) | 278 en trois correctifs | des appels manquants, le son sur une ligne lente, une autre taille à la connexion |
| PipeWire, WirePlumber | 309, 44 | deux pièges profonds, beaucoup de petits |
| waypipe | 19 | un seul nombre faux |
| tinc | 294, pour l'essentiel de nouveaux fichiers | un périphérique de tunnel |
| client NFS | 1016 en trois correctifs, et un quatrième de deux lignes | TCP, un protocole de montage plus récent, des réparations |

Les lignes d'un correctif comprennent aussi son contexte. La somme est petite parce que la première ligne du tableau porte les autres.

## 3.1 La boucle d'événements

**Ce qui manquait.** Un bureau est un programme qui attend : une touche, une image, une heure, un message. Linux a pour cela quatre appels qui ramènent tout à un descripteur de fichier : `epoll` en attend
plusieurs à la fois [7], `timerfd` est une horloge [8], `signalfd` un signal [9], `eventfd` un compteur [10]. Wayland et presque tout ce qui est moderne au-dessus de lui sont écrits autour d'eux. Le Hurd a
`poll()` et des fils d'exécution.

**Ce qui a été fait.** [`hurd/eventfds`](../../hurd/eventfds). Chacun de ces descripteurs est un *socket de datagrammes connecté à lui-même*. Ce que l'on y écrit le rend lisible, pour chaque programme
qui le détient et à travers chacune de ses copies ; c'est exactement ce que font les objets du noyau sur Linux. Un fil d'exécution écrit pour toutes les minuteries, et un autre pour chaque signal utilisé. `epoll_wait` est
un `poll` sur l'ensemble. Les BSD ont eu le même besoin, et une bibliothèque pour cela, epoll-shim [11] ; la nôtre porte son nom, si bien que les programmes la trouvent comme ils le font là-bas.

**Le piège : `close()`.** Sur Linux, un descripteur fermé quitte de lui-même ses ensembles epoll. Une bibliothèque n'en apprend rien, et continuerait d'attendre un numéro qui appartiendra bientôt à
un autre fichier. Elle doit donc voir chaque `close()` du programme qui l'utilise. Les auteurs d'epoll-shim qualifient leur propre solution de « very ugly hacks » (bricolages très laids) [11] ; il n'y en a pas de jolie
hors du noyau ou de la bibliothèque C.

**Un deuxième piège : l'horloge au mur.** Une minuterie « dans 30 secondes » ne doit pas bouger quand quelqu'un règle l'heure ; une minuterie « à 8 heures » doit bouger, elle. Les deux sortes sont maintenant distinguées, et un test
change l'heure pour le vérifier.

**La preuve.** Les 148 cas de test de Wayland se terminent comme sur Linux, trois fois de suite. Notre propre test passe, et le même test passe avec les vrais appels de Linux (`make control`) : le test
lui-même est donc juste.

**La limite.** Pas d'epoll déclenché sur front (*edge-triggered*). Les minuteries sont aussi grossières que l'horloge du noyau : 10 ms, ou 1 ms avec le noyau du chapitre 6. La section 3.6 montre qui en souffre.

## 3.2 Wayland

**Ce qui manquait.** Un mot dans le fichier de construction, et un appel. Un serveur Wayland demande qui se trouve à l'autre bout d'un socket, pour décider à qui faire confiance. Linux répond par un numéro de processus et un numéro d'utilisateur. Le Hurd
n'a pas d'appel de ce genre que Wayland connaisse.

**Ce qui a été fait.** Le dossier du socket tient lieu de personne : seul son propriétaire peut y entrer. `XDG_RUNTIME_DIR` doit donc avoir le mode 700. C'est le verrou de la porte, et le seul.

**La limite.** On ne peut pas distinguer un programme d'un autre programme du même utilisateur.

## 3.3 L'écran, le clavier et la souris

**Ce qui manquait.** Linux donne accès à l'affichage par DRM et aux entrées par evdev et libinput. wlroots, la bibliothèque sur laquelle reposent beaucoup de bureaux Wayland [12], a des modules (*backends*) pour eux. Le Hurd n'a ni l'un ni l'autre.

**Ce qui a été fait.** Trois pièces, dans [`hurd/screen`](../../hurd/screen/README.md) et dans nos correctifs pour libdrm et wlroots :

- *Un serveur pour la carte.* `hurd-drm` est un translateur (*translator*), un programme derrière un fichier. Le fichier est `/dev/dri/card0`, comme sur Linux, et son propriétaire et son mode décident qui peut avoir l'écran. Seul ce serveur touche à la carte. Les images
  d'un programme se trouvent dans de la mémoire ordinaire que le serveur a créée pour ce seul programme ; le serveur les copie vers la carte. Un bureau n'a donc besoin d'aucun droit qu'un utilisateur ordinaire n'aurait pas, et il ne peut pas lire l'image d'un autre.
- *libdrm.* Les programmes utilisent la même bibliothèque que sur Linux. L'`ioctl()` propre au Hurd ne peut pas transporter les requêtes de DRM, car il décrit les arguments dans le numéro de la requête et n'a pas de place pour des structures qui contiennent des pointeurs vers des tableaux. Notre
  libdrm envoie chaque requête sous la forme d'un seul appel distant, suivi de la structure et de ses tableaux.
- *Un module pour wlroots*, `backend/hurd`. Il dessine à travers libdrm et indique au serveur quels rectangles ont changé. C'est important, car chaque image est copiée : une image entière de 1280 sur 800 prend 13 ms, un rectangle de 200 sur 40, un
  dixième de milliseconde.

*Le clavier et la souris.* La console du Hurd les offre sous la forme des fichiers `/dev/cons/kbd` et `/dev/cons/mouse`, et c'est l'idée du translateur sous son meilleur jour : un programme prête ses périphériques à un autre au moyen de noms. Ils appartiennent à root ; un
petit lanceur, `soul-seat`, les ouvre donc, devient l'utilisateur et lance le bureau avec les fichiers ouverts. Tant qu'un programme tient le clavier, la console laisse l'écran tranquille, et quand il est refermé, le texte revient.

*La souris dans une machine virtuelle.* Le port propre à QEMU (vmmouse) donne la position exacte et la molette. Une simple souris PS/2 se décalerait par rapport au pointeur extérieur. Seul root peut lire ce port ; c'est donc le lanceur qui le fait et qui transmet les données par un tube.

**Les pièges.**

- La console du Hurd 0.9 remet un événement de souris *de moins* que le lecteur n'a de place. Un lecteur qui en demande un n'en reçoit aucun, et attend pour toujours. Nous en demandons 17.
- La même console compte chaque ouverture du clavier, mais seulement la dernière fermeture. Avec deux lecteurs, le texte ne revient jamais. Il n'y en a donc qu'un.
- Lors d'un fork, Mach donne à une projection partagée plus petite que son objet mémoire une copie à elle, y compris dans le parent. Après que le bureau avait lancé son premier programme, le serveur ne voyait plus aucune nouvelle image. Notre libdrm marque ces projections comme
  non héritées avant chaque fork.

**Comment c'était avant.** La première version n'avait pas de serveur : le bureau lui-même projetait la mémoire de la carte depuis `/dev/mem` et réglait la taille par deux ports d'entrée-sortie. C'était vite écrit et cela marchait bien, mais seul root peut le faire, et alors tout le bureau est root.

**La limite.** Une seule carte, celle que présentent QEMU et Bochs (PCI 1234:1111). Une seule image dans la mémoire de la carte, si bien qu'une image rapide peut se déchirer. Si le serveur lui-même est tué, sa dernière image reste.

## 3.4 GTK et Soul Desktop

**Ce qui manquait.** Debian construit GTK pour le Hurd avec X11 seulement.

**Ce qui a été fait.** GTK construit pour Wayland, avec un seul en-tête. Dans Soul lui-même, 16 lignes changées : à la fin, Python supprime le fichier d'un socket en demandant son chemin au socket, et le Hurd ne le dit pas ;
deux appels du cœur en C n'existent que sur Linux ; et `soul hurd` le démarre sur l'écran même de la machine.

**À remarquer.** Un bureau complet a demandé un correctif de 71 lignes, dont 16 seulement sont des changements. Le serveur de son écran, bien plus bas, en compte plus de mille. C'est la règle de ce livre à l'œuvre : le changement avait déjà été fait plus bas.

## 3.5 Un bureau pour quelqu'un au loin

**Premier pas, de l'extérieur.** Un conteneur à côté de QEMU montre l'écran de la machine par RDP ([`hurd/door`](../../hurd/door)). Le serveur n'est pas modifié du tout : une visionneuse VNC dessine l'image de QEMU sur
un écran X qui n'existe qu'en mémoire, et le serveur partage cet écran X, touches et souris comprises. Cela fonctionne pour tout ce qui sait dessiner une fenêtre. Mais c'est une caméra devant un moniteur : la taille
est celle du moniteur, et il n'y a pas de son.

**Deuxième pas, le vrai.** Le serveur tourne dans le Hurd et partage un Soul qui n'a pas de moniteur ([`hurd/rdp`](../../hurd/rdp)). Il a fallu :

- un remplaçant pour `memfd_create` [13], qui donne de la mémoire sans nom que deux programmes peuvent partager : ici, un objet de mémoire partagée dont le nom est aussitôt retiré ;
- quelques définitions que le Hurd écrit autrement, et ses propres numéros pour les appels aux périphériques ;
- un son qui peut être absent, pour pouvoir essayer le serveur avant que PipeWire ne tourne.

L'image passe par le canal graphique de RDP [14] ; avec le client du kit, elle peut être en AV1, ce qui est un ajout du kit.

**La preuve.** La connexion, la saisie, un mauvais mot de passe refusé, un serveur tué qui revient pendant que le bureau continue de vivre.

**La limite.** Un seul utilisateur. Ce bureau et celui de l'écran même de la machine sont deux bureaux. Tout est dessiné *et* compressé par un seul processeur.

## 3.6 Le son

**Ce qui manquait.** Des noms et des en-têtes, comme partout. PipeWire fait circuler le son et la vidéo entre les programmes sous la forme d'un graphe [15] ; WirePlumber décide qui est relié à qui.

**Deux pièges** ont coûté plus que tout le reste réuni. Tous deux attendent quiconque porte des programmes sur le Hurd :

- **Les numéros d'erreur y sont grands.** Sur Linux, `EBUSY` vaut 16. Sur le Hurd, chaque erreur vaut 0x40000000 plus un petit nombre, parce que les erreurs et les codes propres à Mach partagent un même espace. PipeWire
  marque « la réponse viendra plus tard » avec *ce même bit* dans le même entier. Le « occupé » inoffensif d'un pilote ressemblait donc à une promesse, et tout le graphe attendait une réponse que personne ne devait.
- **Le processus 1 est son propre parent.** Sur Linux, le parent du processus 1 est 0. WirePlumber remonte de parent en parent jusqu'à rencontrer 0. Ici, il ne le rencontrait jamais. Il notait chaque pas ; il a pris toute la mémoire en
  moins d'une minute et emporté le système avec lui.

Aucun des deux n'est une faute du Hurd, et aucun n'est tout à fait une faute du programme. POSIX ne promet ni de petits numéros d'erreur, ni un parent 0. Linux les a simplement toujours eus.

**La preuve.** Les 50 tests de PipeWire. 144 000 trames envoyées, 144 000 revenues, aucune différente. Le même chemin transporte le son par RDP.

**La limite.** Avec le noyau de Debian, des blocs de 1024 trames (21 ms) ou plus : avec 512, l'horloge de 10 ms réveille le graphe trop tard, et l'enregistrement est détruit. Avec le noyau du chapitre 6, 512 et 256 sont corrects. Pas de matériel audio.

*Un test qui ne voyait rien :* nos premiers tests de petits blocs fixaient la taille dans la configuration de PipeWire et s'y fiaient. Mais le lecteur demande de lui-même 100 ms, et les blocs faisaient 2048 trames, quoi que dise la configuration. Seule une taille imposée
teste vraiment les petits blocs. Les résultats ci-dessus viennent de tailles imposées.

## 3.7 Les navigateurs

**Sur le Hurd lui-même.** Le WebKitGTK de Debian réclamait sept fonctions X11 qu'un GTK sans X11 n'a pas ; une petite bibliothèque, chargée avant lui, les fournit. Ensuite, chaque page après la première n'était qu'une seule couleur unie.
L'écran d'une machine virtuelle dit qu'il fait 0 mm de large. WebKit divisait par ce nombre, le zoom devenait « not a number » (pas un nombre), et avec lui toutes les longueurs de la page. Le bac à sable de WebKit est fait de composants de Linux et n'existe pas sur le Hurd.

**Chromium** n'est pas porté. Sa construction s'arrête sur « please add support for your platform », ses processus se parlent par des appels de Linux, et son bac à sable repose sur seccomp et les espaces de noms. Il tourne donc sur une machine Linux,
et waypipe [16] apporte sa fenêtre par ssh. waypipe demande au système combien de morceaux une seule écriture peut avoir. Le Hurd répond -1, ce qui veut dire « pas de limite » dans POSIX. waypipe prenait -1 pour le nombre et n'écrivait rien, pour toujours.
Tout le correctif tient là.

## 3.8 Le réseau

**Un nœud VPN.** tinc [17] a besoin d'un périphérique de tunnel. `pfinet` sait en créer un et l'offrir sous le nom `/dev/tun0` ; le correctif le demande. pfinet donne à l'interface un masque de réseau /32, et Debian n'a pas de programme `route` pour le
Hurd ; il y en a donc un petit (`hurd-route.c`).

**Les fichiers d'un serveur Linux.** Le client NFS propre au Hurd parlait UDP, que Linux a désactivé. Il parle maintenant TCP, et la version 3 du protocole de montage.

**Un défaut que Linux avait caché.** Avec un deuxième serveur, unfs3 [18], chaque fichier avait un type, un propriétaire et une taille faux. Dans NFS 3, l'identifiant d'un fichier (*file handle*) peut avoir n'importe quelle longueur jusqu'à 64 octets [19], et sur la ligne, toutes les données sont complétées à un
multiple de quatre [20]. Le client divisait la longueur par quatre et arrondissait *vers le bas*. Les identifiants de Linux sont divisibles par quatre, et personne ne l'avait donc vu. Ceux d'unfs3 ne le sont pas, et tout ce qui suivait l'identifiant était lu avec un mot de décalage. La
réparation tient en deux lignes. *Un test contre un seul serveur teste ce serveur.*

**Le piège en dessous de tout cela.** Un port de Mach contient 16 messages. Chaque paquet qui arrive en est un. Une rafale de plus de 16 en perd quelques-uns, et un téléchargement TCP reste alors immobile pendant une à trois secondes. Le client NFS garde une petite fenêtre
pour s'en accommoder. La vraie réparation a sa place dans le chemin réseau du Hurd, et tous les téléchargements sur le Hurd y gagneraient.

**Un piège dans le réseau virtuel.** QEMU peut transmettre à la machine un port de l'ordinateur [21]. La machine voit alors l'adresse *propre* de l'appelant. Dès que le Hurd avait rejoint un VPN, il connaissait un autre chemin vers
cette adresse, répondait par là, et la réponse se perdait. Seuls les appelants venus du VPN étaient coupés, ce qui faisait croire que la faute venait d'eux. Un petit relais sur l'ordinateur, grâce auquel tous les appels viennent de là, y met fin.

**La limite.** Pas de `mmap` par NFS : aucune bibliothèque partagée ne peut être chargée de là, et git ne peut pas y travailler.

## 3.9 Une commande qui ne dit rien

**Ce que l'on a vu.** Après 5 des 120 démarrages sur les machines de GitHub, le bureau à distance manquait. Sur notre propre ordinateur : jamais, en plus de cent démarrages. Le script de démarrage avait demandé le numéro du groupe d'un utilisateur, `$(id -g soul)`, et avait reçu
une réponse vide. Aucun message d'erreur, et le code de sortie disait que tout allait bien. Pendant quelques secondes, toutes les questions de ce genre posées par le script restaient sans réponse, puis tout rentrait dans l'ordre.

**Deux fausses pistes.** Nous avons d'abord accusé le programme interrogé, et fait chercher la réponse par le shell lui-même. Le comptage suivant, 120 démarrages, a montré le même défaut. Nous avons ensuite regardé le signal qui dit à un shell « votre enfant a terminé » :
détruit-il une lecture en cours ? Un test a répondu non, 1200 fois. Le test était trop poli. Son gestionnaire de signal ne faisait rien, et un vrai fait quelque chose.

**La cause** est une boîte trop petite. Un processeur a des registres pour les grands nombres, et ils grandissent à chaque génération. Avec les registres matriciels des nouveaux processeurs Intel (AMX), ils atteignent 11 Kio pour chaque programme. Le noyau du Hurd remet les
registres d'un programme dans un message qui a de la place pour 1024 nombres, soit 4 Kio. Sur ces processeurs, la requête échoue donc toujours. La bibliothèque C la fait avant chaque gestionnaire de signal, pour tout remettre en place ensuite. Quand elle échoue, la bibliothèque ne dit rien et prend
l'ancien jeu de 1987, sans les grands registres. Après le gestionnaire, le programme continue avec ce que celui-ci y a laissé.

La plupart du temps, personne ne le remarque. Mais la bibliothèque C garde dans un tel registre une partie de chaque requête à un serveur. Bash lance une commande après l'autre ; le signal de fin de la première arrive pendant qu'il attend la sortie de la deuxième. La
bibliothèque répète la requête interrompue, avec n'importe quoi dedans. Le serveur refuse. Et bash prend toute erreur à cet endroit pour « aucune sortie ».

**La réparation** tient en une ligne dans le noyau : les registres matriciels restent éteints. Rien sur le Hurd ne les utilise, et les programmes demandent avant de s'en servir.

**La preuve.** Nous ne possédons aucun processeur de ce genre. Nous avons donc construit un noyau qui *prétend* seulement avoir 11 Kio de registres : 100 lectures sur 100 avec un signal étaient perdues, et le gestionnaire avait changé les registres 20 fois sur 20. Le même noyau avec la
réparation : aucune, et aucune. De l'autre côté, 153 démarrages sur les machines de GitHub : 13 sur 54 ont perdu une sortie sur les processeurs avec AMX, aucun sur 99 avec les autres, dont un Intel sans AMX. C'était pareil avec le noyau même de Debian.
Puis les deux noyaux sur neuf des machines de GitHub avec AMX, 63 démarrages chacun : avant la réparation, 25 ont perdu une sortie ; avec elle, aucun.

**Ce que cela enseigne.** Devant un défaut que seuls certains ordinateurs montrent, on ne peut pas parler d'une affaire de minutage avant d'avoir comparé les ordinateurs. Et un test doit faire ce que font les vrais programmes.

## 3.10 Ce qui n'a pas marché

- **Le noyau pour plusieurs processeurs** s'est arrêté une fois pendant une compilation parallèle (`vm_page_seg_free_to_buddy: Assertion failed`), et il a fallu réparer le disque à la main. Nous ne l'utilisons que sur une machine que l'on peut perdre.
  Une deuxième fois, avec six compilateurs au travail, deux d'entre eux ont été tués par des erreurs qui n'avaient pas de sens dans un compilateur qui marche bien ailleurs (une instruction illégale au premier octet d'une fonction), et deux minutes plus tard, la
  machine était figée : aucun message, les huit processeurs endormis, plus personne pour les réveiller. La cause n'est pas connue. L'état est conservé pour qui voudra la chercher.
- **Une mémoire pleine fait tomber tout le système.** Le pagineur a perdu des données, et le processus du système de fichiers est mort. Il n'y a pas de limite pour un programme seul.
- **L'image vue de l'extérieur** est d'abord sortie blanche. L'ordre dans lequel trois programmes démarrent à l'intérieur d'un conteneur était faux ; chacun, pris à part, était sain.
