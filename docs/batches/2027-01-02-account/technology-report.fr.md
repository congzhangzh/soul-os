# Rapport technique : un compte, un navigateur, et une connexion qui tient

*Troisième lot du 2 janvier 2027. Le même lot [du côté de l'utilisateur](story.fr.md). Plus en profondeur, et les sources : [le livre](../../hurd-book/README.fr.md).*

## En résumé

| Problème | Cause | Changement | Avant → après | Sûr ? |
|---|---|---|---|---|
| le bureau était celui de l'administrateur | seul root peut atteindre la carte graphique | un second bureau sans moniteur, lancé par l'utilisateur `soul`, montré par RDP | root → un compte ordinaire | ses programmes ont été listés : tous appartiennent à `soul` |
| la connexion était coupée | le serveur prenait un message inoffensif pour une erreur pendant que la taille changeait | le message est lu puis ignoré | 4 connexions coupées sur 4 → 6 tenues sur 6 | essayé avec deux tailles de fenêtre |
| le bureau restait en 1280 sur 720 | on n'avait pas dit au serveur qu'il pouvait changer la taille | un réglage | fixe → la taille de la fenêtre | vu |
| le nouveau dossier personnel était à moitié vide | `useradd` s'arrête après le premier fichier sur le Hurd | les fichiers sont copiés une fois de plus | 1 fichier vide → les trois | listé |
| dix secondes sombres au démarrage | les messages du système vont au port série | quelques mots à l'écran ; le bureau n'attend plus cinq secondes pour rien | bureau après 21 s → 17 s | un démarrage de chaque |

## 1. Un bureau sans moniteur

Le compositeur peut dessiner en mémoire au lieu de dessiner sur une carte. Il n'a alors besoin d'aucun droit qu'un utilisateur ordinaire n'aurait pas. Le serveur de FreeRDP prend l'image là et l'envoie au programme RDP de la personne ; les touches et la souris reviennent par le même chemin. Il demande au système si le mot de passe est le bon.

L'archive a grandi de trois parties que Debian n'a pas sous la forme dont nous avons besoin : PipeWire, WirePlumber et le serveur RDP. Le navigateur est un petit programme à nous, sur le WebKitGTK de Debian.

## 2. La connexion qui était coupée

Le test automatique était content : le port répondait. Puis la connexion d'une personne, à la main, avec une fenêtre de 1600 sur 900 : le mot de passe était accepté, et la liaison avait disparu.

Une session RDP est activée, et quand le serveur veut une autre taille, elle est activée une deuxième fois. Entre les deux, le client peut encore envoyer quelque chose qui appartient à la première, ici *Suppress Output* : « vous n'avez pas besoin de dessiner en ce moment ». FreeRDP ne lit un tel message que si la session est active. Sinon, il signale une erreur, et une erreur met fin à la liaison. Sur un
ordinateur rapide, on ne tombe presque jamais sur ce moment. Ici, on y tombait à chaque fois.

Maintenant, le message est lu jusqu'au bout, puis ignoré. Rien n'est perdu, car chaque activation envoie l'image entière. Le correctif est `hurd/patches/freerdp-release-20270101.6-another-size-at-login.patch`.

**Ce que nous avons appris :** un port qui répond n'est pas une connexion réussie. La liste des choses à faire à la main avant une publication contient maintenant ceci : se connecter avec une fenêtre d'une autre taille, ouvrir le terminal, ouvrir une page.

## 3. Des mots sur un écran sombre

Les messages du noyau vont au port série, où nos tests les lisent. La personne voyait donc un écran noir. Une image venue du chargeur de démarrage ne survit pas : le noyau ne demande pas de mode graphique, et GRUB revient au texte. Mais le texte que GRUB a écrit reste. C'est donc là que se trouvent maintenant les mots. Il reste trois secondes de noir, pendant que la console cède l'écran.

## 4. Un test qui regardait au mauvais endroit

Notre test disait que les programmes de l'utilisateur ne tournaient pas, et ils tournaient. Le `ps` du Hurd met une espace avant le nom de l'utilisateur, et le test cherchait le nom au début de la ligne.

## 5. Ce qui reste ouvert

Le son et l'écran même de la machine sont dans [le quatrième lot](../2027-01-02-screen/technology-report.fr.md), dans la même version.

| Quoi | Ce que nous savons |
|---|---|
| un navigateur avec des murs entre les pages | le bac à sable de WebKit est fait de composants de Linux |
| un arrêt brutal | peut exiger une personne au démarrage suivant |
| une touche qui se répète sur une mauvaise ligne | vu deux fois dans nos deux connexions, sur une ligne avec un quart de seconde de délai et environ 8 paquets perdus sur 100 ; dans la deuxième connexion, c'était 1 touche sur environ 290. Cause probable : le programme dans le bureau répète une touche tenue pendant 0,6 seconde, et un paquet perdu peut retenir la nouvelle que la touche a été relâchée |
| useradd | nous n'avons pas cherché pourquoi il s'arrête ; cela mérite un signalement à Debian |
