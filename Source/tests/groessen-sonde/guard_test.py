# Spiegelt EncodedParamsTooLarge aus puzzle.goc und die Grenzen aus build.pl;
# prueft: alle 329 Vorgaben kommen durch, Riesenfelder werden abgelehnt.
import re
caps={'blackbox':(400,20),'bridges':(450,21),'cube':(64,8),'dominosa':(121,11),'fifteen':(256,16),'filling':(260,20),'flip':(100,10),'flood':(1024,32),'galaxies':(225,15),'guess':(64,12),'inertia':(640,28),'keen':(81,9),'lightup':(400,20),'loopy':(200,16),'magnets':(180,14),'map':(1500,42),'mines':(700,36),'mosaic':(2500,50),'net':(286,18),'netslide':(100,10),'palisade':(270,18),'pattern':(900,30),'pearl':(100,12),'pegs':(81,9),'range':(352,23),'rect':(361,19),'samegame':(1200,40),'signpost':(100,10),'singles':(289,17),'sixteen':(100,10),'slant':(240,17),'solo':(25,9),'tents':(225,15),'towers':(81,9),'tracks':(441,21),'twiddle':(144,12),'undead':(54,9),'unequal':(100,10),'unruly':(400,20),'untangle':(2500,50)}
title2name={'Black Box':'blackbox','Bridges':'bridges','Cube':'cube','Dominosa':'dominosa','Fifteen':'fifteen','Filling':'filling','Flip':'flip','Flood':'flood','Galaxies':'galaxies','Guess':'guess','Inertia':'inertia','Keen':'keen','Light Up':'lightup','Loopy':'loopy','Magnets':'magnets','Map':'map','Mines':'mines','Mosaic':'mosaic','Net':'net','Netslide':'netslide','Palisade':'palisade','Pattern':'pattern','Pearl':'pearl','Pegs':'pegs','Range':'range','Rectangles':'rect','Same Game':'samegame','Signpost':'signpost','Singles':'singles','Sixteen':'sixteen','Slant':'slant','Solo':'solo','Tents':'tents','Towers':'towers','Train Tracks':'tracks','Twiddle':'twiddle','Undead':'undead','Unequal':'unequal','Unruly':'unruly','Untangle':'untangle'}
def too_large(enc,cap):
    maxcells,maxdim=cap
    m=re.search(r'\d+',enc)
    if not m: return False
    a=int(m.group()); rest=enc[m.end():]
    if rest.startswith('j'): b=1; rest=rest[1:]
    else:
        m2=re.match(r'[xhp](\d+)',rest)
        if m2: b=int(m2.group(1)); rest=rest[m2.end():]
        else: b=a
    if a>maxdim or b>maxdim: return True
    if a*b>maxcells: return True
    for num in re.findall(r'\d+',rest.split(':')[0].split('#')[0]):
        if int(num)>10000: return True
    return False
fails=0; total=0
for line in open('presets.tsv'):
    p=line.rstrip('\n').split('\t')
    if len(p)<3: continue
    total+=1
    if too_large(p[2],caps[title2name[p[0]]]):
        print('PRESET ABGELEHNT',p[0],p[1],p[2]); fails+=1
print(f'Vorgaben: {total-fails}/{total} durchgelassen')
tests=[('galaxies','200x15',True),('galaxies','15x15du:123456789012345',False),
('solo','9x9',True),('solo','9jdb',False),('solo','3x3du',False),('solo','5x5',False),
('mosaic','50x50h0',False),('mosaic','100x100h0',True),('untangle','50',False),
('untangle','100',True),('mines','30x16n99',False),('mines','100x100n999',True),
('map','30x25n75dh',False),('map','20x15n100000',True),('fifteen','16x16',False),
('fifteen','100x100',True),('blackbox','w10h10m5M5',False),('guess','c8p5g12Bm',False)]
for g,enc,want in tests:
    got=too_large(enc,caps[g])
    print(g,enc,'abgelehnt' if got else 'ok','PASS' if got==want else 'FAIL')
    fails+= got!=want
print('FEHLER',fails)
