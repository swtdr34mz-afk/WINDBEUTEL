"""Where everything is on the panel, pixels of 1500 x 1012"""
import math
TOP,BOT,SCY=80,678,61; KY=797; RING=47.5; LAB=74; GY=720; LY=925; WY=979; PH=1012
KX=[120+111*i+18*(i//3) for i in range(12)]; _d=(1500-KX[0]-KX[-1])/2; KX=[x+_d for x in KX]
KN=('MUSETTE','BITE','WARM','WOOD','AIR','BUTTONS','BREATH','SHAKE','LIFE','ROOM','SIZE','VOLUME'); GN=('REEDS','BOX','BELLOWS','HALL')
V=(.35,.45,.62,.55,.40,.30,.60,.0,.50,.38,.45,.72); ANG=[math.radians(-135+270*j/18) for j in range(19)]; VAL=[math.radians(-135+270*v) for v in V]
LIT_HOLES=[(i,j) for i,v in enumerate(V) for j in range(19) if v>0 and j<=round(v*18)]
SLOT=(1166,12,1456,46); NAME=(545,30); HX1,HX2=318,356; HY=29
INST=(('BANDONEON',790),('ACCORDION',930),('BASS',1040))
SWT=(('MPE',148),); HEADS=(('OCT',321,WY),('SAG',591,WY),('TAPE',1049,WY),('LEFT HAND',120,LY),('KEY',712,LY),('PACE',949,LY),('LEVEL',1166,LY)); KEYSLOT=(753,LY-15,869,LY+15)
WORDS=tuple((t,x,WY) for t,x in (('0',371),('\u22121',413),('\u22122',459),('OFF',651),('LIGHT',719),('MEDIUM',806),('HEAVY',895),('OFF',1113),('LIGHT',1182),('WARM',1261),('DARK',1337)))+tuple((t,x,LY) for t,x in (('OFF',209),('SPLIT',275),('LEGATO',358),('WALTZ',445),('TANGO',528),('POLKA',612),('\u00bd',1005),('1',1044),('2',1079),('SOFT',1239),('MEDIUM',1321),('LOUD',1405)))
