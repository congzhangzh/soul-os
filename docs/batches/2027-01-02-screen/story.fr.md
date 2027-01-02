# L'écran de la machine est à vous aussi

*Quatrième lot du 2 janvier 2027. Ce qui change pour vous. Le [rapport technique](technology-report.fr.md) dit comment.*

**Dans la version 20270102.4, l'écran même de la machine montrait le bureau de l'administrateur,** ouvert à quiconque passait par là. [Le troisième lot](../2027-01-02-account/story.fr.md) vous a donné un compte à vous, mais seulement par le bureau à distance.

**Maintenant, l'écran demande qui vous êtes.** Il commence par l'horloge, votre nom et un champ pour le mot de passe. Rien du bureau n'est visible avant. Un mauvais mot de passe est refusé, le bon ouvre votre bureau.

![L'écran après le démarrage](locked.png)

```
./1-debootstrap.sh
./desktop.sh
./run.sh desktop
```

Une visionneuse VNC sur `127.0.0.1:5900` montre ensuite l'écran, comme si vous étiez assis devant la machine. Utilisateur `soul`, mot de passe `soul`, ou celui que vous avez donné avec `PASSWORD=...`. Le bureau à distance sur `127.0.0.1:3388` marche à côté.

**Plus rien de votre bureau ne tourne en administrateur,** ici comme là-bas. Ce qu'un programme y fait par erreur touche vos fichiers, pas le système.

**Le son.** Ce qui est joué sur le Hurd sort de l'ordinateur qui est devant vous, par le bureau à distance. La version 20270102.4 n'avait pas de son.

**Il démarre aussi sur les nouveaux processeurs Intel.** Sur certains d'entre eux, une commande dans un script perdait de temps en temps sa sortie, sans un mot d'explication. Dans nos tests, le bureau à distance manquait alors après le démarrage. La raison était au fond du système et touchait tous les scripts, pas seulement les nôtres.

## Ce qui n'est pas encore bon

- **L'écran et le bureau à distance sont deux bureaux.** Une fenêtre que vous ouvrez dans l'un n'apparaît pas dans l'autre.
- **Une seule personne.** Le verrou connaît un seul compte, `soul`. Choisir entre plusieurs personnes n'est pas encore possible.
- **Environ trois secondes sombres** au démarrage, avant que l'horloge n'arrive.
- **Seulement l'écran d'une machine virtuelle.** L'écran d'un véritable ordinateur ne marche pas encore.
- **Une image rapide peut se déchirer.**
- **Le son seulement par le bureau à distance.** L'écran même de la machine n'en a pas. Dix minutes sans coupure ont été testées, pas une soirée entière, et pas une vidéo.
- **Tout le monde connaît le mot de passe** tant que vous ne l'avez pas changé avec `passwd`.
