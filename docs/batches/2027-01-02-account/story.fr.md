# Le bureau est à vous maintenant

*Troisième lot du 2 janvier 2027. Ce qui change pour vous. Le [rapport technique](technology-report.fr.md) dit comment.*

**Dans la version 20270102.4, vous pouviez regarder le bureau.** Il appartenait à l'administrateur, et la page disait : pour regarder, pas pour votre courrier. Maintenant, il y a un compte pour vous.

```
./1-debootstrap.sh
./desktop.sh
./run.sh desktop
```

Vous ouvrez ensuite un programme RDP, de ceux qui servent à atteindre un ordinateur Windows, et vous allez à `127.0.0.1:3388`. Utilisateur `soul`, mot de passe `soul`. Si vous voulez un autre mot de passe, vous le dites au moment de créer le disque : `PASSWORD=... ./desktop.sh`.

**Le bureau prend la taille de votre fenêtre.** La barre en haut, le dock en bas. Il y a maintenant trois tuiles, et la nouvelle est un globe. Vous cliquez dessus, tapez une adresse, et la page arrive : sur un système sans Linux, dans un navigateur qui tourne sur le Hurd lui-même.

![Une page dans le navigateur sur le Hurd](browser.png)

**Vous êtes une personne ordinaire sur cette machine,** et c'est bien le but. Ce que vous faites par erreur touche vos propres fichiers, pas le système. Quand vous avez vraiment besoin de l'administrateur, `sudo` vous demande votre mot de passe.

**Le démarrage vous parle.** Avant, l'écran restait presque noir pendant dix secondes, et quelqu'un qui ne le connaissait pas pouvait croire qu'il était mort. Maintenant, il dit que votre bureau sera là dans quelques secondes.

Le son, et l'écran même de la machine derrière un mot de passe, arrivent dans la même version : c'est [le quatrième lot](../2027-01-02-screen/story.fr.md).

## Ce qui n'est pas encore bon

- **Tout le monde connaît le mot de passe.** Seul votre propre ordinateur peut atteindre la machine. Changez le mot de passe avec `passwd` avant de laisser entrer un autre ordinateur.
- **Le navigateur est pour les pages auxquelles vous faites confiance.** Les murs qu'un navigateur bâtit autour de chaque page sur Linux n'existent pas encore sur le Hurd. Le son et la vidéo dans les pages ne sont pas testés.
- **Arrêtez-le avec `sudo halt`.** Si la machine s'arrête tout net, son démarrage suivant peut poser une question à propos du disque.
- **Sur une longue ligne, il peut être en retard.** Et là où la ligne perd des données, une lettre que vous avez tapée peut de temps en temps apparaître deux ou trois fois. Sur notre propre ordinateur, sans rien d'autre que lui entre les deux, nous n'avons vu ni l'un ni l'autre.
