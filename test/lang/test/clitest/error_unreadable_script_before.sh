#!/bin/sh
set -eu

touch private
chmod 000 private
# This test needs an account subject to the permission bits.
if [ -r private ]; then
  exit 77
fi
