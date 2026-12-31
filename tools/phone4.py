# the phone version with a real card and a USB drive: photos, delete, restore, zip, unzip, edit a text file
import shutil,os,subprocess,sys; sys.path.insert(0,'tools')
from phone import *
R='/tmp/real/'; shutil.rmtree('/tmp/fp',ignore_errors=True); os.makedirs('/tmp/fp/sd/DCIM/Camera'); os.makedirs('/tmp/fp/sd/Android/data'); os.makedirs('/tmp/fp/usb')
for a,b in (('Trip/sunset.jpg','sd/DCIM/Camera/sunset.jpg'),('Trip/Beach/sea.jpg','sd/DCIM/Camera/sea.jpg'),('dog.png','sd/dog.png'),('notes.txt','sd/notes.txt'),('pack.zip','sd/pack.zip'),('dog.png','usb/usbdog.png')): shutil.copy(R+a,'/tmp/fp/'+b)
op=lambda: drag(180,300,180,520,1000)
s=['w 5200']+tap(180,H-128,1300)
for i in range(4): s+=tap(180,H-52,900)
s+=tap(180,H-290,1200)+tap(180,H-44,1200)+tap(180,H-33,1200)+tap(180,H-74,6000)
row=lambda r:134+6+66*r+29
FILES=['w 200']+drag(300,200,60,200)+drag(300,200,60,200)+tap(57,95,1400)          # third home page, first icon
SD=FILES+tap(180,270,1500)
s+=SD+tap(150,row(1),900)+tap(150,row(0),2500)+shot('0')+tap(150,row(1),2500)+shot('1')+tap(34,62,900)          # DCIM, Camera, a photo
s+=tap(34,62,900)+tap(34,62,900)                                                                             # back to the card
s+=tap(318,row(4),600)+tap(42+69*4,H-60,1000)+shot('2')                                                    # delete notes.txt
s+=tap(150,row(4),900)+tap(255,H-84,3000)+shot('3')                                                         # unpack pack.zip
s+=['w 4000']+tap(318,row(4),600)+tap(42+69*3,H-60,700)+tap(180,H-145,3000)+['w 4000']+shot('4')          # zip dog.png
s+=tap(318,row(5),500)+tap(42,H-60,900)+tap(34,62,900)+shot('5')+tap(180,372,900)+tap(235,H-54,2500)+['w 4500']+shot('6')+tap(34,62,900)   # copy dog.zip to USB
s+=tap(300,555,1200)+tap(150,row(0),700)+tap(95,H-54,1500)+shot('7')
s+=['w 1500']; run(s,{'USB':'1'}); sheet('01234567','/tmp/w/a.png'); print(subprocess.run('find /tmp/fp/sd /tmp/fp/usb | sort; tail -3 /tmp/fp/sd/DottiOS/log.txt',shell=True,capture_output=True,text=True).stdout)
