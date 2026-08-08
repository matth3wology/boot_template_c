#!/usr/bin/bash

clang -target x86_64-unknown-windows -nostdlib -fuse-ld=lld-link -Wl,-subsystem:efi_application -Wl,-entry:efi_main -mno-red-zone -fno-stack-protector -fshort-wchar main.c -o bootx64.efi

