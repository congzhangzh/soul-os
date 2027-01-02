# Un bureau sur le Hurd

*Comment un bureau moderne en est venu à tourner sur GNU Hurd, ce que l'on ressent à l'usage, comment cela fonctionne en dessous, et ce qui reste à faire.*

Deux systèmes se rencontrent dans ce livre. **GNU Hurd** est le remplaçant du noyau Unix conçu par le projet GNU lui-même : un ensemble de serveurs au-dessus du micro-noyau Mach,
commencé en 1990 [22] et jamais largement utilisé. **Soul Desktop** est un petit bureau pour Linux, fait de Wayland, de GTK et de Python. Soul OS pose le second sur le premier.

Le livre s'adresse à trois lecteurs. Si vous voulez **l'utiliser**, lisez les chapitres 2 et 4. Si vous voulez **porter un programme** sur le Hurd, lisez les chapitres 3 et 5 : la plupart
des choses qui nous ont arrêtés vous arrêteront aussi. Si vous voulez **aider**, les chapitres 6 et 7 disent ce qui reste ouvert.

## Le livre est vivant

Il s'écrit en même temps que le travail se fait, par sujet, et non comme un journal de bord. Un chapitre sur un travail inachevé est là dès le premier jour, sous forme de demi-chapitre, et dit ce qui manque.
Il est fini quand le travail l'est. Ce qui est sorti, et quand, est raconté ailleurs, [lot par lot](../batches/README.md).

| Chapitre | Sujet | État |
|---|---|---|
| [1. D'où il vient](01-past.fr.md) | le Hurd, l'idée, le premier jour | complet |
| [2. À l'usage](02-use.fr.md) | ce qu'une personne peut faire maintenant et ne pouvait pas faire avant ; la vitesse, le son, la distance | à moitié : les chiffres sur une ligne lointaine viennent d'une seule soirée ; aucun essai avec d'autres personnes |
| [3. Comment cela fonctionne](03-how-it-works.fr.md) | chaque couche : ce qui manquait, ce que nous avons fait, le piège, la preuve, la limite | complet pour ce qui existe |
| [4. Quatre voies pour démarrer un Hurd](04-start.fr.md) | de rien à une connexion, chacune en une commande | à moitié : trois voies prouvées, dont deux sur une machine vierge, et le bureau par un script ; la quatrième est ouverte |
| [5. Vivre avec les logiciels de tous les autres](05-compatibility.fr.md) | pourquoi une seule couche commune vaut mieux qu'un correctif dans chaque programme ; Python et uv en exemple | à moitié : uv tourne ; les autres outils, et la bibliothèque C, sont ouverts |
| [6. La vitesse](06-speed.fr.md) | le Hurd, Linux et macOS dans un même test ; où passe le temps et ce qui sera fait | à moitié : l'horloge et le réseau sur une longue ligne réparés, mesurés et testés ; la création de fichiers mesurée, mais pas encore sûre ; la lecture et l'usage de plusieurs processeurs ouverts |
| [7. Et ensuite](07-future.fr.md) | le plan, dans l'ordre, et comment aider | complet, et changeant |
| [Sources](sources.fr.md) | tous les travaux cités | |

## Comment lire une affirmation

- Un chiffre sans source a été mesuré par nous, dans les conditions indiquées à côté.
- **Vu** veut dire que nous l'avons lancé et regardé. **Calculé**, **probable** et **non testé** veulent dire ce qu'ils disent.
- Tout cela a tourné dans des machines virtuelles. Rien ici n'a été essayé sur un véritable ordinateur.

## Une seule règle

**Changer la couche la plus basse qui peut porter le changement.** Tout le chapitre 3 en découle, et le chapitre 5 explique pourquoi cela compte pour le Hurd au-delà de ce projet.
