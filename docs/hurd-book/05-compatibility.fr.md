# 5. Vivre avec les logiciels de tous les autres

État : à moitié. L'idée est prouvée dans une bibliothèque, et `uv` tourne. Il manque : les autres outils du premier soir d'un développeur, et l'entrée dans la bibliothèque C.

## Une soirée avec un shell

Quelqu'un se connecte et tape ce qu'il taperait n'importe où :

```
# curl -LsSf https://astral.sh/uv/install.sh | sh
ERROR: unrecognized OS type: GNU
# python
-bash: python: command not found
```

Le second cas était un paquet manquant. Le premier est le vrai sujet. L'installateur demande à `uname` le nom du système, en connaît une poignée, et « GNU » n'en fait pas partie. La liste des plateformes prises en charge par uv ne contient pas le Hurd [30]. Celle de Rust, le langage dans lequel
il est écrit, le contient : comme cible de troisième rang, avec la bibliothèque standard et ses propres outils [31].

La réponse « non » vient donc du haut, alors que le bas dirait « probablement ». C'est le cas habituel.

## Deux chemins

**Un correctif dans chaque programme.** Chacun est petit ; le chapitre 3 en est plein. Mais chacun doit être écrit, testé, proposé, expliqué et refait à la version suivante. Il y a des dizaines de milliers de programmes, et les gens qui travaillent sur le Hurd sont peu nombreux.
Une personne ne peut pas se battre pour tous.

**Une seule couche en dessous de tous.** FreeBSD est allé loin sur ce chemin : il exécute des programmes Linux non modifiés en répondant lui-même aux appels système de Linux [32]. L'epoll-shim des BSD prend un chemin plus court : il offre les appels de Linux sous forme de *bibliothèque*, et les programmes
sont compilés avec elle [11].

Le second chemin, sous sa forme courte, est celui qui convient aujourd'hui :

| | Les appels de Linux dans le noyau (à la manière de FreeBSD) | Les appels de Linux dans une bibliothèque (à notre manière) |
|---|---|---|
| Programmes | non modifiés, déjà compilés | compilés pour le Hurd |
| Travail | des centaines d'appels, `/proc`, `/sys`, les fils d'exécution, les signaux | la douzaine d'appels que les nouveaux programmes utilisent vraiment |
| Aide le Hurd lui-même | peu : les programmes restent des programmes Linux | beaucoup : chaque appel peut passer plus tard dans la bibliothèque C |
| Premier résultat | tard | déjà là : quatre appels portent Wayland, wlroots, PipeWire et le bureau |

La preuve en faveur de la bibliothèque est la première ligne du tableau du chapitre 3 : 467 lignes tout en bas, et un bureau entier en a demandé 71.

**Où cela devrait finir :** pas dans notre bibliothèque. Dans la bibliothèque C de GNU et dans le Hurd, pour qu'un programme trouve `epoll_create1` et `memfd_create` là où il les cherche, et que personne n'ait à connaître nos noms. Notre bibliothèque est l'endroit où
l'on essaie d'abord le comportement.

## Ce qui a arrêté uv, en exemple

uv est un bon test : environ 650 bibliothèques étrangères, toutes dans une seule construction. La plupart connaissent déjà le Hurd, parce que quelqu'un est passé avant nous. Trois ne le connaissaient pas, puis uv lui-même :

| Où | Quoi | La réparation |
|---|---|---|
| `cap-primitives` | les dates de fichiers du Hurd portent, dans la `libc` de Rust, un autre nom que sur les autres systèmes ; deux options d'ouverture de fichiers n'existent pas | quelques lignes. Dans la `libc` de Rust, elles serviraient à tous les programmes |
| `aws-lc-sys` | la cryptographie. La bibliothèque C cache les appels récents tant qu'on ne les demande pas par un mot ; la construction ne le demande que sur Linux. Sa propre source de nombres aléatoires prenait le système inconnu pour un Mac | une condition ; les nombres aléatoires du système à la place |
| `jemalloc` | un allocateur de mémoire dont la configuration refuse le nom `hurd-gnu` | laissé de côté, comme uv le fait sur FreeBSD et OpenBSD |
| uv | sa liste de systèmes | un système de plus, à côté de Haiku : neuf fichiers, dont un en Python |

Les réparations sont dans [`hurd/patches`](../../hurd/patches), la recette dans [`hurd/uv`](../../hurd/uv).

**Vu ensuite sur le Hurd :**

```
$ uv --version
uv 0.14.0 (x86_64-unknown-hurd-gnu)
$ uv venv
Using CPython 3.14.11 interpreter at: /usr/bin/python
$ uv pip install --no-binary :all: markupsafe
      Built markupsafe==3.0.4
$ uvx cowsay -t "uv on the Hurd"
```

Un environnement est prêt en moins d'une seconde. Un client web a été installé par `uv add` en 7 secondes et a récupéré une page. Le paquet qui contient des parties compilées a été compilé sur place, parce que personne ne le propose tout prêt pour le Hurd.

**En fichier.** La version publiée contient uv prêt à déballer, construit une deuxième fois à partir de la seule recette. Ce qui est montré ci-dessus a tourné avec la première construction ; avec la deuxième, on a essayé la version, un nouvel environnement et un paquet. Les deux ont été construits avec peu de tâches à la fois : avec six, sur le noyau pour plusieurs processeurs, la machine s'est figée (section 3.10).

**La limite.** Le script d'installation de uv dit toujours « unrecognized OS type: GNU », puisque les auteurs de uv ne construisent pas pour le Hurd. Il n'existe pas non plus de Python tout prêt pour lui ; uv utilise celui de Debian. Les tests propres à uv n'ont pas été lancés.

Les quatre lignes du tableau montrent la même chose : la faute n'a jamais été « le Hurd ne peut pas ». C'était une liste où le Hurd manque.

## Une liste de contrôle pour votre propre programme

Ce qui nous a arrêtés, du plus fréquent au plus rare :

1. Une liste de systèmes sans « GNU/Hurd » dedans.
2. `PATH_MAX`, que le Hurd ne définit pas : il n'y a pas de limite.
3. Des numéros d'erreur que l'on suppose petits (section 3.6).
4. « Pas de limite », répondu par -1 et pris pour un nombre (section 3.7).
5. `/proc` lu pour une chose que POSIX peut dire tout aussi bien.
6. Un processus parent qui doit valoir 0 tout en haut.
7. epoll, timerfd, signalfd, eventfd : utilisez la bibliothèque.
