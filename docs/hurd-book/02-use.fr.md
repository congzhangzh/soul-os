# 2. À l'usage

État : à moitié. Les mesures sur une ligne lointaine viennent d'une seule soirée et d'une seule personne. Il manque : des essais avec d'autres personnes, l'accessibilité, une imprimante, une caméra, les fichiers
par la connexion à distance.

On juge un système d'exploitation à ce qu'une personne peut en faire ; ce chapitre vient donc avant le chapitre technique.

## Avant et maintenant

| Une personne veut | Sur Debian GNU/Hurd, avant | Maintenant |
|---|---|---|
| voir un bureau moderne | X11 avec des bureaux plus anciens | un dock, une barre de menus, des fenêtres côte à côte, une vue d'ensemble, le tout sur Wayland |
| l'utiliser sur l'écran même de la machine | oui, X11 | oui, et l'écran en mode texte revient quand le bureau se termine |
| l'utiliser depuis un autre ordinateur ou un téléphone | par ssh, en texte seulement, ou avec un serveur X de l'autre côté | un programme RDP ; vu avec l'un d'eux sur un téléphone et avec FreeRDP |
| entendre quelque chose | non | oui, par la connexion à distance |
| naviguer sur le web | des navigateurs en mode texte, quelques anciens navigateurs graphiques | un navigateur WebKit sur le Hurd lui-même ; Chromium sous forme de fenêtre, exécuté sur une machine Linux voisine |
| accéder aux fichiers d'un serveur Linux | seulement si le serveur activait un vieux protocole | oui, NFS 3 sur TCP |
| mettre la machine dans un réseau privé | non | oui, comme nœud tinc |
| en démarrer un à partir de rien | une image prête, ou un installateur avec des questions | une commande (chapitre 4) |

La colonne « avant » est ce que les paquets de Debian offraient quand nous avons commencé ; c'est notre propre lecture, pas une enquête.

## La vitesse : les limites qui comptent

Les gens jugent un ordinateur à ses délais, et les limites sont les mêmes depuis des décennies : jusqu'à **0,1 seconde**, la réponse semble immédiate ; jusqu'à **1 seconde**, le fil de la pensée tient,
même si l'on remarque l'attente ; au-delà de **10 secondes**, l'attention est partie [5]. Voici donc les chiffres à comparer à ces limites :

| Quoi | Mesuré | Verdict |
|---|---|---|
| Une lettre tapée dans le navigateur WebKit, jusqu'à son apparition à l'écran | la moitié en moins de 30 ms, 9 sur 10 en moins de 110 ms, la plus lente en 241 ms | immédiat, presque toujours |
| La même chose dans la fenêtre de Chromium, les deux machines sur un seul ordinateur | 9 sur 10 en moins de 31 ms, la plus lente en 766 ms | immédiat, avec de rares pauses |
| Un canevas (canvas) en mouvement | 32 à 34 images par seconde | assez fluide pour lire et travailler, pas pour jouer |
| Lancer 100 petits programmes l'un après l'autre | 0,08 s (0,05 s sur Linux, même ordinateur) | aucune différence sensible |
| Une boucle de shell de 200 000 pas | 0,32 s (0,35 s sur Linux) | pareil |

L'écran était regardé toutes les 30 ms ; des temps plus courts ne peuvent donc pas être distingués.

Les deux dernières lignes répondent à la première question que tout le monde pose : *le Hurd est-il lent parce que c'est un micro-noyau ?* Pour le travail à l'intérieur d'un programme, non. Avec la virtualisation
matérielle, le processeur fait le même travail à la même vitesse. Ce qui coûte est ailleurs : à chaque pas hors du programme, et dans l'attente. Le chapitre 6 donne les chiffres. À distance, c'est autre
chose qui décide :

## La distance : ce qu'un téléphone nous a appris

Un bureau vu de loin est une autre épreuve. Un soir, un téléphone s'est connecté par une ligne lente. Le serveur l'a mesurée à chaque connexion :

- entre **55 et 506 kbit/s** ;
- des réponses après **0,1 à 0,3 s** quand la ligne était calme, et après **plus de 2 s** quand elle était pleine.

Voici ce qui n'allait pas, dans l'ordre où une personne le rencontre. Chaque fois, le défaut n'était pas là où il semblait être.

1. **« Insufficient privileges. »** La personne s'était connectée comme administrateur. Le bureau appartenait à un autre utilisateur, et le serveur avait raison de refuser. Mais le programme du téléphone
   n'affichait que la formule de Windows pour ce cas : droits insuffisants. *Leçon :* le serveur connaît la vraie raison (« cette session appartient à… ») et n'a aucun moyen de la dire dans un protocole qui ne
   transporte que des numéros [6]. Le mode d'emploi doit donc dire quel nom utiliser, dès la première ligne.
2. **« Activation timed out. »** La ligne était pleine : à ce moment-là, l'une de nos propres compilations y faisait un téléchargement. Le nom était le bon, l'image est arrivée trop tard. *Leçon :* une ligne lente
   ressemble exactement à un serveur en panne.
3. **Cela marche, mais cela se traîne.** Le serveur suivait la ligne et envoyait moins d'image, comme il le doit. Mais chaque fois qu'il n'avait *aucune nouvelle mesure*, il prenait la ligne pour illimitée et
   faisait repasser le son de 32 kbit/s à sa pleine taille. Sur une ligne de 400 kbit/s, le son arrivait alors avec jusqu'à 30 secondes de retard et repoussait l'image. La réparation
   tient en une condition : *ne rien savoir n'est pas une raison d'envoyer plus.* L'ancien et le nouveau serveur ont ensuite tourné côte à côte, chacun sur une ligne de 300 kbit/s. Tous deux ont réduit le son. L'ancien l'a augmenté de nouveau après 20
   secondes ; le nouveau ne l'avait pas fait à la fin du test, 56 secondes après l'avoir réduit. *Ce qui reste :* le serveur mesure la ligne d'après les images qu'il envoie. Si rien ne bouge à l'écran après la connexion, il n'apprend rien, et le son
   commence et reste à sa pleine taille. La réparation conserve un bon réglage ; elle n'en trouve pas un.
4. **Pas de son dans le navigateur.** Chromium tourne sur une autre machine, et le pont qui transporte sa fenêtre (waypipe) ne transporte pas le son. Désormais, la même connexion ssh porte un second
   canal : le navigateur parle à ce qui ressemble à un socket PulseAudio local, et à l'autre bout, PipeWire le joue dans le Hurd. Un son d'essai est arrivé avec toute sa
   force ; une longue écoute reste à faire.

Aucun des quatre ne tient au Hurd. Tous les quatre décident si une personne dit « ça marche ».

## De petites choses qui comptent

- **Un nom, un mot de passe, une clé.** Le bureau a son propre utilisateur. L'administrateur n'entre que par clé.
- **La machine revient toute seule.** Le bureau, son système de son et son réseau se lancent au démarrage. (Vu pour chaque partie séparément ; le chemin complet après un vrai redémarrage de la
  machine n'est testé que sur une copie.)
- **`python`, `curl`, `sudo`.** La première chose qu'une personne essaie n'est pas le bureau, c'est une commande qu'elle connaît. Ces trois-là manquaient le premier soir. C'est par là que commence le chapitre 5.
- **Une machine qui dort est une machine en panne.** L'ordinateur sous la machine virtuelle s'est mis en veille tout seul depuis son écran de connexion, après
  que la personne sur place avait fermé sa session. Tout ce qu'il portait a survécu, mais vu de loin, cela ressemble en tout point à un plantage.

## Ce qui est encore mauvais

- Un seul utilisateur à la fois. L'écran de la machine et le bureau à distance sont deux bureaux, et l'écran n'a qu'une taille ; le bureau à distance prend celle de la fenêtre.
- Un vrai manque de courant ou de mémoire met fin à tout le système (chapitre 3).
- Le navigateur sur le Hurd n'a pas de bac à sable. Réservez-le aux pages auxquelles vous faites confiance.
- Pas de carte son, pas de carte graphique, pas de Wi-Fi : c'est aujourd'hui un système pour les machines virtuelles et pour l'usage à distance.
- Personne ne l'a essayé avec un lecteur d'écran, une grande police ou le clavier seul.
