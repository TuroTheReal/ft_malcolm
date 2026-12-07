# Environnement de test ft_malcolm (Vagrant)

Deux VM Debian sur un reseau prive, pour tester l'attaque ARP de bout en bout.

| VM        | Role                      | IP privee (eth1) |
|-----------|---------------------------|------------------|
| attacker  | lance `ft_malcolm`        | 192.168.56.10    |
| victim    | table ARP empoisonnee     | 192.168.56.11    |

## Prerequis (sur la machine hote / poste 42)

- VirtualBox
- Vagrant
- `rsync` (pour la synchro du code vers les VM)

## Demarrage

```bash
cd ft_malcolm/vm
vagrant up            # cree et provisionne les deux VM (compile ft_malcolm)
```

Si VirtualBox refuse l'IP 192.168.56.x, autoriser la plage une fois :

```bash
sudo mkdir -p /etc/vbox
echo "* 192.168.56.0/21" | sudo tee /etc/vbox/networks.conf
```

## Derouler l'attaque

On va empoisonner, dans la table ARP de la victime, une IP **libre du
sous-reseau** (`192.168.56.99`) pour la faire pointer vers une MAC bidon
(`de:ad:be:ef:00:01`).

### 1. Recuperer la MAC de la victime

```bash
vagrant ssh victim -c "ip link show eth1 | awk '/ether/ {print \$2}'"
# ex: 08:00:27:aa:bb:cc   (note-la, c'est <MAC_VICTIME>)
```

### 2. Lancer l'attaquant (il se met en ecoute)

```bash
vagrant ssh attacker
sudo ./ft_malcolm -v 192.168.56.99 de:ad:be:ef:00:01 192.168.56.11 <MAC_VICTIME>
# "Found available interface: eth1"
# "Waiting for an ARP request from the target (192.168.56.11)..."
```

### 3. Depuis la victime, declencher l'ARP request

Dans un **autre terminal** :

```bash
vagrant ssh victim
sudo ip neigh flush all          # vide le cache ARP
ping -c1 192.168.56.99           # la victime diffuse "who has 192.168.56.99 ?"
```

L'attaquant capte la request, envoie une unique ARP reply usurpee, et quitte.

### 4. Verifier l'empoisonnement (sur la victime)

```bash
ip neigh | grep 192.168.56.99
# 192.168.56.99 dev eth1 lladdr de:ad:be:ef:00:01 ...
#                                  ^^^^^^^^^^^^^^^^^ la MAC bidon : attaque reussie
```

## Boucle de dev

Apres une modif du code sur l'hote :

```bash
cd ft_malcolm/vm
vagrant rsync attacker            # repousse le code dans la VM
vagrant ssh attacker -c "cd ~/ft_malcolm && make -s re"
```

## Nettoyage

```bash
vagrant halt        # eteindre
vagrant destroy -f  # supprimer les deux VM
```
