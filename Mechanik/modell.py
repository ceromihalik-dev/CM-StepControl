"""CM StepControl / 28BYJ-48 / C. Millimeter, Python und CadQuery 2.7.0.
Einzelteile mit python modell.py erzeugen. Vorsicht, ersetzt gleichnamige Dateien.
Die Einbaulage hat den Sockelboden bei z=0. Die Welle sitzt bei (0,8).
"""
from pathlib import Path
from math import sqrt
import cadquery as cq
from cadquery import exporters
wurzel=Path(__file__).parent
c=cq.Workplane
breite,tiefe=82.,38.
innenbreite=44.
wand,fuss,schraege=4.,4.,1.5
mitte=42.
scheibendicke=10.
spiel=1.
platte=4.
z_rad=mitte-scheibendicke/2
oben=z_rad-spiel
lichte_hoehe=oben-platte
abstand_motor,versatz=35.,8.
abstand_sockel,weg,schlitz=66.,20.,4.6
riemen=4.3
nutradius=riemen/2+0.15
tiefe_nut=3.
varianten=[0.]
radgroessen=[28,50]

def koerper():
    # Die Auflageflächen sind bündig bei z = 0. Die 45°-Schrägen
    # übertragen die Kraft vom Fuß auf die senkrechten Seitenwände.
    i=innenbreite/2
    j=i+wand
    k=breite/2
    top=oben
    z=lichte_hoehe
    r=2.
    v=r/sqrt(2)
    a=(c('XZ',origin=(0,tiefe/2,0))
       .moveTo(-k,0).lineTo(-k,fuss)
       .lineTo(-j-schraege,fuss).lineTo(-j,fuss+schraege).lineTo(-j,top-r)
       .threePointArc((-j+r-v,top-r+v),(-j+r,top)).lineTo(j-r,top)
       .threePointArc((j-r+v,top-r+v),(j,top-r)).lineTo(j,fuss+schraege)
       .lineTo(j+schraege,fuss).lineTo(k,fuss).lineTo(k,0).lineTo(i,0)
       .lineTo(i,z).lineTo(-i,z).lineTo(-i,0).close().extrude(tiefe))
    # Außenkanten der Füße im Grundriss mit R3 abrunden.
    a=a.edges('|Z').filter(lambda e: abs(e.Center().x)>k-.05).fillet(3.)
    for x in (-abstand_sockel/2,abstand_sockel/2):
        a=a.cut(c('XY',origin=(x,0,-1)).slot2D(weg+schlitz,schlitz,90).extrude(fuss+2))
    for x in (-abstand_motor/2,abstand_motor/2):
        # 90°-Senkung mit 6,8 mm Durchmesser für die M3-Senkkopfschraube.
        a=a.cut(c('XY',origin=(x,0,lichte_hoehe-1)).circle(1.8).extrude(platte+2))
        a=a.cut(cq.Solid.makeCone(1.8,3.8,2.,cq.Vector(x,0,oben-1.6)))
    return a.cut(c('XY',origin=(0,versatz,lichte_hoehe-1)).circle(5.5).extrude(platte+2))

def loch(k,h):
    return (c('XY',origin=(0,0,-1)).circle((5+k)/2).extrude(h+2)
         .intersect(c('XY',origin=(0,0,-1)).rect(10,3+k).extrude(h+2)))

def laufrad(k=0.,d=28):
    """Tangentialer Übergang zwischen rundem Nutgrund und 45°-Flanken."""
    R=d/2
    r=R-tiefe_nut
    h=scheibendicke
    z=h/2
    u=nutradius/sqrt(2)
    a=r+nutradius-u
    f=z-u-(R-a)
    assert a<R and f>=.8 and r>5
    kante=(c('XZ').moveTo(0,0).lineTo(R-.24,0).lineTo(R,.24).lineTo(R,f)
           .lineTo(a,z-u).threePointArc((r,z),(a,z+u))
           .lineTo(R,h-f).lineTo(R,h-.24).lineTo(R-.24,h).lineTo(0,h).close())
    return kante.revolve(360,(0,0),(0,1)).cut(loch(k,h))

def lehre():
    # Vom Riemen her auf die Platte schieben, Gabelöffnung zeigt zum Kabel.
    a=c('XY',origin=(0,15,0)).rect(20,50).extrude(spiel).edges('|Z').fillet(2.)
    a=a.cut(c('XY',origin=(0,-6,-1)).rect(8,19).extrude(spiel+2))
    a=a.cut(c('XY',origin=(0,3.5,-1)).circle(4).extrude(spiel+2))
    return a.cut(c('XY',origin=(0,33,-1)).circle(3).extrude(spiel+2))

def export(teil,name):
    assert teil.val().isValid() and len(teil.solids().vals())==1
    for fmt in ['STEP','STL']:
        datei=wurzel/fmt/(name+'.'+fmt.lower())
        datei.parent.mkdir(exist_ok=True,parents=True)
        if fmt=='STEP': exporters.export(teil,str(datei))
        else: teil.val().exportStl(str(datei),tolerance=.006,angularTolerance=.065,relative=False)
if __name__=='__main__':
    # Offene Stirnseite auf dem Druckbett, Schichten parallel zum U-Profil.
    druck=koerper().rotate((0,0,0),(1,0,0),-90).translate((0,-oben/2,tiefe/2))
    export(druck,'CM-Motorhalter-28BYJ-48-RevC')
    export(lehre(),'Lehre_1mm')
    for d in radgroessen:
        export(laufrad(0.,d),f'Riemenscheibe_D{d}_Z0')
