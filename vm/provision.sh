#!/usr/bin/env bash
# Provisioning commun aux deux VM : outils de build + reseau, puis compilation.
set -euo pipefail

export DEBIAN_FRONTEND=noninteractive

apt-get update -y
apt-get install -y build-essential make net-tools iproute2 iputils-ping arping

SRC=/home/vagrant/ft_malcolm
if [ -f "$SRC/Makefile" ]; then
	cd "$SRC"
	make -s re
	chown -R vagrant:vagrant "$SRC"
	echo "==> ft_malcolm compile : $SRC/ft_malcolm"
fi

# Affiche l'IP et la MAC de l'interface privee (eth1), utiles pour le test.
echo "==> Interface privee de cette VM :"
ip -br addr show eth1 2>/dev/null || true
ip link show eth1 2>/dev/null | awk '/ether/ {print "    MAC:", $2}' || true
