#!/bin/bash
# Takes an open-source Android system image that anyone can install (a GSI, built by TrebleDroid from AOSP) and puts DottiOS in it
# as part of the system and as the home screen. Nothing else in the image is changed. It only makes a file: it never touches a phone.
set -euxo pipefail
# The A13 is sold with 32-bit Android on a 64-bit kernel, some builds may differ, so both kinds are made. DottiOS tells which one a phone needs.
V=$(sed 's/^v//; s/\.[0-9]*$//' app-version.txt); BITS=$1; case $BITS in 32) KIND=arm32_binder64;; 64) KIND=arm64;; esac
# Android 15 on purpose: the A13's own kernel is 4.19 and Android 16's network loader asks for 5.4, so a 16 image would most likely never finish starting
TAG=${TAG:-ci-20250415}; REPO=TrebleDroid/treble_experimentations; mkdir -p out m
gh api repos/$REPO/releases/tags/$TAG --jq '.assets[]|.name+" "+(.size|tostring)' | tee out/base-files.txt
N=$(gh api repos/$REPO/releases/tags/$TAG --jq '.assets[].name' | grep -E -- "td-$KIND(-ab)?-vanilla\.img\.xz$" | head -1); [ -n "$N" ]
gh release download $TAG -R $REPO -p "$N" -O base.img.xz --clobber; sha256sum base.img.xz | tee -a out/base-sha256.txt; echo "$REPO $TAG $N" | tee -a out/base.txt
xz -dT0 base.img.xz; file base.img | tee -a out/base.txt
if file base.img | grep -qi sparse; then simg2img base.img raw.img; mv raw.img base.img; fi
A=$(stat -c %s DottiOS.apk); [ "$A" -gt 1000000 ]
file base.img | grep -qE 'ext[234] filesystem'
e2fsck -fy base.img || [ $? -le 2 ]
truncate -s $(( $(stat -c %s base.img) + 400*1024*1024 )) base.img; resize2fs base.img; e2fsck -fy -E unshare_blocks base.img || [ $? -le 2 ]
sudo mount -o loop,rw base.img m; R=m/system; sudo test -f $R/build.prop; sudo grep -E 'ro.build.version.(release|security_patch)=|ro.system.build.fingerprint=' $R/build.prop | tee -a out/base.txt
put(){ # file, place, rights, a file next to it whose security label is right
  sudo install -D -o root -g root -m $3 $1 $R/$2; sudo setfattr -n security.selinux -v "$(sudo getfattr --only-values -n security.selinux $4 | tr -d '\0')" $R/$2; }
L=$R/framework/framework-res.apk
sudo mkdir -p $R/priv-app/DottiOS; sudo chmod 755 $R/priv-app/DottiOS; sudo setfattr -n security.selinux -v u:object_r:system_file:s0 $R/priv-app/DottiOS
put DottiOS.apk priv-app/DottiOS/DottiOS.apk 644 $L
put a13/privapp-permissions-dottios.xml etc/permissions/privapp-permissions-dottios.xml 644 $L
put a13/dottios.sh bin/dottios-home.sh 755 $L
python3 a13/boot.py bootanimation.zip; put bootanimation.zip media/bootanimation.zip 644 $L
# the image has its own helper that runs after the start; DottiOS's line goes at its end
S=$(sudo find $R/bin $R/etc -name 'phh-on-boot.sh' | head -1); [ -n "$S" ]; X=$(sudo getfattr --only-values -n security.selinux $S | tr -d '\0'); sudo tail -c 400 $S
sudo sh -c "sed -i '/^exit 0\$/d' $S; printf '\n# DottiOS\nsh /system/bin/dottios-home.sh &\n' >> $S"; sudo setfattr -n security.selinux -v "$X" $S; sudo sh -n $S
sudo find $R/priv-app/DottiOS $R/bin/dottios-home.sh $R/etc/permissions/privapp-permissions-dottios.xml $R/media/bootanimation.zip $S -exec getfattr -n security.selinux {} + -exec ls -ldn {} + 2>&1 | tee out/added-$BITS.txt
sudo cmp DottiOS.apk $R/priv-app/DottiOS/DottiOS.apk
# Android's own phone app stays in the image: emergency calls go through it
sudo find m -iname '*dialer*.apk' | tee -a out/base.txt | grep -q .
sudo umount m; e2fsck -fy base.img || [ $? -le 1 ]; resize2fs -M base.img; e2fsck -fn base.img
# the check that would have caught it: what kernel does this Android ask for?
mkdir -p ap; C=$(debugfs -R 'ls /system/apex' base.img 2>/dev/null | tr ' ' '\n' | grep -m1 tethering); debugfs -R "dump /system/apex/$C ap/t" base.img 2>/dev/null; (cd ap && unzip -qo t && { [ -f original_apex ] && unzip -qo original_apex || true; }); debugfs -R 'dump /bin/netbpfload ap/nb' ap/apex_payload.img 2>/dev/null; strings ap/nb | grep -i 'requires kernel' | tee -a out/base.txt; ! strings ap/nb | grep -q 'requires kernel 5'; rm -rf ap
truncate -s %4096 base.img; mv base.img DottiOS-$V-A13-system-${BITS}bit.img; ls -l DottiOS-$V-A13-system-${BITS}bit.img | tee -a out/image.txt; sha256sum DottiOS-$V-A13-system-${BITS}bit.img | tee -a out/sha256.txt
xz -T0 -6 DottiOS-$V-A13-system-${BITS}bit.img; ls -l *.xz | tee -a out/image.txt; [ $(stat -c %s DottiOS-$V-A13-system-${BITS}bit.img.xz) -lt 2000000000 ]
