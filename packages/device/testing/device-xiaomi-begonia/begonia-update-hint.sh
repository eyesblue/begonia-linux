# Login hints: network setup, and begonia-upgrade for the @begonia packages.
# Only for interactive login shells ($0 starts with "-"), once: ash also
# sources /etc/profile through ENV=/etc/profile from /etc/environment.
case "$-:$0:${_begonia_hint-}" in
*i*:-*:)
	_begonia_hint=1
	echo "Network: run \"sudo nmtui\" to set up Wi-Fi."
	echo "Update:  run \"sudo begonia-upgrade\" (also updates the begonia fixes)."
	;;
esac
