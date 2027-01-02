# Un bureau là où il y avait une invite de connexion

*Deuxième lot du 2 janvier 2027 : version v20270102.4. Ce qui change pour vous. Le [rapport technique](technology-report.fr.md) dit comment.*

**La version précédente vous donnait une connexion.** Des lettres blanches sur fond noir, et un système qui répond. Correct, et pas grand-chose à regarder. Celle-ci ajoute une ligne :

```
./1-debootstrap.sh
./desktop.sh
./run.sh desktop
```

Vous ouvrez ensuite une visionneuse VNC sur `127.0.0.1:5900`. VNC est un moyen de regarder un autre écran ; la plupart des systèmes Linux ont une visionneuse prête à installer.

**La première image est calme.** Un fond bleu foncé. En haut, une barre claire avec un mot, *Soul*, et l'heure. En bas, au milieu, deux tuiles : l'une montre toutes vos fenêtres, l'autre ouvre un terminal. Au bord droit, un petit bouton rond. Rien ne clignote, rien ne vous demande de vous inscrire, rien ne s'explique par-dessus votre travail.

**Vous cliquez sur le terminal.** Il s'ouvre, et vous tapez `uname -a`. La réponse dit GNU. Sous cette fenêtre, il n'y a pas de Linux, mais un petit noyau et une poignée de programmes ordinaires qui font ce qu'un gros noyau fait ailleurs : l'un est le disque, l'un est le réseau, l'un est la console qui prête son écran au bureau.

![Un terminal sur le Hurd](../../../hurd/desktop/desktop.png)

**Vous pouvez le démonter.** C'est permis, et même voulu. Le bureau est sur un disque à lui, et votre premier disque reste comme il était. Cassé ? Supprimez le fichier, relancez le script, et quelques minutes plus tard vous y êtes de nouveau. Et chacune de ses parties est listée : d'où elle vient, quelle version, ce que nous avons changé.

## Ce qui n'est pas encore bon

- **Il est fait pour regarder et essayer, pas pour votre courrier.** Le bureau tourne en administrateur, parce que seul l'administrateur peut utiliser l'écran. Un compte à vous vient ensuite.
- **Pas de son, pas de navigateur web, pas de connexion depuis un autre ordinateur.** Ils existent sous forme de recettes, et on est en train de les mettre sur le disque.
- **Certaines choses du menu ne font encore rien.** Preferences en est une.
- **Arrêtez-le avec `halt`.** Si la machine s'arrête tout net, son démarrage suivant peut poser une question à propos du disque.
- **Personne d'autre que nous ne l'a encore utilisé.** Si vous êtes la première personne et que quelque chose vous gêne, c'est exactement ce que nous voulons entendre.
