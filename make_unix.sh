#!/usr/bin/env sh

# Konce radku v souboru musi byt reprezentovany znakem LF (nikoli CRLF)

# Testovane OS: Ubuntu 26.04 LTS, Fedora 45, FreeBSD 15, macOS 27,
#               Android 17/Termux v2026-10-09

######################################
#                                    #
#  SKRIPT NA SESTAVENI HRY SIBENICE  #
#  (UN*X / BASH|ZSH / GCC|CLANG)     #
#                                    #
#  autor:  Martin TABOR (Ma-TA)      #
#  datum:  2026-12-17                #
#                                    #
######################################


######################################
# KONFIGURACE:
######################################


# nazev spustitelneho souboru
  # sibenice-linux64 / -linux32 / -linuxArm64 / -linuxArm / -linuxRV64 / -...
  # -fbsd64 / -fbsd32 / -fbsdArm64 / -...
  # -macArm64 / -mac64 / -macUni / -...
  # -droidArm64 (Termux) / -...
  bin_nazev='test-unix'

# parametry prekladace (prevezme i argumenty skriptu $1, $2, ...)
  # debug:
    # '-Wall -Wextra -Wpedantic -Wno-deprecated-declarations -g -fsanitize=address $*'
  # release:
    # '-O3 -Wno-unused-result $*'
  cc_param="-O3 -Wno-unused-result $*"  # pro testovani cross-kompilace pridat:
                                          # [-static]
                                        # cesta k souborum
                                          # [-DSOUBORY_RES_PATH=\"./data/\"]
                                          # [-DSOUBORY_VAR_PATH=\"./data/\"]
                                          # apod.
                                        # verze
                                          # [-DVERZE=\"X.Y.Z\"]

  # pro macOS je mozne vyuzit prepinace:
    # [-arch arm64] pro Silicon, [-arch x86_64] pro Intel,
    # a nasledne vytvorit jedinou Universal binarku:
    # [lipo -create sibenice-macArm64 sibenice-mac64 -output sibenice-macUni]
    # nebo rovnou kompilovat s prepinaci:
    # [-arch arm64 -arch x86_64]

  # prikaz pro spusteni prekladace vc. parametru (cc/gcc/clang apod.)
  CC='cc '$cc_param

  # CROSS KOMPILACE:
    # cross-kompilace pod Ubuntu x86-64 (od-komentovat radky nize)
      # x86 (i386, 32-bit):
        #sudo apt install gcc-multilib
        #CC='gcc -m32 '$cc_param
      # AArch64 (ARM 64-bit):
        #sudo apt install gcc-aarch64-linux-gnu
        #CC='aarch64-linux-gnu-gcc '$cc_param
      # armhf (ARM 32-bit):
        #sudo apt install gcc-arm-linux-gnueabihf
        #CC='arm-linux-gnueabihf-gcc '$cc_param
      # riscv64 (RV64, RISC-V 64-bit):
        #sudo apt install gcc-riscv64-linux-gnu
        #CC='riscv64-linux-gnu-gcc '$cc_param
    # cross-kompilace pod FreeBSD x86-64 (od-komentovat radky nize)
      # x86 (i386, 32-bit):
        #CC='clang -m32 '$cc_param
      # AArch64 (".../XX.X-RELEASE/..." -> XX.X upravit dle cisla vydani FreeBSD):
        #fetch https://download.freebsd.org/ftp/releases/arm64/XX.X-RELEASE/base.txz
        #mkdir -p /opt/sysroot-aarch64
        #tar -xf base.txz --strip-components=1 -C /opt/sysroot-aarch64
        # "...-freebsdXX.X --sysroot=/..." -> XX.X upravit dle cisla vydani FreeBSD
        #CC='clang --target=aarch64-unknown-freebsdXX.X --sysroot=/opt/sysroot-aarch64'


# korenovy adresar se zdrojovymi kody
  src_dir=$(pwd)'/source'

# korenovy adresar pro binarni soubory
  out_dir=$(pwd)'/bin'


# oramovani (pouze pro vystup skriptu)
  oramovani='----------------------------------'


######################################


clear

echo $oramovani
echo 'SESTAVUJI - Vypis chyb a udalosti:'
echo $oramovani
echo ''

# vytvori adresar bin pro vystupy
  mkdir -p $out_dir
# zkopiruje slozku data do slozky bin
  echo "Nahrazeni puvodnich souboru [y/N]:"
  cp -Ri $src_dir'/data' $out_dir
# zkopiruje info a napovedu do slozky bin
  cp $src_dir'/../res/readme.md' $out_dir
  cp $src_dir'/../res/napoveda.md' $out_dir

# kompilace jednotlivych souboru

# korenovy adresar
  cd $src_dir
  ${CC} -c *.c
  mv *.o $out_dir
# slozka game
  cd $src_dir'/game'
  ${CC} -c *.c
  mv *.o $out_dir
# slozka game/game_tui
  cd $src_dir'/game/game_tui'
  ${CC} -c *.c
  mv *.o $out_dir
# slozka help
  cd $src_dir'/help'
  ${CC} -c *.c
  mv *.o $out_dir
# slozka libs
  cd $src_dir'/libs'
  ${CC} -c *.c
  mv *.o $out_dir
# slozka menu
  cd $src_dir'/menu'
  ${CC} -c *.c
  mv *.o $out_dir
# slozka stats
  cd $src_dir'/stats'
  ${CC} -c *.c
  mv *.o $out_dir
# slozka tui
  cd $src_dir'/tui'
  ${CC} -c *.c
  mv *.o $out_dir

# sestaveni spustitelneho souboru
  cd $out_dir
  ${CC} *.o -o $bin_nazev
  rm *.o


# informace o vytvorene binarce
  echo ''
  echo $oramovani
  echo ''
  echo "Informace o vytvorenem souboru [file ${bin_nazev}]:"
  echo ''
  file -b $out_dir/$bin_nazev | sed 's/, */,\n/g'
  echo ''

# spusteni sestaveneho programu
  echo $oramovani
  echo ''
  echo "Spoustim [./${bin_nazev} -v]:"
  echo ''

  $out_dir/$bin_nazev -v


# vyckani na stisk klavesy
  echo ''
  echo $oramovani
  echo ''
  echo '(stiskni Enter...)'
  read INPUT
