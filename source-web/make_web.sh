#!/usr/bin/env bash

# Konce radku v souboru musi byt reprezentovany znakem LF ( !! nikoli CRLF !! )


printf "npm v"
npm -v
echo "-----------"
npm ci  # stáhne závislosti projektu
