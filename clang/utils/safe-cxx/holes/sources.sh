#!/bin/bash
# sources.sh FILE: print FILE and every header it pulls in with #include "..." from its own directory,
# recursively, so the judges' CHEAT check sees a pragma or line marker hidden in a local header.
d=$(dirname "$1"); seen=" "
walk() { case "$seen" in *" $1 "*) return ;; esac; seen="$seen$1 "; [ -f "$1" ] || return; cat "$1"; echo
  for h in $(sed -nE 's/^[[:space:]]*#[[:space:]]*include[[:space:]]*"([^"]+)".*/\1/p' "$1"); do walk "$d/$h"; done; }
walk "$1"
