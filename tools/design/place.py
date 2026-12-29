"""Where everything is on the panel, pixels of 1500 x 1012"""
import math
TOP,BOT,SCY=80,678,61; KY=797; RING=47.5; LAB=74; GY=720; LY=925; WY=979; PH=1012
KX=[120+111*i+18*(i//3) for i in range(12)]; _d=(1500-KX[0]-KX[-1])/2; KX=[x+_d for x in KX]
KN=('MUSETTE','BITE','WARM','WOOD','AIR','BUTTONS','BREATH','SHAKE','LIFE','ROOM','SIZE','VOLUME'); GN=('REEDS','BOX','BELLOWS','HALL')
V=(.35,.45,.62,.55,.40,.30,.60,.0,.50,.38,.45,.72); ANG=[math.radians(-135+270*j/18) for j in range(19)]; VAL=[math.radians(-135+270*v) for v in V]
LIT_HOLES=[(i,j) for i,v in enumerate(V) for j in range(19) if v>0 and j<=round(v*18)]
SLOT=(1166,12,1456,46); NAME=(545,30); HX1,HX2=328,366; HY=29
SWT=(('SCALE',897,HY),('HOLD',118,WY),('HIGH',206,WY),('MPE',288,WY)); KEYSLOT=(753,12,853,46); SCALESLOT=(980,12,1120,46)
HEADS=(('KEY',716,HY),('OCT',415,WY),('SAG',655,WY),('AGE',1076,WY),('LEFT HAND',121,LY),('CHORDS',721,LY),('PACE',997,LY),('LEVEL',1203,LY))
WORDS=tuple((t,x,WY) for t,x in (('0',464),('\u22121',504),('\u22122',549),('OFF',714),('LIGHT',781),('MEDIUM',867),('HEAVY',955),('NEW',1144),('OLD',1213),('WORN',1289),('RUIN',1369)))+tuple((t,x,LY) for t,x in (('OFF',217),('SPLIT',282),('LEGATO',364),('WALTZ',450),('TANGO',532),('POLKA',615),('MINE',809),('1',860),('2',894),('3',929),('\xbd',1057),('1',1095),('2',1129),('SOFT',1279),('MID',1343),('LOUD',1408)))
