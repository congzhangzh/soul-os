# Le jour où le Hurd a cessé de vous faire attendre

*Lot du 2 janvier 2027 : versions v20270102.1, .2 et .3. Ce qui change pour vous. Le [rapport technique](technology-report.fr.md) dit pourquoi.*

**Vous voulez voir le Hurd.** Vous en avez entendu parler : le noyau propre à GNU, commencé en 1990. Jusqu'ici, une soirée y passait, avec des images, des installateurs et des menus de démarrage, avant que vous voyiez une invite de connexion, si vous en voyiez une.

Maintenant, vous avez un ordinateur Linux avec Podman ou Docker, et vous tapez deux lignes :

```
./1-debootstrap.sh
./run.sh debootstrap
```

La première fabrique un disque. Avec une bonne connexion, vous avez le temps d'aller chercher un café ; avec une connexion lente, c'est le téléchargement qui prend presque tout le temps. La deuxième le démarre. Moins d'une demi-minute plus tard, vous vous connectez à un système qui est à vous, fait de
paquets dont vous pouvez afficher la liste.

**Vous essayez quelque chose, et il répond.** Avant, un programme qui demandait au Hurd une pause d'un millième de seconde en obtenait vingt. Vous n'avez jamais vu ce chiffre, mais vous l'avez senti : tout ce qui attend un peu, souvent, attendait vingt fois
plus longtemps. Maintenant, il en obtient deux.

**Vous voulez vos outils.** `uv`, qui va chercher des programmes et des paquets Python, tourne sur le Hurd. Un nouvel environnement est là en moins d'une seconde, et l'on peut y installer un paquet.

**Et la première version avait un défaut.** Le nouveau système ne pouvait pas rafraîchir sa liste de paquets, parce qu'une clé manquait. Nous l'avons trouvé en moins d'une demi-heure, en utilisant notre propre disque, et la deuxième version l'a réparé. Si vous avez la première, refaites le disque.

## Ce qui n'est pas encore bon

- **Pas encore de bureau dans ce lot.** Vous obtenez une connexion. Le bureau par un script, c'est le lot suivant.
- **Pas aussi rapide que macOS partout.** Pour l'attente, nous en sommes proches maintenant. Se renseigner sur un fichier prend encore dix fois plus de temps.
- **S'arrêter sans prévenir reste dangereux.** Si la machine virtuelle est arrêtée en plein travail, son démarrage suivant peut s'arrêter sur une question à propos du disque. Nous avions un remède et nous l'avons retiré : avec lui, environ la moitié des nouvelles machines se figeaient dès leur tout premier démarrage. Nous préférons vous le dire
  que vous donner cela.
- **Un seul processeur.** Le noyau pour plusieurs n'est pas stable.
- **N'y gardez rien de précieux.** Le système de fichiers de l'une de nos machines plus anciennes s'est figé deux fois pendant ce travail, chaque fois quand on lui demandait de tout écrire sur le disque (`sync`). Son disque a pu être réparé, et les derniers fichiers écrits étaient perdus. La cause est trouvée, et une réparation est en cours de test ; elle n'est pas dans ce lot.
