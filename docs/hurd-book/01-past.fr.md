# 1. D'où il vient

État : complet.

## Le Hurd

La plupart des systèmes gardent les fichiers, le réseau, les processus et les permissions dans un seul programme, le noyau. Si une partie tombe, tout tombe, et seul l'administrateur peut y changer quelque chose.
Le Hurd sort ces tâches du noyau. Ce qui reste, GNU Mach, déplace des messages, de la mémoire et des fils d'exécution ; chacune des autres tâches est un programme ordinaire, appelé *serveur*.

Son idée la plus utile est le **translateur** (*translator*) : un serveur installé sur un nom du système de fichiers [3]. Qui ouvre `/servers/socket/2` parle au serveur TCP/IP,
`pfinet` [4]. Qui ouvre un dossier portant un translateur NFS parle à un ordinateur distant. Tout utilisateur peut poser un translateur sur un fichier qui lui appartient. Il n'y a rien à
« monter » au sens des autres systèmes, et aucune permission à demander.

Cette conception a eu des critiques honnêtes, y compris parmi ses propres développeurs. Walfield et Brinkmann ont décrit en 2007 comment l'architecture traite les noms, les ressources et la confiance, et
où elle est insuffisante [2]. Nous avons nous-mêmes rencontré l'un de ces endroits : quand la mémoire vient à manquer, on ne peut en tenir aucun serveur pour responsable, et tout le système s'écroule
(chapitre 3).

Debian entretient un portage du Hurd depuis de nombreuses années [1]. C'est grâce à lui que ce projet a été possible : la plupart des paquets de Debian existent pour le Hurd, dont un compilateur
pour Rust, et il y a maintenant aussi une version 64 bits. Ce qui n'existait pas, c'était un bureau fait des composants d'aujourd'hui.

## L'idée

Le plan de ce projet ([la vision](../VISION.v1.txt)) le dit en une ligne : *Incuber sur Linux. Construire sur GNU Hurd. Réutiliser l'écosystème open source.*

Trois de ses décisions ont donné leur forme à toute la suite :

1. **Linux d'abord, le Hurd comme but.** Le bureau a d'abord été mis au point dans un conteneur Linux, où une erreur coûte une seconde. C'est seulement ensuite qu'il a déménagé.
2. **Réutiliser avant de réinventer.** Pas de boîte à outils graphique maison, pas de serveur de son maison, pas de navigateur maison. Nous construisons ce qui manque en dessous.
3. **Le dessin par le processeur d'abord.** Une carte graphique demande un pilote que le Hurd n'a pas. Un bureau dessiné par logiciel peut exister dès aujourd'hui.

Le plan nomme aussi son plus grand risque : *« supposer qu'une bibliothèque portable de l'espace utilisateur fonctionne automatiquement sur le Hurd »*. C'était juste. Le chapitre 3 est la liste des endroits
où elle ne fonctionnait pas.

## Le premier jour

Tout ce que décrit le chapitre 3 a été vu en marche pour la première fois le 1er janvier 2027. C'est l'ordre qui est utile, car chaque étape ne pouvait être observée qu'à travers la précédente :

| Étape | Ce que l'on pouvait voir |
|---|---|
| Le bureau dans un conteneur Linux | l'image que le Hurd devait atteindre |
| epoll, timerfd, signalfd et eventfd sous forme de bibliothèque | les propres tests de Wayland, sur le Hurd |
| wlroots avec un écran en mémoire | une fenêtre de terminal, dans un fichier image |
| un pilote pour l'écran, le clavier et la souris de la machine | la même fenêtre, sur le moniteur |
| GTK pour Wayland, puis Soul Desktop | le bureau entier |
| un serveur de bureau à distance à côté de la machine, puis à l'intérieur | le bureau, depuis un autre endroit |
| un nœud VPN, un client NFS | la machine comme membre d'un réseau |
| un navigateur, le son, la fenêtre de Chromium venue de Linux | un bureau que l'on peut utiliser pendant une heure |

Le lendemain sont venues les voies qui permettent aux autres de le refaire (chapitre 4), et la question du chapitre 5 : comment ne pas recommencer tout cela pour chaque programme.

## Ce que nous nous dirions au départ

- **Obtenir d'abord la virtualisation matérielle.** Les tests de Wayland prenaient 90 minutes dans une machine émulée et 8 secondes avec KVM.
- **Le rendre visible d'abord.** Une fenêtre et une image de cette fenêtre règlent plus de questions qu'une journée de lecture.
- **Lancer le même test sur Linux.** Sinon, c'est le test que l'on débogue.
- **S'attendre à un seul piège profond par couche, pas à beaucoup de petits.** Les noms manquants ont pris quelques minutes. Un numéro d'erreur avec un bit de trop a pris plus de temps que tous les noms réunis.
