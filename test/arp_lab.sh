#!/usr/bin/env bash
# ============================================================================
#  arp_lab.sh : labo de test ft_malcolm en network namespaces (pur Linux).
#
#  Monte deux "machines" sur le meme segment L2 sans VM ni Docker :
#   - ns_atk (attaquant) <--- paire veth ---> ns_vic (victime)
#  puis joue l'attaque ARP de bout en bout et verifie l'empoisonnement.
#
#  Usage :
#    sudo ./test/arp_lab.sh          # monte le labo, lance l'attaque, nettoie
#    sudo ./test/arp_lab.sh clean    # supprime juste les namespaces
# ============================================================================
set -euo pipefail

NS_ATK=ns_atk
NS_VIC=ns_vic
VETH_ATK=veth-atk
VETH_VIC=veth-vic

ATK_IP=192.168.100.10            # IP de l'attaquant
VIC_IP=192.168.100.11            # IP de la victime
SPOOF_IP=192.168.100.99          # IP libre a usurper (meme sous-reseau)
SPOOF_MAC=de:ad:be:ef:00:01      # MAC mensongere injectee dans le cache victime

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
BIN="$SCRIPT_DIR/../ft_malcolm"

cleanup() {
	ip netns del "$NS_ATK" 2>/dev/null || true
	ip netns del "$NS_VIC" 2>/dev/null || true
}

# --- mode nettoyage seul ---
if [ "${1:-}" = "clean" ]; then
	cleanup
	echo "Namespaces supprimes."
	exit 0
fi

# --- verifications ---
if [ "$(id -u)" -ne 0 ]; then
	echo "Ce script doit etre lance en root (sudo)." >&2
	exit 1
fi
if [ ! -x "$BIN" ]; then
	echo "Binaire introuvable : $BIN" >&2
	echo "Compile d'abord avec : make" >&2
	exit 1
fi

# --- (re)montage propre du labo ---
cleanup
trap cleanup EXIT

ip netns add "$NS_ATK"
ip netns add "$NS_VIC"
ip link add "$VETH_ATK" type veth peer name "$VETH_VIC"
ip link set "$VETH_ATK" netns "$NS_ATK"
ip link set "$VETH_VIC" netns "$NS_VIC"

ip netns exec "$NS_ATK" ip addr add "$ATK_IP/24" dev "$VETH_ATK"
ip netns exec "$NS_ATK" ip link set "$VETH_ATK" up
ip netns exec "$NS_ATK" ip link set lo up

ip netns exec "$NS_VIC" ip addr add "$VIC_IP/24" dev "$VETH_VIC"
ip netns exec "$NS_VIC" ip link set "$VETH_VIC" up
ip netns exec "$NS_VIC" ip link set lo up

# MAC reelle de la victime (argument target_mac attendu par ft_malcolm)
VIC_MAC=$(ip netns exec "$NS_VIC" cat /sys/class/net/"$VETH_VIC"/address)

echo "=================================================="
echo " Labo ARP - network namespaces"
echo "   attaquant : $ATK_IP"
echo "   victime   : $VIC_IP ($VIC_MAC)"
echo "   usurpe    : $SPOOF_IP -> $SPOOF_MAC"
echo "=================================================="

echo
echo "[AVANT] cache ARP de la victime :"
ip netns exec "$NS_VIC" ip neigh flush all
ip netns exec "$NS_VIC" ip neigh show | sed 's/^/   /' || true

# Attaquant en ecoute (arriere-plan). timeout : garde-fou si rien n'arrive.
echo
echo "[*] ft_malcolm se met en ecoute dans le namespace attaquant..."
ip netns exec "$NS_ATK" timeout 10 "$BIN" -v \
	"$SPOOF_IP" "$SPOOF_MAC" "$VIC_IP" "$VIC_MAC" &
MALCOLM_PID=$!
sleep 1   # laisse le raw socket se mettre en ecoute avant de declencher

# Victime : cherche l'IP usurpee -> diffuse une requete ARP que l'attaquant capte
echo
echo "[*] La victime cherche $SPOOF_IP (declenche une requete ARP)..."
ip netns exec "$NS_VIC" ping -c1 -W2 "$SPOOF_IP" >/dev/null 2>&1 || true

wait "$MALCOLM_PID" 2>/dev/null || true
sleep 1

echo
echo "[APRES] cache ARP de la victime :"
ip netns exec "$NS_VIC" ip neigh show | sed 's/^/   /'

echo
if ip netns exec "$NS_VIC" ip neigh show | grep -qi "$SPOOF_IP .* $SPOOF_MAC"; then
	echo ">>> SUCCES : $SPOOF_IP pointe desormais vers la MAC usurpee $SPOOF_MAC"
else
	echo ">>> Empoisonnement non detecte (voir la sortie ci-dessus)"
fi
echo
echo "(namespaces nettoyes automatiquement a la sortie)"
