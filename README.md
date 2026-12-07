# ft_malcolm

Introduction au Man In The Middle via **ARP spoofing / poisoning** (projet 42, branche sécurité réseau).

Le programme empoisonne la table ARP d'une machine cible : il la convainc qu'une
IP source correspond à une adresse MAC choisie (usurpée), en répondant à sa
requête ARP au bon moment.

## Build

```bash
make          # produit le binaire ./ft_malcolm
make clean    # supprime les objets
make fclean   # supprime objets + binaire
make re       # fclean + make
```

## Usage

```bash
sudo ./ft_malcolm [-v] <source_ip> <source_mac> <target_ip> <target_mac>
```

Les 4 arguments positionnels sont **toujours dans cet ordre**. Droits root requis
(raw socket couche 2).

- `<source_ip>` : l'IP usurpée (accepte aussi un hostname, bonus)
- `<source_mac>` : la MAC mensongère à associer à l'IP source
- `<target_ip>` / `<target_mac>` : la victime
- `-v` : mode verbose, affiche le détail des paquets ARP (bonus)

Le programme attend que la cible diffuse une requête ARP réclamant `source_ip`,
envoie une unique réponse ARP usurpée, puis quitte. `Ctrl+C` quitte proprement.

## Arborescence

```
includes/   en-tête (structures, prototypes)
srcs/       code source (main, parsing, socket, listen, reply, signal, utils)
vm/         environnement de test Vagrant (2 VM : attaquant + victime)
```

## Test

Voir [vm/README.md](vm/README.md) pour monter le labo de test et dérouler
l'attaque de bout en bout.

## Avertissement

À n'utiliser que sur des IP qui t'appartiennent (tes propres VM / ton labo).
L'usurpation d'autres IP sur un réseau réel est illégale et sanctionnable.
