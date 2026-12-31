import sys,subprocess,shutil,os; sys.path.insert(0,'tools'); from phone import *
up=drag(180,600,180,250)
s=['w 3800']+shot('1')+up+shot('2')+['p 1100','w 700']+tap(180,344,3000)          # restart
r=run(s); assert 'reboot call 1234567' in r
s=['w 3800']+up+['p 1100','w 700']+tap(180,240,3000); r=run(s); assert 'reboot call 4321fedc' in r
# screenshot, export from gallery, backup and restore, exFAT card
s=['w 3800']+up+['p 1100','w 700']+tap(180,554,1600)+shot('3')+tap(50,60,1200)+tap(70,170,500)+shot('4')+tap(221,H-86,1500)+shot('5')+drag(180,H-4,180,H-300)
s+=tap(303,H-115,1300)+drag(180,700,180,100,1200)+tap(100,660,900)+shot('6'); r=run(s,{'EXFAT':'1'}); assert 'sdfat' in r
os.system('ls -l /tmp/fp/sd/DottiOS /tmp/fp/sd/DottiOS/Export')
r=run(['w 3800']+up+shot('7'),{'NOCARD':'1'}); sheet('1234567','/tmp/ph.png')
