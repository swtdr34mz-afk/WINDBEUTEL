"""Where everything is on the panel, pixels of 1500 x 960"""
import math
TOP,BOT=84,652; KY=768; RING=47.5; LAB=79; GY=690; WY=914
KX=[120+111*i+18*(i//3)+(0) for i in range(12)]; _d=(1500-KX[0]-KX[-1])/2; KX=[x+_d for x in KX]
KN=('MUSETTE','BITE','WARM','WOOD','AIR','BUTTONS','BREATH','SHAKE','LIFE','ROOM','SIZE','VOLUME'); GN=('REEDS','BOX','BELLOWS','HALL')
V=(.35,.45,.62,.55,.40,.30,.60,.0,.50,.38,.45,.72); ANG=[math.radians(-135+270*j/18) for j in range(19)]; VAL=[math.radians(-135+270*v) for v in V]
LIT_HOLES=[(i,j) for i,v in enumerate(V) for j in range(19) if v>0 and j<=round(v*18)]
SLOT=(1166,20,1456,60); NAME=(548,40); HX1,HX2=318,356; HY=40
INST=(('BANDONEON',790),('ACCORDION',930),('BASS',1040))
SWT=(('LEFT HAND',150),('MPE',288)); HEADS=(('OCT',408),('SAG',644),('TAPE',1048))
WORDS=(('0',462),('\u22121',504),('\u22122',550),('OFF',708),('LIGHT',774),('MEDIUM',862),('HEAVY',954),('OFF',1116),('LIGHT',1182),('WARM',1256),('DARK',1328))
ON=((0,),(3,),(7,))
