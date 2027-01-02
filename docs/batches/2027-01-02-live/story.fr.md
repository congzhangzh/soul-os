# L'essayer sans rien installer

*Cinquième lot du 2 janvier 2027. Ce qui change pour vous. Le [rapport technique](technology-report.fr.md) dit comment.*

**Dans la version 20270102.4, il fallait d'abord créer un disque.** Un script, puis un autre, et quelques minutes d'attente, seulement pour voir si cela vous plaît. Maintenant, il y a un seul fichier, `soul-live.iso`, et vous le démarrez.

```
qemu-system-x86_64 -accel kvm -cpu host -m 4G -vga std -cdrom soul-live.iso -nic user,model=e1000
```

Un menu apparaît. Il démarre tout seul après cinq secondes. Puis quelques mots vous disent ce qui se passe : le système est en train d'être chargé en mémoire, le nom est `soul`, le mot de passe est `soul`. Environ une demi-minute plus tard, l'écran verrouillé est là, avec son horloge. Vous tapez le mot de passe, et le bureau s'ouvre.

**Rien ne change sur votre ordinateur.** Le système entier vit dans la mémoire de la machine. Il ne touche à aucun disque. Éteignez-la, et c'est comme s'il n'avait jamais été là. Vous pouvez tout essayer, tout casser, et recommencer.

**Un seul fichier pour beaucoup de machines.** Il démarre comme DVD et comme clé USB, avec l'ancienne sorte de micrologiciel (BIOS) et avec la nouvelle (UEFI). Vous n'avez pas besoin de savoir laquelle vous avez.

**La porte vers le réseau est d'abord fermée.** Tout le monde connaît le mot de passe ; la première entrée du menu ne laisse donc entrer personne de l'extérieur. Si vous voulez entrer par ssh ou par le bureau à distance, prenez la deuxième entrée.

## Ce qui n'est pas encore bon

- **Seulement des machines virtuelles.** Notre écran ne connaît pour l'instant qu'une carte graphique, celle que présente QEMU. Sur un véritable ordinateur, aucun bureau n'apparaîtrait, et nous n'en avons pas essayé. C'est le prochain grand pas.
- **Il lui faut la virtualisation matérielle (KVM).** C'est ainsi qu'un processeur aide une machine virtuelle. Sans elle, le système a démarré lors de notre unique essai, mais l'écran est resté noir.
- **Il ne garde rien.** Vos fichiers ont disparu quand vous l'éteignez. Pour les garder, prenez [le disque](../../../hurd/start/README.md).
- **Il lui faut de la mémoire.** Donnez-lui 4 Go. Avec 2,5 Go, il démarre, mais il reste peu pour vos programmes.
- **Il a peu de place.** Environ 200 Mo sont libres. Quand ils sont pleins, un programme le dit, et le bureau continue. Nous n'avons pas essayé combien de temps vous pouvez naviguer sur le web avant d'en arriver là.
- **Il ne sait pas encore s'installer lui-même.**
