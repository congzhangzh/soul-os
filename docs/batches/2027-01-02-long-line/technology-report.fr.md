# Rapport technique : TCP sur une longue ligne, et un réveil sans fin

*Sixième lot du 2 janvier 2027. Le même lot [du côté de l'utilisateur](story.fr.md). Plus en profondeur : [le livre](../../hurd-book/README.fr.md), chapitre 6.*

## En résumé

| Problème | Cause | Changement | Avant → après | Sûr ? |
|---|---|---|---|---|
| presque rien ne passe par une longue ligne qui perd des paquets | le TCP de Linux 2.2 divise sa vitesse par deux à chaque perte | correctif 1 : il ne descend pas au-dessous de ce qui, selon les mesures, arrive | 3 Mo à 270 ms, 7 % de pertes : 169 → 2256 kbit/s | mesuré, ligne artificielle, trois passages |
| un silence de 3, 6, 12 secondes | aucun aller-retour n'est mesuré quand une connexion est acceptée ; l'attente double | correctifs 2 et 3 | 15 % de pertes dans chaque sens : 0 à 74 → 556 à 978 kbit/s | mesuré, 6 et 8 passages |
| à travers un VPN, tout cela redevient lent, et la machine entière est en retard | le périphérique de tunnel libère un paquet sans le verrou global | correctif 4 | une pause de 10 ms prenait jusqu'à 1279 ms → 44 ms | mesuré sur une vraie ligne, l'ancien à côté du nouveau |

Sur une vraie longue ligne, d'une machine virtuelle à un serveur lointain, avec environ 200 ms et 7 à 15 % des pings perdus, 1,5 Mo à travers un VPN : avant, un transfert sur quatre était complet en moins de 90 secondes (il en a pris 59,6) ; avec les quatre correctifs, 15 sur 15, en 7,9 à 18,4 secondes. Une machine Linux sur la même ligne : 4 à 9.

## 1. Ce que veut dire un paquet perdu

Voir [le chapitre 6 du livre](../../hurd-book/06-speed.fr.md) et [le README du réseau](../../../hurd/net/README.md) pour les trois premiers correctifs, avec tous les chiffres et la comparaison avec Linux.

## 2. Bon sur la ligne de test, mauvais sur la vraie

Avec les trois premiers correctifs, la ligne artificielle marchait bien à tous les taux de perte que nous avons essayés. Sur la vraie ligne, le premier transfert était bon, et un suivant ne se terminait jamais. Nous avons cherché le défaut pendant des heures dans notre propre code nouveau, et il n'y était pas. Trois pas nous en ont éloignés :

- Le même fichier vers l'ordinateur qui porte la machine virtuelle, sans la longue ligne : 0,07 seconde directement, 0,4 à travers le VPN. Ce n'était pas le chemin court.
- Un enregistrement au niveau de la carte réseau : après chaque silence de 2 à 12 secondes, tout un groupe de paquets partait d'un coup, sans aucune confirmation juste avant. Seule une minuterie pouvait avoir réveillé l'émetteur.
- Les valeurs à l'intérieur du serveur réseau, lues pendant qu'il tournait : la minuterie n'était pas longue, elle était **en retard**. Et un programme sans aucun rapport, qui voulait dormir 10 ms, dormait jusqu'à 1,36 seconde. La machine entière était en retard.

La ligne artificielle passait par la carte réseau, la vraie par le périphérique de tunnel du VPN. C'était la différence que nous n'avions pas vue.

## 3. Le réveil sans fin

pfinet protège son code TCP par un seul verrou global. Un endroit ne le prenait pas : quand un programme lit un paquet du périphérique de tunnel, le paquet est libéré, le socket émetteur retrouve de la place, et tous les fils d'exécution qui attendent de la place sont réveillés, avec `pthread_cond_broadcast`.

Sur le Hurd, la bibliothèque C réveille des fils d'exécution tant que la file de ceux qui attendent n'est pas vide. Partout ailleurs, celui qui réveille tient le verrou global ; un fil réveillé ne peut donc pas revenir avant que tous soient éveillés. Ici, il le pouvait : il regarde, ne trouve rien à faire, attend de nouveau, se retrouve dans la file, et le même appel le réveille encore. Un processeur tourne dans ce cercle, et toutes les minuteries de la machine arrivent en retard.

La réparation rend d'abord le verrou du périphérique, puis libère le paquet en tenant le verrou global. Le chemin d'émission prend d'abord le verrou global, puis celui du périphérique ; les deux ne sont donc jamais tenus dans l'ordre inverse.

## 4. Comment nous le savons

- Sans et avec le correctif 4, tour à tour sur la même machine et la même ligne, deux démarrages de chaque : sans lui, deux bons transferts après chaque démarrage, puis aucun complet (4 bons, puis 4 coupés sur 4) ; avec lui, 11 complets sur 11, et 4 sur 4 de plus dans un passage ultérieur.
- Le temps passé dans le serveur réseau pendant un transfert : 60 à 87 % d'un processeur sans le correctif 4, moins de 0,5 % avec lui.
- Le serveur réseau de Debian avec le seul correctif 4 : des pauses d'au plus 26 ms, mais un seul transfert sur cinq complet en moins de 25 à 30 secondes. Le correctif 4 met donc fin à l'immobilité, et les trois premiers rendent la ligne rapide. Il faut les deux.
- Une ligne courte, 400 secondes de nombreux petits transferts, huit à la fois : avec les correctifs 1 et 2, à côté de l'ancien serveur, 4 pauses de plus de 2,5 secondes contre 109, la plus longue de 3,1 contre 92 secondes. Avec les quatre, dans un passage à part : 34 165 transferts, aucun échec, une seule pause de 4,9 secondes. Dans ce dernier passage, l'ancien serveur ne tournait pas ; il n'y a donc pas de comparaison prise dans les mêmes minutes.

## 5. Non résolu, non connu

| Quoi | Ce que nous savons |
|---|---|
| pourquoi les premiers transferts après un démarrage sont bons | pas trouvé |
| une machine avec un seul processeur a-t-elle ce défaut avec des tunnels ? | il ne s'y est pas montré dans un court test ; rien n'est prouvé, ni dans un sens ni dans l'autre |
| un long passage | pas encore fait ; le disque tout prêt n'a donc pas ces correctifs |
| la boucle de la bibliothèque C | tout programme qui réveille sans tenir son verrou peut tomber dans le même piège ; pas modifiée |
| le noyau garde au plus 16 messages en attente pour le serveur réseau | quand plus de paquets arrivent à la fois, le surplus est jeté ; c'est la prochaine chose à regarder |
| IPv6 | le même code, pas testé |
