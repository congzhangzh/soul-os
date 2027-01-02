# 6. La vitesse

État : à moitié. L'horloge, ainsi que la création et la suppression de fichiers, sont réparées et testées sur des machines de test. La lecture à travers le serveur de fichiers et l'usage de plusieurs processeurs sont ouverts.

Le but est simple à dire : **le bureau doit donner la même impression de rapidité que macOS.** macOS est la comparaison équitable, parce qu'il a poussé sur la même racine. Son noyau est fondé sur Mach 3.0, comme le sont les ancêtres de GNU Mach. Mais Apple réunit Mach avec
le système de fichiers, le réseau et tout le reste dans un seul espace d'adressage du noyau [33]. Le Hurd les garde séparés. Là où macOS fait un appel, le Hurd envoie un message. Certains chiffres peuvent donc devenir égaux, et d'autres non.

## Un test, trois systèmes

[`osbench.c`](../../hurd/speed/osbench.c) mesure ce que coûte le *système*. En microsecondes, médiane de sept tours :

| | Hurd avant | Hurd après | Linux | macOS | Après / macOS |
|---|---|---|---|---|---|
| 1000 pas de calcul | 3,1 | 3,1 | 3,1 | 4,4 | 0,7 |
| copier 1 Mo en mémoire | 9,8 | 9,8 | 10,0 | 19,6 | 0,5 |
| **demander l'heure** | 6,7 | **0,20** | 0,02 | 0,01 | 15 |
| lire 1 octet d'un fichier en mémoire | 3,5 | 3,4 | 1,8 | 0,31 | 11 |
| lire 64 Ko d'un fichier en mémoire | 13 | 13 | 2,7 | 1,5 | 9 |
| stat | 6,7 | 6,4 | 0,8 | 0,5 | 13 |
| ouvrir et fermer un fichier | 5,6 | 5,5 | 2,0 | 4,3 | 1,3 |
| **créer et supprimer un fichier** | 421 | **25**, avec un journal : pas encore sur les nouveaux disques | 37 | 29 | 0,9 |
| **un octet à travers un tube** | 22 | **3,6** | 0,8 | 0,4 | 9 |
| **poll, rien à lire** | 25 | **3,6** | 0,4 | 5,6 | 0,6 |
| **un octet vers un autre programme, et retour** | 44 | **8,3** | 5,5 | 3,3 | 2,6 |
| **créer et terminer un fil d'exécution** | 19 | **7,3** | 23 | 14 | 0,5 |
| fork et attendre | 168 | 112 | 137 | 272 | 0,4 |
| lancer un programme et attendre | 617 | 484 | 486 | 957 | 0,5 |
| **dormir 1 ms** | 20 000 | **2 000** | 1 053 | 1 513 | 1,3 |

*Les conditions, qui comptent :* le Hurd est une machine virtuelle avec un processeur et KVM, sur le même ordinateur que la colonne Linux. macOS tourne sur un autre ordinateur, plus récent, directement sur le matériel. La dernière colonne
compare donc deux systèmes entiers tels qu'une personne les rencontre, et non deux noyaux à armes égales. Les temps inférieurs à 0,1 sont à la limite de ce que le test peut voir. « Avant » et « après » sont les médianes de trois passages de la même source du noyau, construite avec les mêmes
options, sans et avec les deux changements décrits plus bas. Ceux-ci n'ont rien changé à la création et à la suppression d'un fichier (412) ; les 25 viennent du journal, décrit après eux, et `stat` et la lecture de 1 octet valent alors 9,6 et 5,3 au lieu des
chiffres du tableau.

## Ce que nous croyions d'abord, et ce qui était vrai

La première version de ce chapitre disait : *les messages coûtent 5 à 10 microsecondes chacun, un tube en fait deux, un programme qui répond en fait quatre.* Cela sonnait juste, parce qu'un micro-noyau envoie des messages et que tout le monde sait que c'est son prix.
C'était faux, et une mesure de plus l'a montré. Un simple message vers le noyau, aller et retour, prend **0,2 microseconde**.

Les 6,5 autres passaient à lire une horloge. Pour connaître l'heure *entre* deux tops, le noyau lisait une puce d'horloge, le HPET. Dans une machine virtuelle, cette puce n'existe pas : chaque regard arrête la machine, réveille le programme qui joue le rôle de la
puce, puis relance la machine. Et presque tout le monde demande l'heure. Les tubes du Hurd la notent à chaque lecture et à chaque écriture. `poll` et la création d'un fil d'exécution aussi. Un octet à travers un tube la payait plus d'une fois.

*Leçon :* la chose la plus lente du tableau n'était dans aucune des lignes qui semblaient lentes. Une explication connue est la meilleure cachette pour un défaut.

## L'horloge : deux changements

**1. Mille tops par seconde au lieu de cent.** Une pause commence quelque part entre deux tops et se termine au deuxième qui suit. Avec 100 tops, cela fait 20 ms pour un souhait de 1 ms ; sur un bureau chargé, nous en avons vu 47. Avec 1000 tops, cela fait 2. Chaque animation,
chaque curseur et chaque tampon de son attend ce top. Quelques autres endroits s'étaient fiés sans le dire au nombre 100 : les pilotes Linux à l'intérieur du noyau, et la mesure d'une autre horloge au démarrage. La puce d'horloge ne peut pas diviser pour tomber exactement sur 1 ms ; le noyau compte donc maintenant
la vraie longueur d'un top, sans quoi l'horloge avancerait de 13 secondes par jour.

**2. L'heure d'après le compteur du processeur.** Chaque processeur compte ses cycles, et lire ce compteur prend quelques nanosecondes et ne quitte jamais la machine virtuelle. Le noyau mesure au démarrage à quelle vitesse il compte, et chaque top le fait repartir de zéro, si bien qu'une
erreur ne peut pas grandir. Avec plusieurs processeurs, il n'est utilisé que si le processeur promet que le compteur ne change jamais d'allure ; sinon, la puce reste en service.

**Ce que cela ne change pas :** le travail à l'intérieur d'un programme, et les fichiers.

**Ce que cela apporte au son.** PipeWire avait besoin de blocs de 1024 trames, 21 ms. Avec 512 et 256, l'ancien noyau détruisait le son ; avec le nouveau, chaque échantillon des deux est revenu (avec 256, quelqu'un a été en retard une à trois fois, sans perte). À 128
trames, 3 ms, un des deux passages était correct.

**Ce que cela coûte.** Un Hurd au repos prend maintenant de 0,9 à 1,0 % d'un processeur de l'ordinateur qui le porte ; avant, 0,5 %. Vue de l'intérieur d'une machine occupée, la perte est plus petite que le bruit de mesure.

**L'horloge est-elle encore juste ?** Elle perd 0,8 millionième par rapport à l'ordinateur qui la porte ; avant, 15. Sur une machine occupée qui n'obtenait qu'un demi-processeur, 0,4 ; l'ancienne se trompait de 308. Elle n'a jamais reculé en 100 millions de lectures. Une machine mise en pause
garde un retard égal à la longueur de la pause, comme avant.

**Tout le reste marche-t-il encore ?** Les 148 cas de Wayland, trois fois ; les 50 de PipeWire ; les 76 de notre bibliothèque d'événements : les mêmes résultats sur l'ancien et sur le nouveau noyau.

**Les limites.** Avec plusieurs processeurs, le compteur demande une machine virtuelle réglée pour montrer que son allure ne change jamais ; sans cela, seul le premier changement agit. Ni l'un ni l'autre n'a été essayé sur un véritable ordinateur. Les correctifs et la recette sont dans
[`hurd/speed`](../../hurd/speed).

## Les fichiers : un journal

*État : à moitié. Ce qui suit a été mesuré et est juste, mais avec un journal, un nouveau système peut se figer à son premier démarrage. Les scripts de démarrage ne créent pas de journal tant que cela n'est pas réparé ([le décompte](../../hurd/speed/README.md)).*

Créer et supprimer un fichier prenait 421 microsecondes, et il en faut 29 à macOS. Ce temps était celui du disque. Chaque changement d'un dossier était écrit aussitôt, et le changement suivant du même dossier attendait que le disque l'ait reçu. Sur un dossier qui vit en mémoire, les
mêmes opérations en prennent 3 à 8.

Un **journal** met fin à l'attente. Le système note d'abord, en un seul endroit, ce qu'il s'apprête à changer ; les dossiers eux-mêmes peuvent donc être écrits plus tard, dans n'importe quel ordre. Le serveur de fichiers que Debian livre pour le Hurd sait déjà le faire. Il faut seulement
l'activer, d'une commande, sur un disque qui n'est pas en service : `tune2fs -j`.

| Microsecondes | Sans journal | Avec |
|---|---|---|
| créer | 207 | 7,9 |
| supprimer | 204 | 7,3 |
| renommer | 212 | 8,9 |
| créer un dossier | 493 | 214 |
| supprimer un dossier | 727 | 37 |
| stat | 6,4 | 9,6 |
| lire 1 octet | 3,6 | 5,3 |

**Plus important que la vitesse : un arrêt brutal.** Nous avons tué la machine, comme le ferait une coupure de courant, et examiné le disque avec la réparation qui tourne à chaque démarrage.

- *Sans journal*, le disque avait souvent besoin d'une personne : le démarrage s'arrête sur une question, et qui se trouve au loin a perdu la machine. En quatre tours de travaux différents, cela est arrivé trois fois ; les tours précédents n'étaient pas tous pareils non plus.
- *Avec un journal*, il s'est réparé tout seul les deux fois où nous avons essayé. Une machine entière avec deux disques de ce genre, tuée en plein travail, est revenue d'elle-même jusqu'à la connexion.
- *Les fichiers enregistrés avec soin* (`fsync`, puis un renommage) n'ont jamais été perdus, avec ou sans.
- *Un piège qui reste :* un nouveau fichier des dernières secondes, écrit sans `fsync`, est là après l'arrêt, a le bon nom et la bonne longueur, et ne contient que des zéros. Sans journal, il a simplement disparu. Un fichier qui est là n'est donc pas encore un fichier enregistré : un programme soigneux doit appeler `fsync`.

Ce sont quelques cas, essayés chacun une ou deux fois. Ils disent ce qui peut arriver, pas à quelle fréquence.

**Pourquoi les nouveaux disques ne l'ont pas encore.** Avec un journal, un nouveau système peut se figer à son premier démarrage : 10 sur 57 l'ont fait avec le noyau de Debian, 46 sur 65 avec le nôtre, dont l'horloge plus fine rend la chose bien plus fréquente. Sans journal, aucun sur 254. Le journal avait été bien testé et avait
réussi quelques premiers démarrages, par chance ; une machine vierge chez GitHub a montré le défaut avant qu'une version ne l'emporte. Deux parties du serveur de fichiers s'attendent l'une l'autre ; une réparation est en cours de test. D'ici là, la voie 1 crée son disque sans journal, et créer un fichier coûte ce que cela a toujours coûté.

**Le prix** est de 3 microsecondes pour chaque question sur un fichier, et de 2 pour chaque petite lecture.

**Ce qui marche encore avec lui :** les mêmes tests qu'avant, sur un disque avec journal et avec le serveur de fichiers de Debian : 76 sur 76 pour les appels d'événements, les 148 cas de Wayland avec le même résultat que sans, et 50 sur 50 pour PipeWire.

**L'autre voie** est un correctif pour les disques sans journal. Il écrit lui aussi les dossiers plus tard, mais toujours avant les entrées de fichiers qui dépendent d'eux : 16,5 microsecondes pour créer et supprimer. Au milieu d'un gros travail, son disque avait encore besoin d'une personne ; le
journal sera donc le meilleur conseil, une fois qu'il sera sûr. Une première forme de ce correctif oubliait l'ordre. Elle était tout aussi rapide, et après un arrêt brutal, 49 fichiers enregistrés sur 50 étaient abîmés. *Leçon :* un test de vitesse seul l'aurait déclarée terminée.

## Chaque message un peu plus rapide

Se renseigner sur un fichier demande quatre messages : deux questions du programme au serveur de fichiers, et deux réponses. Nous avons regardé 3000 fois où se trouve le processeur pendant la moins chère de ces questions. Environ un tiers du temps passait dans les registres qui servent à
calculer avec des nombres à virgule. Quand le noyau passait d'un fil d'exécution à un autre, il y laissait l'ancien contenu, et la première instruction qui les utilisait s'arrêtait sur une exception, pour qu'on les échange à ce moment-là. C'était malin
quand peu de programmes calculaient. Aujourd'hui, la bibliothèque C copie la mémoire avec ces registres, et presque chaque fil d'exécution passait donc par cette exception, à chaque fois.

Le correctif les échange au moment même du passage. Linux a fait le même pas il y a des années.

| Microsecondes | Avant | Après |
|---|---|---|
| stat | 6,55 | 5,27 |
| lire 1 octet | 3,36 | 3,02 |
| un octet à travers un tube | 3,68 | 2,97 |
| un octet vers un autre programme, et retour | 8,40 | 6,69 |
| lancer un programme et attendre | 483 | 457 |

**Comment savons-nous que les registres sont toujours justes ?** Ici, une erreur ne provoquerait pas de plantage ; elle donnerait un jour un nombre faux dans le calcul de quelqu'un. Un test fait donc tenir à douze fils d'exécution leurs propres valeurs dans tous ces registres, et les compare
après que les autres ont tourné : 688 800 vérifications sur un processeur et 1 466 400 sur quatre, aucune fausse. Et parce qu'un test qui ne trouve rien ne prouve rien (section 3.6), nous avons cassé le noyau exprès, un registre dans un changement sur 3000 :
le test l'a trouvé 117 fois sur 540 000.

**Ce que cela ne fait pas :** cela n'amène pas `stat` près de macOS, à qui il faut 0,5. Pour cela, c'est la question elle-même qui doit demander moins de messages. Le correctif n'est encore dans aucune version publiée.

## Une image sur une longue ligne

État de cette section : réparé, testé sur une ligne artificielle et sur une vraie. Il manque : un long passage, une machine à un seul processeur sur la vraie ligne, et un disque tout prêt qui l'emporte.

Un bureau à distance depuis un autre continent était lent d'une manière qu'aucun ordinateur plus rapide ne guérirait. Les programmes réseau du Hurd utilisent tous un même serveur, `pfinet`, et son TCP vient de Linux 2.2.12 [35]. TCP doit deviner combien une ligne peut
porter. Ce code le devine d'après les paquets perdus : un paquet perdu, donc la ligne est pleine, donc envoyer deux fois moins. Dans un câble, c'est presque toujours juste. Sur une ligne de 270 millisecondes qui perd par hasard quelques paquets sur cent, c'est presque
toujours faux, et l'émetteur ne se remet jamais avant la perte suivante.

Ce n'est pas un défaut du seul Hurd. Sur la même ligne, Linux avec ses anciennes méthodes est tout aussi lent. Ce qui y rend Linux rapide, c'est BBR, de Google : « une perte de paquets n'équivaut pas à une congestion », mesurons donc plutôt ce qui arrive [36].

Le premier correctif apporte à pfinet une petite forme de cette idée. Sur les longues lignes, il compte combien de paquets arrivent à chaque aller-retour et ne descend pas au-dessous de ce nombre, quoi qu'il se perde.

| 270 ms, 7 paquets perdus sur 100 | Avant | Après | Linux avec BBR |
|---|---|---|---|
| une image de 150 Ko, celle du milieu sur 20 | 7,0 s | 1,1 s | 1,0 s |
| un long transfert | 169 kbit/s | 2256 kbit/s | 5300 kbit/s |

**Le silence après la perte.** La vitesse n'était que la moitié de l'affaire. Certains transferts s'arrêtaient pendant de longues secondes, puis reprenaient comme si de rien n'était. Quand un paquet est perdu, TCP attend un moment et l'envoie de nouveau ; la durée de cette attente découle de l'aller-retour
qu'il a mesuré. L'ancien code ne mesurait rien au moment où une connexion était acceptée ; il commençait donc par 3 secondes prudentes, et doublait après chaque échec : 6, 12, 24. Et quand le paquet renvoyé se perdait lui aussi, il essayait avec un seul paquet et doublait
encore. Deux correctifs plus petits réparent les deux : l'un mesure dès le premier paquet, l'autre envoie quelques paquets au lieu d'un et garde sa patience pour une ligne vraiment encombrée.

**Le test qui a changé le correctif.** Un émetteur qui ignore les pertes peut faire du mal : quand une ligne est vraiment pleine, continuer à pousser aggrave les choses pour tout le monde. Le même test a donc tourné sur une ligne étroite, sans aucune perte due au hasard. La première version y était *plus lente*
que l'ancien code, 1016 contre 1332 kbit/s, parce qu'elle gardait trop de paquets en route. Maintenant, elle envoie le double de ce qui arrive seulement tant que cela rapporte davantage, et une fois et demie ensuite ; et quand plus d'un paquet sur cinq se perd, rien en plus.
Avec les trois correctifs, elle obtient de 1526 à 1742. À côté d'un ancien émetteur sur la même ligne, elle prend encore plus que sa moitié, comme le fait BBR.

*Leçon :* la ligne qui nous a fait chercher n'est pas celle qui a trouvé l'erreur.

**Bon sur la ligne de test, mauvais sur la vraie.** Puis est venue la vraie ligne : une machine virtuelle, un serveur lointain, 200 millisecondes, et un VPN entre les deux. Les premiers fichiers sont bien passés, puis plus aucun. Le défaut n'était pas dans le nouveau code. Quand le programme du VPN
prend un paquet dans le tunnel, `pfinet` libère le paquet et réveille tous ceux qui attendent de la place. Il le faisait sans le verrou qui garde son TCP. Un fil d'exécution réveillé regardait, ne trouvait rien à faire et se recouchait, et le même appel le réveillait encore, sans fin. Un
processeur était occupé à cela, et la machine entière était en retard : une pause de 10 millisecondes prenait jusqu'à 1,3 seconde. L'ancien code a les mêmes lignes. La réparation tient en quelques lignes : prendre le verrou.

| 1,5 Mo sur la vraie ligne | Complets |
|---|---|
| le `pfinet` de Debian | 1 sur 4 en moins de 90 secondes |
| avec le verrou seulement | 1 sur 5 en moins de 25 à 30 secondes ; plus aucune pause en retard |
| avec les trois correctifs de TCP seulement, après chacun des deux démarrages | 2 bons, puis 2 coupés |
| avec les quatre | 15 sur 15, en 8 à 18 secondes |
| une machine Linux sur la même ligne | tous, en 4 à 9 secondes |

On ne sait pas pourquoi les premiers fichiers sont passés.

*Leçon :* la ligne de test passait par la carte réseau, la vraie par le tunnel. Un test qui laisse de côté une partie du chemin ne dit rien de cette partie.

## Le plan, selon ce qu'une personne remarquerait

| | Quoi | État |
|---|---|---|
| 1 | l'horloge | fait, sur une machine de test |
| 2 | demander l'heure | fait par le même travail. Descendre sous 0,20 demanderait une page que les programmes peuvent lire sans rien demander ; personne ne le sentirait |
| 3 | les tubes, les sockets locaux, poll | cinq fois plus rapides, sans y toucher |
| 4 | créer des fichiers | un journal le fait, mais avec lui les nouveaux systèmes peuvent se figer ; retiré jusqu'à ce que la réparation soit testée |
| 5 | se renseigner sur des fichiers, lire de petits morceaux | à l'étude : 13 et 11 fois macOS, et un journal s'y ajoute. Chaque message est 10 à 20 % plus rapide avec un correctif. Ensuite : ne plus projeter de nouveau le fichier à chaque petite lecture, et envoyer moins de messages pour une question |
| 6 | dessiner et compresser l'image sur plusieurs processeurs | ouvert. Le noyau pour plusieurs processeurs n'est pas stable (section 3.10). Le plus grand gain qui reste pour un bureau à distance |

Ce qui restera : une lecture à travers un serveur de fichiers coûte des messages et un passage d'un programme à un autre, et celle de macOS non. Cette différence est le prix d'une conception où un système de fichiers cassé est un programme cassé, et non une machine morte.

La règle pour chaque réparation : le même test avant et après, sur une machine au repos, trois fois, puis de nouveau les tests propres à Wayland et à PipeWire, car une horloge plus rapide qui perd un top est pire qu'une lente.
