# Le long chemin du retour

*Sixième lot du 2 janvier 2027, sur le réseau. Ce qui change pour vous. Le [rapport technique](technology-report.fr.md) dit comment.*

**Votre Hurd se trouve dans un pays, et vous dans un autre.** Vous copiez un petit fichier, un mégaoctet et demi. Cela avance, s'arrête, avance, s'arrête, et après une minute et demie, vous abandonnez. L'ordinateur Linux d'à côté, sur la même ligne, envoie le même fichier en cinq secondes environ.

Ce n'est donc pas votre ligne, et pas la distance. C'était le Hurd.

**Maintenant, le même fichier prend de 8 à 18 secondes, à chaque fois.** Ce n'est pas aussi rapide que Linux, mais il arrive, et la dixième fois, il arrive comme la première. Dans notre test d'un bureau à distance sur une ligne qui perd des paquets, une image qui prenait sept secondes en prend environ une.

**Et l'ordinateur reste calme.** Avec un VPN, l'ancien système avait des moments où tout était en retard : un programme qui voulait se reposer un centième de seconde revenait après plus d'une seconde, même un programme qui n'avait rien à voir avec le réseau. C'était un seul défaut, en un seul endroit. Dans nos tests, il a disparu.

## Ce qui n'est pas encore bon

- **Linux est encore environ deux fois plus rapide** sur la même longue ligne.
- **Cela aide ce que votre Hurd envoie.** Ce qu'il reçoit dépend de l'autre côté.
- **Une très mauvaise ligne a encore des pauses.** Quand 15 paquets sur cent ou plus se perdent dans chaque sens, un transfert peut rester immobile pendant dix secondes.
- **Ce n'est pas encore sur le disque tout prêt.** Pour l'instant, cela vient sous forme de correctifs. Un programme déjà construit attend d'abord un long test.
- **Essayé sur une seule vraie ligne,** d'une machine virtuelle à un serveur lointain, pendant une seule journée.
