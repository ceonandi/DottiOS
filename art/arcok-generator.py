# DottiOS "Gel" emoji: original drawings, built from shared parts so every face matches
import os,shutil
OUT='dottimoji-gel'; shutil.rmtree(OUT,ignore_errors=True); os.makedirs(OUT)
INK='#3B1B2E'; INK2='#5A2C42'
HEAD={'y':('#FFE668','#FFCA2F','#FFA41F','#EE7C12'),'r':('#FF9A7A','#FF4D3D','#E3203A','#B80F38'),'g':('#DDF28A','#9BD648','#5DB43A','#3A8C36'),
 'b':('#BFEFFF','#62C4FF','#2F8DF5','#1E62D0'),'p':('#D9B8FF','#A06BFF','#7438E8','#4F1FB8'),'h':('#FFC07A','#FF7A3C','#F0402E','#C41F33'),'s':('#CFE6FF','#F7E08A','#FFB52B','#F07A12'),'w':('#FFFFFF','#EEF1FB','#C9D1EA','#9AA6CC')}
def defs(h):
    a,b,c,d=HEAD[h]
    return (f'<defs><radialGradient id="h" cx=".42" cy=".3" r=".78"><stop offset="0" stop-color="{a}"/><stop offset=".42" stop-color="{b}"/><stop offset=".82" stop-color="{c}"/><stop offset="1" stop-color="{d}"/></radialGradient>'
    '<linearGradient id="s" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#fff" stop-opacity=".85"/><stop offset="1" stop-color="#fff" stop-opacity="0"/></linearGradient>'
    f'<radialGradient id="e" cx=".5" cy=".75" r=".75"><stop offset="0" stop-color="#8A4A63"/><stop offset=".55" stop-color="{INK2}"/><stop offset="1" stop-color="{INK}"/></radialGradient>'
    '<linearGradient id="m" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#5A0F2C"/><stop offset="1" stop-color="#8E1C3E"/></linearGradient>'
    '<linearGradient id="t" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#FF6F8E"/><stop offset="1" stop-color="#FF9DB0"/></linearGradient>'
    '<radialGradient id="c"><stop offset="0" stop-color="#FF5C6E" stop-opacity=".6"/><stop offset="1" stop-color="#FF5C6E" stop-opacity="0"/></radialGradient>'
    '<linearGradient id="d" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#C6F0FF"/><stop offset="1" stop-color="#2E9BFF"/></linearGradient>'
    '<linearGradient id="k" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#FF7D92"/><stop offset=".5" stop-color="#FF3357"/><stop offset="1" stop-color="#D30F45"/></linearGradient>'
    '<linearGradient id="o" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#FFF3A8"/><stop offset=".5" stop-color="#FFC629"/><stop offset="1" stop-color="#F08A12"/></linearGradient>'
    '<linearGradient id="n" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#4A5378"/><stop offset=".5" stop-color="#1E2440"/><stop offset="1" stop-color="#0F1328"/></linearGradient></defs>')
def head(): return ('<circle cx="64" cy="64" r="58" fill="url(#h)"/><path d="M19 80A48 48 0 0 0 109 80A52 50 0 0 1 19 80Z" fill="#fff" opacity=".13"/>'
    '<ellipse cx="64" cy="33" rx="44" ry="25" fill="url(#s)" opacity=".48"/>')
def ln(p,w=6.5,c=INK,x=''): return f'<path d="{p}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"{x}/>'
def eye(x,y=54,rx=9.2,ry=12.6): return f'<ellipse cx="{x}" cy="{y}" rx="{rx}" ry="{ry}" fill="url(#e)"/><circle cx="{x-2.6}" cy="{y-ry*.42:.1f}" r="{rx*.38:.1f}" fill="#fff"/><circle cx="{x+2.8}" cy="{y+ry*.4:.1f}" r="{rx*.18:.1f}" fill="#fff" opacity=".7"/>'
L,R=42,86
def both(f): return f(L)+f(R)
HEART='M0 14C-22 1 -17 -13 -8 -13C-3 -13 0 -9 0 -7C0 -9 3 -13 8 -13C17 -13 22 1 0 14Z'
STAR='M0 -15L4.5 -5.2L15 -4.2L7 3L9.4 13.5L0 8L-9.4 13.5L-7 3L-15 -4.2L-4.5 -5.2Z'
def at(s,x,y,k=1,r=0): return f'<g transform="translate({x} {y}) rotate({r}) scale({k})">{s}</g>'
H1=f'<path d="{HEART}" fill="url(#k)"/><ellipse cx="-8" cy="-7.5" rx="4" ry="2.4" transform="rotate(-35 -8 -7.5)" fill="#fff" opacity=".65"/>'
E={ 'dot':both(eye),'big':both(lambda x:eye(x,54,12.5,15)),'sm':both(lambda x:eye(x,55,6,7.5)),
 'up':both(lambda x:ln(f'M{x-11} 58Q{x} 42 {x+11} 58')),'dn':both(lambda x:ln(f'M{x-11} 52Q{x} 63 {x+11} 52')),
 'sq':ln('M31 46L50 55L32 63')+ln('M97 46L78 55L96 63'),'wink':eye(L)+ln('M75 57Q86 46 97 57'),
 'heart':both(lambda x:at(H1,x,54,1.15)),'star':both(lambda x:at(f'<path d="{STAR}" fill="#FFF3B0" stroke="#D4560A" stroke-width="3" stroke-linejoin="round"/>',x,54,1.1)),
 'x':both(lambda x:ln(f'M{x-8} 46L{x+8} 62M{x+8} 46L{x-8} 62')),'flat':both(lambda x:ln(f'M{x-10} 55H{x+10}')),
 'wide':both(lambda x:f'<circle cx="{x}" cy="54" r="14" fill="#fff"/>'+eye(x,54,5.5,6.5)),'roll':both(lambda x:f'<circle cx="{x}" cy="54" r="14" fill="#fff"/>'+eye(x+2,46,6,6.5)),
 'side':both(lambda x:f'<ellipse cx="{x}" cy="54" rx="14" ry="12" fill="#fff"/>'+eye(x-6,55,6,7.5)),
 'half':both(lambda x:f'<path d="M{x-14} 52H{x+14}A14 13 0 0 1 {x-14} 52Z" fill="#fff"/><path d="M{x-6} 52H{x+7}A6.5 9 0 0 1 {x-6} 52Z" fill="{INK}"/>'+ln(f'M{x-14} 51H{x+14}',5.5)),
 'spiral':both(lambda x:ln(f'M{x} 54c3 -4 8 0 5 5c-4 6 -14 2 -12 -6c2 -10 18 -10 20 2',4)),
 'zany':f'<circle cx="42" cy="52" r="16" fill="#fff"/>'+eye(45,54,6.5,7.5)+f'<circle cx="86" cy="56" r="11" fill="#fff"/>'+eye(83,54,5,6),
 'shade':'<path d="M14 42Q64 34 114 42L112 50Q108 74 88 74Q70 74 67 52H61Q58 74 40 74Q20 74 16 50Z" fill="url(#n)"/><path d="M24 46L44 45L30 66Q22 60 24 46ZM76 45L94 45L82 66Q74 60 76 45Z" fill="#8EA2FF" opacity=".55"/>',
 'glass':both(lambda x:eye(x,55,7,9)+f'<circle cx="{x}" cy="55" r="19" fill="#BFE6FF" opacity=".28"/><circle cx="{x}" cy="55" r="19" fill="none" stroke="{INK}" stroke-width="5"/>')+ln('M61 53Q64 50 67 53',5),'none':''}
B={'':'','sad':ln('M29 38Q38 31 47 31',5)+ln('M99 38Q90 31 81 31',5),'mad':ln('M28 34L52 45',7)+ln('M100 34L76 45',7),'up':ln('M31 33Q42 25 53 32',5)+ln('M97 33Q86 25 75 32',5),'one':ln('M30 40H52',5)+ln('M75 33Q86 23 98 31',5)}
def openm(x0,x1,y,b): 
    m=(x0+x1)/2; return f'<path d="M{x0} {y}Q{m} {y+6} {x1} {y}Q{x1-1} {b} {m} {b}Q{x0+1} {b} {x0} {y}Z" fill="url(#m)"/>'
TEETH='<path d="M35 76Q64 82 93 76L90 85Q64 90 38 85Z" fill="#fff"/>'
M={'big':openm(32,96,74,110)+TEETH+'<ellipse cx="64" cy="102" rx="17" ry="7" fill="url(#t)"/>','open':openm(40,88,76,104)+'<ellipse cx="64" cy="98" rx="13" ry="5.5" fill="url(#t)"/>',
 'smile':ln('M42 79Q64 97 86 79'),'soft':ln('M48 82Q64 92 80 82'),'flat':ln('M45 86H83'),'frown':ln('M45 92Q64 76 83 92'),'big_frown':ln('M40 96Q64 72 88 96'),'small_f':ln('M52 89Q64 81 76 89'),
 'smirk':ln('M46 86Q68 92 86 77'),'skew':ln('M45 91L83 83'),'o':'<ellipse cx="64" cy="88" rx="8" ry="10" fill="url(#m)"/>','oo':'<ellipse cx="64" cy="90" rx="14" ry="18" fill="url(#m)"/><ellipse cx="64" cy="101" rx="9" ry="5" fill="url(#t)"/>',
 'wave':ln('M40 88q6 -8 12 0t12 0t12 0t12 0'),'teeth':'<rect x="35" y="75" width="58" height="23" rx="11.5" fill="#fff" stroke="'+INK+'" stroke-width="5"/>'+ln('M37 86.500H91M50 77V96M64 77V96M78 77V96',3,'#C9CFE6'),
 'kiss':ln('M62 76Q74 78 66 84Q75 88 62 93'),'cry':'<path d="M38 100Q40 76 64 76Q88 76 90 100Q64 92 38 100Z" fill="url(#m)"/><path d="M46 96Q64 88 82 96Q64 92 46 96Z" fill="url(#t)"/>',
 'tongue':openm(38,90,76,98)+'<path d="M52 86Q64 82 76 86V99A12 13 0 0 1 52 99Z" fill="url(#t)"/>'+ln('M64 89V100',2.5,'#E04A6E'),'yum':ln('M40 78Q62 98 84 80')+'<path d="M72 88Q80 82 87 78Q96 92 84 97Q75 98 72 88Z" fill="url(#t)"/>',
 'zip':ln('M36 86H92',9,'#AEB8D6')+ln('M40 86H88',3,'#5B6690',' stroke-dasharray="1 7"')+'<rect x="82" y="80" width="13" height="18" rx="5" fill="#DCE2F4" stroke="#7D88B0" stroke-width="2.500"/>','none':'',
 'money':openm(38,90,75,100)+'<rect x="50" y="84" width="28" height="30" rx="5" fill="#3FC37A"/><circle cx="64" cy="99" r="8" fill="#DDF8E6"/>'+ln('M64 94V104',3,'#239A58'),
 'sick':'<path d="M44 78Q64 70 84 78V92H44Z" fill="url(#m)"/><path d="M47 82Q64 76 81 82V106Q81 118 72 114Q64 124 56 115Q47 118 47 106Z" fill="#7FD12E"/><path d="M53 88V103" stroke="#C9F58A" stroke-width="5" stroke-linecap="round"/>'}
DROP='<path d="M0 -14C8 -4 11 1 11 7A11 11 0 0 1 -11 7C-11 1 -8 -4 0 -14Z" fill="url(#d)"/><ellipse cx="-4" cy="7" rx="2.600" ry="4" fill="#fff" opacity=".8"/>'
CH='<circle cx="26" cy="76" r="15" fill="url(#c)"/><circle cx="102" cy="76" r="15" fill="url(#c)"/>'
def glove(x,y,r=0): return at('<path d="M-9 26Q-20 16 -15 2L-9 -14Q-4 -20 1 -14L-2 0H19Q26 3 20 9Q25 13 19 17Q21 23 14 25Q6 33 -9 26Z" fill="url(#o)" stroke="#D9720F" stroke-width="3" stroke-linejoin="round"/>',x,y,1,r)
HAND='<path d="M-12 22Q-17 4 -12 -12Q-10 -20 -5 -14V-22Q-1 -29 4 -22V-15Q9 -20 12 -12Q17 6 10 22Q0 30 -12 22Z" fill="url(#o)" stroke="#D9720F" stroke-width="3" stroke-linejoin="round"/>'
X={'':'','ch':CH,'hands':at(HAND,20,92,1.05,14)+at(HAND,108,92,1.05,-14),'tears':at(DROP,14,70,1.25,24)+at(DROP,114,70,1.25,-24),'tear':at(DROP,92,84,1.1),'sweat':at(DROP,104,30,1.1,-12),'flood':'<path d="M33 62H51V116Q42 122 33 112ZM77 62H95V112Q86 122 77 116Z" fill="url(#d)" opacity=".92"/>',
 'halo':'<ellipse cx="64" cy="12" rx="36" ry="9" fill="none" stroke="url(#o)" stroke-width="7"/>','horns':'<path d="M22 34Q8 20 14 3Q24 16 42 18ZM106 34Q120 20 114 3Q104 16 86 18Z" fill="url(#h)"/>',
 'z':ln('M88 14H106L88 34H106',6,'#3E8BFF')+ln('M108 38H120L108 51H120',4.500,'#7CB6FF'),'party':at('<path d="M0 -34L21 16Q0 24 -21 16Z" fill="#7B45F5"/><path d="M-4 -24L2 19Q-12 20 -20 15Z" fill="#AB84FF"/><circle cx="5" cy="2" r="4.500" fill="#FFD23F"/><circle cx="-8" cy="8" r="4.500" fill="#FF6FA5"/><circle cy="-34" r="8" fill="#FFD23F"/>',92,26,1,28)+'<circle cx="14" cy="30" r="6" fill="#FF4F86"/><circle cx="36" cy="9" r="5" fill="#2BC4A4"/><rect x="112" y="62" width="11" height="11" rx="3" transform="rotate(24 117 67)" fill="#3D9BFF"/>',
 'mask':'<path d="M28 74Q64 62 100 74V94Q88 114 64 114Q40 114 28 94Z" fill="#F4F8FF"/><path d="M28 74L8 62M100 74L120 62M29 94L14 92M99 94L114 92" stroke="#DCE6F7" stroke-width="5"/>'+ln('M40 84Q64 76 88 84M42 97Q64 90 86 97',3,'#B9C9E8'),
 'therm':at('<rect x="-4.500" y="-26" width="9" height="40" rx="4.500" fill="#fff" stroke="#9AA6CC" stroke-width="2.500"/><circle cy="16" r="8" fill="#FF3B4E"/><path d="M0 -8V14" stroke="#FF3B4E" stroke-width="4"/>',92,96,1,-128),
 'think':glove(44,96,8),'shh':'<rect x="57" y="68" width="15" height="40" rx="7.500" fill="url(#o)" stroke="#D9720F" stroke-width="3"/>'+glove(64,112,0),'hearts':at(H1,16,28,1.05,-16)+at(H1,110,20,1.3,14)+at(H1,112,98,.95,8),'puff':at(H1,104,88,1.05,10),
 'steam':'<path d="M34 92q-14 -6 -20 4q-14 0 -10 12q8 8 18 2q12 2 12 -18ZM94 92q14 -6 20 4q14 0 10 12q-8 8 -18 2q-12 2 -12 -18Z" fill="#fff" stroke="#CBD6F0" stroke-width="2.500"/>','boom':'<path d="M28 34Q20 14 40 14Q50 -3 66 8Q86 -3 92 14Q112 14 102 34Q84 26 64 30Q44 26 28 34Z" fill="url(#o)" stroke="#F0602A" stroke-width="3.500"/>',
 'snow':ln('M12 10V30M3 15L21 25M21 15L3 25M116 92V112M107 97L125 107M125 97L107 107',4,'#4FB4FF')+'<path d="M26 98H52L47 122L42 106L36 128L32 106Z" fill="#E6F8FF" stroke="#9AD4FF" stroke-width="2.500" stroke-linejoin="round"/>','cap':'<path d="M12 42Q20 6 64 6Q108 6 116 42Q64 26 12 42Z" fill="#A8622A"/><path d="M4 44Q64 20 124 44Q120 54 104 48Q64 34 24 48Q8 54 4 44Z" fill="#7E421A"/><path d="M28 28Q38 14 58 12" stroke="#D99350" stroke-width="5" stroke-linecap="round" fill="none"/>',
 'mono':'<circle cx="86" cy="54" r="19" fill="#CDEBFF" opacity=".35"/><circle cx="86" cy="54" r="19" fill="none" stroke="#D08A1C" stroke-width="5"/>'+ln('M104 60Q112 84 104 104',3,'#D08A1C'),'bandage':'<path d="M10 44Q40 8 84 9L96 16Q50 18 18 62Z" fill="#fff" stroke="#D3DCF0" stroke-width="2.500"/>'}
F='''1f600 dot . big ch|1f603 dot up big .|1f604 up . big ch|1f601 up . teeth ch|1f606 sq . big .|1f605 up . big sweat|1f602 up . big tears|1f642 dot . smile .|1f643 dot . smile .|1f609 wink . smile ch|1f60a up . smile ch|1f607 up . smile halo
1f970 up . smile hearts|1f60d heart . big .|1f929 star . big .|1f618 wink . kiss puff|1f617 dot . kiss .|1f61a dn . kiss ch|1f619 up . kiss ch|1f60b up . yum .|1f61b dot . tongue .|1f61c wink . tongue .|1f92a zany . tongue .|1f61d sq . tongue .
1f911 up . money .|1f914 dot one skew think|1f92b dn . none shh|1f910 dot . zip .|1f928 dot one flat .|1f610 dot . flat .|1f611 flat . flat .|1f636 dot . none .|1f60f side one smirk .|1f612 side . small_f .|1f644 roll . flat .|1f62c dot . teeth .
1f60c dn . soft ch|1f614 dn sad small_f .|1f62a dn sad small_f tear|1f634 dn . o z|1f637 dn . none mask|1f912 half sad small_f therm|1f915 sm sad small_f bandage|1f974 half one wave ch|1f635 x . o .|1f92f wide up oo boom|1f920 dot . big cap|1f973 up . big party
1f60e shade . smile .|1f913 glass . big .|1f9d0 dot one small_f mono|1f615 dot . skew .|1f61f dot sad frown .|1f641 dot . frown .|1f62e dot . o .|1f62f dot up o .|1f632 wide up oo .|1f633 wide up flat ch|1f97a big sad small_f ch|1f979 big sad soft ch
1f626 dot sad oo .|1f627 wide sad oo .|1f628 wide sad oo sweat|1f630 dot sad oo sweat|1f625 dot sad small_f sweat|1f622 dot sad frown tear|1f62d dn sad cry flood|1f631 wide sad oo hands|1f616 sq . wave .|1f623 sq . frown .|1f61e dn sad frown .|1f629 dn sad cry .
1f62b sq . cry .|1f971 dn . oo .|1f624 dn mad frown steam|1f621 dot mad frown .|1f620 dot mad frown .|1f92c dot mad teeth .|1f608 dot mad smile horns|1f47f dot mad frown horns|1f922 half sad wave .|1f92e sq . sick .|1f975 half sad tongue sweat|1f976 wide sad teeth snow'''
FIT={'tears':(.88,0,0),'hearts':(.84,0,2),'puff':(.93,-3,-2),'party':(.84,-4,8),'halo':(.93,0,3),'horns':(.94,0,4),'shh':(.86,0,-9),'think':(.93,0,-3),'snow':(.9,0,0),'steam':(.88,0,0),'cap':(.94,0,2),'boom':(.9,0,5),'mask':(.96,0,0),'z':(.9,-5,5),'bandage':(.95,0,1),'hands':(.9,0,-2),'sweat':(.96,-1,1)}
COL={'1f621':'r','1f92c':'r','1f608':'p','1f47f':'p','1f922':'g','1f92e':'g','1f975':'h','1f976':'b','1f631':'s'}
order=[]
def save(c,s):
    import re
    s=re.sub(r'(\d+\.\d*?[1-9])0+\b',r'\1',s); pre='g'+c.replace('-','')
    for i in 'hsemtcdkon': s=s.replace(f'id="{i}"',f'id="{pre}{i}"').replace(f'url(#{i})',f'url(#{pre}{i})')
    for i in 'hsemtcdkon':
        if f'url(#{pre}{i})' not in s: s=re.sub(rf'<(linear|radial)Gradient id="{pre}{i}".*?</\1Gradient>','',s)
    open(f'{OUT}/{c}.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 128 128">{s}</svg>'); order.append(c)
for row in F.replace('\n','|').split('|'):
    c,e,b,m,x=row.split(); b='' if b=='.' else b; x='' if x=='.' else x
    back=X['horns'] if x=='horns' else ''; top='' if x=='horns' else X[x]
    face=(top if x=='ch' else '')+E[e]+B[b]+M[m]
    if c=='1f643': face=f'<g transform="rotate(180 64 64)">{face}</g>'
    body=back+head()+face+('' if x=='ch' else top)
    k=FIT.get(x)
    if k: body=f'<g transform="translate({64-64*k[0]+k[1]:.1f} {64-64*k[0]+k[2]:.1f}) scale({k[0]})">{body}</g>'
    save(c,defs(COL.get(c,'y'))+body)
# hearts
HC={'2764':('#FF8A9C','#FF3357','#C80C42'),'1f9e1':('#FFC78A','#FF8A2B','#E05A0C'),'1f49b':('#FFF1A0','#FFCF2E','#EE9A0E'),'1f49a':('#A5F0B8','#35C76A','#148A48'),'1f499':('#A8DBFF','#2F8DF5','#1552C4'),'1f49c':('#DDBDFF','#9A5CFF','#5E24CC'),'1f90e':('#D9A273','#9A5A2C','#64330F'),'1f5a4':('#7B86AE','#2B3154','#0E1226'),'1f90d':('#FFFFFF','#E6ECFA','#9EACD0'),'1fa77':('#FFD3E4','#FF86B5','#E34E8C'),'1fa75':('#D6F5FF','#72CDF7','#2F97D4'),'1fa76':('#E4E8F2','#A9B2C8','#6F7A97')}
BH='M64 116C-20 66 2 14 34 14C50 14 61 25 64 36C67 25 78 14 94 14C126 14 148 66 64 116Z'
def heart(c,g=None):
    a,b,d=HC[c]; return (f'<defs><linearGradient id="h" x1=".3" y1="0" x2=".7" y2="1"><stop offset="0" stop-color="{a}"/><stop offset=".5" stop-color="{b}"/><stop offset="1" stop-color="{d}"/></linearGradient><linearGradient id="s" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#fff" stop-opacity=".8"/><stop offset="1" stop-color="#fff" stop-opacity="0"/></linearGradient></defs>',
      f'<path d="{BH}" fill="url(#h)"/><path d="M17 52C15 32 24 21 35 21C47 21 55 29 58 39C46 33 29 37 17 52Z" fill="url(#s)"/><path d="M72 40C76 28 84 21 94 21C102 21 108 26 111 34C98 28 84 30 72 40Z" fill="url(#s)" opacity=".7"/><path d="M36 94Q54 109 64 113Q76 107 94 92Q78 101 64 103Q50 102 36 94Z" fill="#fff" opacity=".22"/>')
for c in HC: save(c,''.join(heart(c)))
d,h=heart('1fa77'); save('1f495',d+at(h,4,26,.68,-10)+at(h,58,10,.5,12)); d,h=heart('2764'); save('1f494',d+h+ln('M64 34L52 54L72 68L56 86L66 114',8,'#fff'))
d,h=heart('1fa77'); save('1f496',d+at(h,6,12,.9)+at(f'<path d="M0 -14Q2 -2 14 0Q2 2 0 14Q-2 2 -14 0Q-2 -2 0 -14Z" fill="#FFD84F"/>',108,22,1.1)+at(f'<path d="M0 -14Q2 -2 14 0Q2 2 0 14Q-2 2 -14 0Q-2 -2 0 -14Z" fill="#FFD84F"/>',20,98,.8))
d,h=heart('1f499'); d2,h2=heart('1fa77'); save('1f49e',d2+'<g transform="translate(5 5) scale(.92)">'+at(h2,30,34,.66)+ln('M14 76A54 54 0 0 1 40 16M114 54A54 54 0 0 1 86 114',7,'#FF5C97')+at(h2,82,-4,.34)+at(h2,2,86,.34)+'</g>')
open('order.txt','w').write(' '.join(order)); print(len(order),len(set(order)))
